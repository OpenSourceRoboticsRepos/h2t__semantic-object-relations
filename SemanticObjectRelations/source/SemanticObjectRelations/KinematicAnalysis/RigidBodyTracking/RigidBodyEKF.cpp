#include "RigidBodyEKF.h"

#include <SemanticObjectRelations/KinematicAnalysis/FeatureTracking/FeatureDatabase.h>
#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <boost/tuple/tuple.hpp>

namespace kinrel
{

static Eigen::Vector4d toHomogenous(Eigen::Vector3f location)
{
    Eigen::Vector4d result(location.x(), location.y(), location.z(), 1.0);
    return result;
}


static int g_RigidBodyEKF_id = 0;

RigidBodyEKF::RigidBodyEKF(Trajectory const& trajectory,
                           Twist initialVelocity,
                           RigidBodyEKFParameters const* params,
                           FeatureDatabase* featureDb)
    : id(g_RigidBodyEKF_id++)
    , velocity(initialVelocity)
    , params(params)
    , featureDb(featureDb)
{
    if (trajectory.size() > 1)
    {
        pose = trajectory.back();
        // FIXME: Improve the construction of FeaturePosition
        initial_location_of_centroid = FeaturePosition(trajectory[0](0,3),trajectory[0](1,3),trajectory[0](2,3));
        this->trajectory.assign(trajectory.begin() + 1, trajectory.end());
    }
    else
    {
        //throw std::runtime_error("Expected a non-zero length initial trajectory for the rigid body.");
        // We have to ignore this error if this constructor is called from StaticEnvironmentFilter
    }

    pose_covariance = Eigen::Matrix<double, 6, 6>::Zero();
    velocity_covariance = Eigen::Matrix<double, 6, 6>::Zero();
    for (int i = 0; i < 6; i++)
    {
        pose_covariance(i, i) = params->prior_cov_pose;
        velocity_covariance(i, i) = params->prior_cov_vel;
    }


    predicted_measurement.reset(new FeaturePointCloud());
    predicted_measurement_pc_vh.reset(new FeaturePointCloud());
    predicted_measurement_pc_bh.reset(new FeaturePointCloud());
    predicted_measurement_pc_kh.reset(new FeaturePointCloud());
    features_at_birth.reset(new FeaturePointCloud());
    features_predicted.reset(new FeaturePointCloud());

    predicted_pose_vh = Eigen::Matrix4d::Identity();
    predicted_pose_bh = Eigen::Matrix4d::Identity();
    predicted_pose_kh = Eigen::Matrix4d::Identity();

    G_t_memory = Eigen::MatrixXd(6, 3*params->num_tracked_feats);
    R_inv_times_innovation_memory = Eigen::VectorXd(3*params->num_tracked_feats);

    D_T_p0_circle = Eigen::Matrix<double, 3, 6>::Zero();
    D_T_p0_circle.block<3,3>(0,0) = Eigen::Matrix3d::Identity();
    D_T_p0_circle.block<3,3>(0,3) = Eigen::Matrix3d::Zero();
}

void RigidBodyEKF::predictState(double timeDelta)
{
    currentTimeDelta = timeDelta;

    Eigen::Matrix<double, 6, 6> sys_noise_COV = Eigen::Matrix<double, 6, 6>::Zero();
    sys_noise_COV(0, 0) = params->cov_sys_acc_tx;
    sys_noise_COV(1, 1) = params->cov_sys_acc_ty;
    sys_noise_COV(2, 2) = params->cov_sys_acc_tz;
    sys_noise_COV(3, 3) = params->cov_sys_acc_rx;
    sys_noise_COV(4, 4) = params->cov_sys_acc_ry;
    sys_noise_COV(5, 5) = params->cov_sys_acc_rz;
    // The system noise is proportional to the time elapsed between the previous and the current measurement
    sys_noise_COV = timeDelta * sys_noise_COV;

    // We update the pose with a non-linear rule:
    // The predicted pose is the belief pose pre-multiplied by the corresponding
    // delta in pose based on the belief velocity and the time elapsed
    // This is slightly different to just adding the belief pose and the
    // belief delta pose in exponential coordinates, but the difference is small
    // because the delta pose is small when the velocity is small (it is the first linear approximation)
    Twist belief_delta_pose_ec = timeDelta * velocity;
    predicted_pose_vh = belief_delta_pose_ec.exp().toHomogeneousMatrix() * pose;

    // We also update the covariance based on Barfoot et al.
    Eigen::Matrix<double, 6, 6> delta_pose_covariance = timeDelta * velocity_covariance;

    // FIXME: The transformed covariance is never used!
    //Twist pose_ec = detail::matrix2Twist(pose);
    //Eigen::Matrix<double, 6, 6> transformed_cov = detail::adjointXcovXadjointT(pose_ec, delta_pose_covariance);

    // We update the predicted pose_covariance adding the uncertainty about the velocity
    predicted_pose_cov_vh = pose_covariance +  delta_pose_covariance;
    // FIXME: transformed_cov is never used! Should this be + transformed_cov?

    // Finally we add the (constant) system noise
    predicted_pose_cov_vh += sys_noise_COV;

    // The alternative forward model assumes that there was a break event (zero velocity) and therefore the pose remains constant
    // This model covers for abrupt stopping events
    predicted_pose_bh = pose;
    predicted_velocity_bh = Twist::Zero();
    // The additive noise we use for the predicted covariance based on braking hypothesis is larger so that it is only used if it is really
    // more likely (larger and better support from input data) than the velocity based
    predicted_pose_cov_bh = pose_covariance +  delta_pose_covariance + 1.001*sys_noise_COV;
    predicted_velocity_cov_bh =  sys_noise_COV;
}

void RigidBodyEKF::predictMeasurement()
{
    predicted_measurement_pc_vh->points.clear();
    predicted_measurement_map_vh.clear();
    predicted_measurement_pc_bh->points.clear();
    predicted_measurement_map_bh.clear();
    predicted_measurement_pc_kh->points.clear();
    predicted_measurement_map_kh.clear();

    // We need to do this outside because if we do not have any features we still want to use the predictions from kh
    if (use_predicted_state_from_kh)
    {
        use_predicted_measurement_from_kh = true;
    }

    FeaturePointCloud predicted_location_pcl;
    for (int supporting_feat_id : supporting_features_ids)
    {
        Feature const* supporting_feat_ptr = featureDb->get(supporting_feat_id);
        if (supporting_feat_ptr)
        {
            // Predict feature location based on velocity hypothesis
            FeaturePosition predicted_location = predictFeatureLocation(*supporting_feat_ptr, predicted_pose_vh, true);
            pcl::PointXYZL predicted_location_pcl = toPoint(predicted_location, supporting_feat_id);
            predicted_measurement_pc_vh->points.push_back(predicted_location_pcl);
            predicted_measurement_map_vh[supporting_feat_id] = predicted_location;

            // Predict feature location based on brake hypothesis (same as last)
            predicted_location = predictFeatureLocation(*supporting_feat_ptr, predicted_pose_bh, true);
            predicted_location_pcl = toPoint(predicted_location, supporting_feat_id);
            predicted_measurement_pc_bh->points.push_back(predicted_location_pcl);
            predicted_measurement_map_bh[supporting_feat_id] = predicted_location;

            if (use_predicted_state_from_kh)
            {
                // Predict feature location based on kinematic hypothesis
                predicted_location = predictFeatureLocation(*supporting_feat_ptr, predicted_pose_kh, true);
                predicted_location_pcl = toPoint(predicted_location, supporting_feat_id);
                predicted_measurement_pc_kh->points.push_back(predicted_location_pcl);
                predicted_measurement_map_kh[supporting_feat_id] = predicted_location;
                use_predicted_state_from_kh = false;
            }
        }
    }
}

void RigidBodyEKF::correctState()
{
    // Resize matrices
    int num_supporting_feats = (int)supporting_features_ids.size();

    if(num_supporting_feats > params->min_num_supporting_feats_to_correct)
    {
        int meas_dimension = 3 * num_supporting_feats;

        Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic> > G_t(G_t_memory.data(), 6, meas_dimension);
        Eigen::Map<Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic> > R_inv_times_innovation(R_inv_times_innovation_memory.data(), meas_dimension, 1);

        // We need to set them to zero because they are pointing to existing memory regions!
        G_t.setZero();
        R_inv_times_innovation.setZero();

        FeaturePosition location_at_birth;

        int feat_idx = 0;

        Eigen::Matrix3d R_seq = Eigen::Matrix3d::Zero();
        Eigen::Matrix<double, 6, 6> P_minus_seq = predicted_pose_covariance;

        for (int supporting_feat_id : supporting_features_ids)
        {
            Feature const* supporting_feat_ptr = featureDb->get(supporting_feat_id);

            if (supporting_feat_ptr->age() > 1)
                location_at_birth = getLocationOfFeatureAtBirthOfRB(*supporting_feat_ptr, false);
            Eigen::Vector4d location_at_birth_eig = toHomogenous(location_at_birth);

            FeaturePosition current_loc = supporting_feat_ptr->lastLocation();
            Eigen::Vector4d current_location = toHomogenous(current_loc);

            Eigen::Vector4d predicted_location = predicted_pose * location_at_birth_eig;

            Eigen::Vector4d feature_innovation = current_location - predicted_location;

            double feature_depth = current_loc.z();

            double minCoord = feature_depth / params->meas_depth_factor;
            R_seq(0, 0) =  std::max(params->min_cov_meas_x, minCoord);
            R_seq(1, 1) =  std::max(params->min_cov_meas_y, minCoord);
            R_seq(2, 2) =  std::max(params->min_cov_meas_z, minCoord);

            // TODO: This can be simplified, right? Just use the results from R_seq.
            R_inv_times_innovation(3 * feat_idx + 0) = feature_innovation.x()/(std::max(params->min_cov_meas_x, minCoord));
            R_inv_times_innovation(3 * feat_idx + 1) = feature_innovation.y()/(std::max(params->min_cov_meas_y, minCoord));
            R_inv_times_innovation(3 * feat_idx + 2) = feature_innovation.z()/(std::max(params->min_cov_meas_z, minCoord));

            // What is this?
            D_T_p0_circle(0, 4) = +predicted_location[2];
            D_T_p0_circle(0, 5) = -predicted_location[1];
            D_T_p0_circle(1, 3) = -predicted_location[2];
            D_T_p0_circle(1, 5) = +predicted_location[0];
            D_T_p0_circle(2, 3) = +predicted_location[1];
            D_T_p0_circle(2, 4) = -predicted_location[0];

            G_t.block<6, 3>(0, 3 * feat_idx) = D_T_p0_circle.transpose();

            Eigen::Matrix<double, 6, 3> P_HT_seq = P_minus_seq * D_T_p0_circle.transpose();

            Eigen::Matrix3d S_seq = D_T_p0_circle * P_HT_seq + R_seq;

            Eigen::Matrix<double, 6, 3> K_seq = P_HT_seq * S_seq.inverse();

            P_minus_seq -= (K_seq * D_T_p0_circle) * P_minus_seq;

            // copy elements
            for (unsigned int i = 0; i < P_minus_seq.rows(); i++)
            {
                for (unsigned int j = 0; j <= i; j++)
                {
                    P_minus_seq(j,i) = P_minus_seq(i,j);
                }
            }

            feat_idx++;
        }

        pose_covariance = P_minus_seq;

        Eigen::Matrix<double, 6, 1> pose_update = P_minus_seq * G_t * R_inv_times_innovation;

        Twist pose_update_ec(pose_update[3], pose_update[4], pose_update[5], pose_update[0], pose_update[1], pose_update[2]);
        pose = pose_update_ec.exp().toHomogeneousMatrix() * predicted_pose;
    }
    else
    {
        std::cout << "RBFilter::correctState: " << " RB" << id
                  << ": using predicted state as corrected state!" << std::endl;
        pose = predicted_pose;
        pose_covariance = predicted_pose_covariance;
    }


    Eigen::Matrix4d delta_pose = pose * trajectory.back().inverse();
    Twist delta_pose_ec = toTwist(delta_pose);
    velocity = 1.0 / currentTimeDelta * delta_pose_ec;
    trajectory.push_back(pose);
}

// FIXME: Replace Tuple with a struct with named members
static bool isPredictionYBetterThanX(boost::tuple<size_t, double, Eigen::Matrix<double, 6, 6> > X, boost::tuple<size_t, double, Eigen::Matrix<double, 6, 6> > Y)
{
    // If the number of supporting features based on X is smaller than based on Y
    // then YBetterThanX = true
    if(boost::tuples::get<0>(X) < boost::tuples::get<0>(Y))
    {
        return true;
    }
    // If the number of supporting features based on X is larger than based on Y
    // then YBetterThanX = false
    if(boost::tuples::get<0>(X) > boost::tuples::get<0>(Y))
    {
        return false;
    }
    // If the number of supporting features based on X is the same as based on Y
    // then we check the accumulated error

    // If the accumulated error based on X is larger than based on Y
    // then YBetterThanX = true
    if(boost::tuples::get<1>(X) > boost::tuples::get<1>(Y))
    {
        return true;
    }
    // If the accumulated error based on X is smaller than based on Y
    // then YBetterThanX = false
    if(boost::tuples::get<1>(X) < boost::tuples::get<1>(Y))
    {
        return false;
    }
    // If the accumulated error based on X is the same as based on Y
    // then we check the covariances

    int num_larger_x_covariance = 0;
    for(int i =0; i < 6; i++)
    {
        if(boost::tuples::get<2>(X)(i,i) > boost::tuples::get<2>(Y)(i,i))
        {
            num_larger_x_covariance += 1;
        }
    }

    return num_larger_x_covariance > 3;
}


void RigidBodyEKF::estimateBestPredictionAndSupportingFeatures()
{
    // 1: Update the list of supporting features to only contain features that are still alive
    std::set<int> alive_supporting_features_ids;
    for (int supporting_feat_id : supporting_features_ids)
    {
        if (featureDb->get(supporting_feat_id))
        {
            alive_supporting_features_ids.insert(supporting_feat_id);
        }
    }
    supporting_features_ids.swap(alive_supporting_features_ids);

    std::vector<boost::tuple<size_t, double, Eigen::Matrix<double, 6, 6> > > num_supporting_feats_and_error_and_pose_cov;

    // 2: Count the supporting features by comparing the received feature location to the predicted location based on each
    // hypothesis (velocity based, brake event based, kinematic state based)
    std::set<int> supporting_feats_based_on_vh;
    std::set<int> supporting_feats_based_on_bh;
    std::set<int> supporting_feats_based_on_kh;
    double error_vh = 0.0;
    double error_bh = 0.0;
    double error_kh = 0.0;
    double acc_error_vh = 0.0;
    double acc_error_bh = 0.0;
    double acc_error_kh = 0.0;
    for (int supporting_feat_id : supporting_features_ids)
    {
        FeaturePosition last_location = featureDb->get(supporting_feat_id)->lastLocation();

        FeaturePosition predicted_location_vh = predicted_measurement_map_vh[supporting_feat_id];
        error_vh = distanceL2(last_location, predicted_location_vh);
        if (error_vh < params->estimation_error_threshold)
        {
            supporting_feats_based_on_vh.insert(supporting_feat_id);
            acc_error_vh += error_vh;
        }

        FeaturePosition predicted_location_bh = predicted_measurement_map_bh[supporting_feat_id];
        error_bh = distanceL2(last_location, predicted_location_bh);
        if (error_bh < params->estimation_error_threshold)
        {
            supporting_feats_based_on_bh.insert(supporting_feat_id);
            acc_error_bh += error_bh;
        }

        // If we had a predicted state from kinematics that we used to predict measurements
        if(use_predicted_measurement_from_kh)
        {
            FeaturePosition predicted_location_kh = predicted_measurement_map_kh[supporting_feat_id];
            error_kh = distanceL2(last_location, predicted_location_kh);
            if (error_kh < params->estimation_error_threshold)
            {
                supporting_feats_based_on_kh.insert(supporting_feat_id);
                acc_error_kh += error_kh;
            }
        }
    }

    num_supporting_feats_and_error_and_pose_cov.push_back(boost::tuple<size_t, double, Eigen::Matrix<double, 6, 6> >(supporting_feats_based_on_vh.size(), acc_error_vh, predicted_pose_cov_vh));
    num_supporting_feats_and_error_and_pose_cov.push_back(boost::tuple<size_t, double, Eigen::Matrix<double, 6, 6> >(supporting_feats_based_on_bh.size(), acc_error_bh, predicted_pose_cov_bh));

    // If we had a predicted state from kinematics that we used to predict measurements
    if(use_predicted_measurement_from_kh)
    {
        num_supporting_feats_and_error_and_pose_cov.push_back(boost::tuple<size_t, double, Eigen::Matrix<double, 6, 6> >(supporting_feats_based_on_kh.size(), acc_error_kh, predicted_pose_cov_kh));
        use_predicted_measurement_from_kh = false;
    }
    // Find the best hypothesis based on the number of supporting features and the accumulated error of them
    auto hyp_with_max_support_it =
            std::max_element(num_supporting_feats_and_error_and_pose_cov.begin(),
                             num_supporting_feats_and_error_and_pose_cov.end(),
                             isPredictionYBetterThanX);
    int hyp_with_max_support_idx = std::distance(num_supporting_feats_and_error_and_pose_cov.begin(), hyp_with_max_support_it);

    // FIXME: This can be done much more elegantly! We need to group the state that belongs to one hypothesis and then assign index based
    //  We should make a state array indexed by an enum that describes which hypothesis we are talking about.
    switch(hyp_with_max_support_idx)
    {

    case 0:
    {
        //std::cout << "RB" << id<<" Using velocity prediction" << std::endl;
        predicted_pose = predicted_pose_vh;
        predicted_pose_covariance = predicted_pose_cov_vh;
        supporting_features_ids = supporting_feats_based_on_vh;
        predicted_measurement = predicted_measurement_pc_vh;
        predicted_measurement_map = predicted_measurement_map_vh;
        break;
    }

    case 1:
    {
        //std::cout << "RB" << id <<" Using brake prediction" << std::endl;
        predicted_pose = predicted_pose_bh;
        predicted_pose_covariance = predicted_pose_cov_bh;
        supporting_features_ids = supporting_feats_based_on_bh;
        predicted_measurement = predicted_measurement_pc_bh;
        predicted_measurement_map = predicted_measurement_map_bh;
        break;
    }

    case 2:
    {
        std::cout << "RBFilter.estimateBestPredictionAndSupportingFeatures: "
                  << "RB" << id << " using prediction from higher level!";
        predicted_pose = predicted_pose_kh;
        predicted_pose_covariance = predicted_pose_cov_kh;
        supporting_features_ids = supporting_feats_based_on_kh;
        predicted_measurement = predicted_measurement_pc_kh;
        predicted_measurement_map = predicted_measurement_map_kh;
        break;
    }

    default:
        break;
    }
}

void RigidBodyEKF::addSupportingFeature(int supporting_feat_id)
{
    supporting_features_ids.insert(supporting_feat_id);
}

void RigidBodyEKF::addPredictedFeatureLocation(FeaturePosition predicted_location_velocity, FeaturePosition predicted_location_brake, int feature_id)
{
    pcl::PointXYZL predicted_feature_pcl = toPoint(predicted_location_velocity, feature_id);
    predicted_measurement->points.push_back(predicted_feature_pcl);
    predicted_measurement_map[feature_id] = predicted_location_velocity;

    predicted_measurement_pc_vh->points.push_back(predicted_feature_pcl);
    predicted_measurement_map_vh[feature_id] = predicted_location_velocity;

    predicted_measurement_pc_kh->points.push_back(predicted_feature_pcl);
    predicted_measurement_map_kh[feature_id] = predicted_location_brake;

    predicted_feature_pcl = toPoint(predicted_location_brake, feature_id);
    predicted_measurement_pc_bh->points.push_back(predicted_feature_pcl);
    predicted_measurement_map_bh[feature_id] = predicted_location_brake;
}

RigidBodyState RigidBodyEKF::getState() const
{
    RigidBodyState result;

    result.id = id;
    result.pose = Displacement(pose);
    result.poseCovariance = pose_covariance;
    result.velocity = velocity;
    result.velocityCovariance = velocity_covariance;

    // Calculating the centroid is more complex
    Eigen::Vector3d centroid = Eigen::Vector3d::Zero();
    {
        // NEW: the first time we send as centroid the centroid we used for the trajectory estimation
        // In this way we can inform the next level of the initial pose of the rigid body
        if ((int)trajectory.size() < params->min_num_frames_for_new_rb)
        {
            FeaturePosition loc = initial_location_of_centroid;
            centroid = loc.cast<double>();
        }
        else
        {
            Eigen::Vector3d temp_centroid = Eigen::Vector3d(0., 0., 0.);
            int supporting_feats_ctr = 0;
            for (int feat_id : supporting_features_ids)
            {
                Feature const* feature = featureDb->get(feat_id);
                if (feature)
                {
                    FeaturePosition loc = feature->lastLocation();
                    temp_centroid += loc.cast<double>();

                    supporting_feats_ctr++;
                }
            }
            centroid = temp_centroid / (double)supporting_feats_ctr;
        }
    }
    result.centroid = centroid;

    return result;
}

void RigidBodyEKF::setPredictedState(const RigidBodyState &state)
{
    use_predicted_state_from_kh = true;

    predicted_pose_kh = state.pose.toHomogeneousMatrix();
    predicted_pose_cov_kh = state.poseCovariance;
    predicted_velocity_kh = state.velocity;
    predicted_velocity_cov_kh = state.velocityCovariance;
}

FeaturePosition RigidBodyEKF::predictFeatureLocation(const Feature &feature, const Eigen::Matrix4d &predicted_pose, bool contemporary_last_feat_loc_and_last_pose_in_trajectory) const
{
    FeaturePosition location_at_birth_of_rb = getLocationOfFeatureAtBirthOfRB(feature, contemporary_last_feat_loc_and_last_pose_in_trajectory);


    FeaturePosition predicted_location = transformLocation(location_at_birth_of_rb, predicted_pose);
    return predicted_location;

// This seems to be only relevant for publishing the resulting feature point clouds
// We do not need that at the moment...
//    if(publish_locations)
//    {
//        if(this->_id != 0)
//        {
//            Feature::Location at_birth_location = location_at_birth_of_rb + _initial_location_of_centroid;
//            boost::shared_ptr<FeaturePCLwc> at_birth_feat(new FeaturePCLwc());
//            at_birth_feat->x = boost::tuples::get<0>(at_birth_location);
//            at_birth_feat->y = boost::tuples::get<1>(at_birth_location);
//            at_birth_feat->z = boost::tuples::get<2>(at_birth_location);
//            at_birth_feat->label = feature->getId();

//            _features_at_birth->points.push_back(*at_birth_feat);
//        }else{
//            boost::shared_ptr<FeaturePCLwc> at_birth_feat(new FeaturePCLwc());
//            at_birth_feat->x = boost::tuples::get<0>(location_at_birth_of_rb);
//            at_birth_feat->y = boost::tuples::get<1>(location_at_birth_of_rb);
//            at_birth_feat->z = boost::tuples::get<2>(location_at_birth_of_rb);
//            at_birth_feat->label = feature->getId();

//            _features_at_birth->points.push_back(*at_birth_feat);
//        }
//        boost::shared_ptr<FeaturePCLwc> predicted_feat(new FeaturePCLwc());
//        predicted_feat->x = boost::tuples::get<0>(predicted_location);
//        predicted_feat->y = boost::tuples::get<1>(predicted_location);
//        predicted_feat->z = boost::tuples::get<2>(predicted_location);
//        predicted_feat->label = feature->getId();
//        _features_predicted->points.push_back(*predicted_feat);
//    }
}

FeaturePosition RigidBodyEKF::getLocationOfFeatureAtBirthOfRB(Feature const& feature, bool contemporary_last_feat_loc_and_last_pose_in_trajectory) const
{
    FeatureTrajectory const& feat_traj = feature.trajectory;

    // Feature age counts the last step (this)
    int feature_age = feature.age();
    int rigid_body_age = (int)trajectory.size();

    // If the last feature location and the last pose are not contemporary (because we are at the beginning of a loop and we have added the new
    // feature locations to the database but we do not added a new trajectory because that only happens after the correction step), then we add
    // one to the rigid_body_age
    if(!contemporary_last_feat_loc_and_last_pose_in_trajectory)
    {
        rigid_body_age += 1;
    }

    // Feature is younger than RB -> Two options:
    //    - Estimate the motion between feat birthday and current frame as the transformation between RB's birthday
    //    and current "minus" the transformation between RB's birthday and feat's birthday
    //    - Move the initial location of the feature to the RB's birthday using the inverse of the transform between
    //    RB's birthday and feat's birthday. Then move this location to current
    // Using second option
    if (feature_age < rigid_body_age + 1)
    {
        int index = rigid_body_age - feature_age;
        try
        {
            if (index >= (int)trajectory.size())
            {
                index = trajectory.size() - 1;
            }

            Eigen::Matrix4d transform_from_rb_birth_to_feat_birth = trajectory.at(index);

            // This moves the feature from its initial location to where it would be when the rb was born
            Eigen::Matrix4d inverse_transform_from_rb_birth_to_feat_birth = transform_from_rb_birth_to_feat_birth.inverse();
            FeaturePosition location_at_birth = transformLocation(feat_traj.at(0), inverse_transform_from_rb_birth_to_feat_birth);
            return location_at_birth;
        }
        catch (std::exception const& ex)
        {
            std::cout << "Out of range: rigid_body_age = " << rigid_body_age
                    << " feature_age = " << feature_age
                    << " index = " << index << std::endl;
            std::cout << "Trajectory size: " << trajectory.size()
                      << " index: " << index;
            return FeaturePosition::Zero();
        }
    }
    else
    {
        FeaturePosition location_at_birth = feat_traj.at(feature_age - (rigid_body_age + 1));
        // FIXME: Is this an exception for the static environment filter which is always assumend to be created first?
        if (id != 0)
        {
            location_at_birth = location_at_birth - initial_location_of_centroid;
        }
        return location_at_birth;
    }
}


}
