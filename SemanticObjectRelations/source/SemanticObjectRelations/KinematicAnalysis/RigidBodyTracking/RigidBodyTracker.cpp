#include "RigidBodyTracker.h"

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <pcl/correspondence.h>
#include <pcl/registration/correspondence_rejection_sample_consensus.h>

namespace kinrel
{


RigidBodyTracker::RigidBodyTracker(RigidBodyTrackerParameters const& params)
    : params(params)
{
    predicted_measurement.reset(new FeaturePointCloud());

    // The static environment exists always as initial hypothesis
    // We can track the static enviroment (visual odometry) using different computation methods: ICP or EKF

    // We need a permanent pointer to the parameters (do not use the parameter)
    RigidBodyEKFParameters const* ekfParams = &this->params.ekf;
    static_environment_filter = new RigidBodyEnvironmentEKF(ekfParams, &featureDb);
    kalman_filters.emplace_back(static_environment_filter);
}

RigidBodyTrackerResult RigidBodyTracker::process(FeatureTrackerState const& measurement, boost::optional<MultiRigidBodyState> const& prediction)
{
    // Prediction from joint tracker to rigid body tracker
    setMeasurement(measurement.features, measurement.timestamp);
    if (prediction)
    {
        setHigherLevelPrediction(*prediction);

        correctState();
    }

    double deltaTime = measurement_timestamp - previous_measurement_timestamp;
    predictState(deltaTime);
    predictMeasurement();

    RigidBodyTrackerResult result;
    result.state = getState();
    result.measurementPrediction.features = predicted_measurement;
    result.measurementPrediction.timestamp = measurement_timestamp;
    return result;
}

const Feature*RigidBodyTracker::getFeature(int id) const
{
    return featureDb.get(id);
}

void RigidBodyTracker::setMeasurement(FeaturePointCloud::Ptr const& measurement, double timestamp)
{
    previous_measurement_timestamp = measurement_timestamp;

    measurement_timestamp = timestamp;

    featureDb.beginUpdate();
    for (pcl::PointXYZL point : measurement->points)
    {
        int feature_id = point.label;
        if (feature_id > 0)
        {
            FeaturePosition feature_location(point.x, point.y, point.z);
            bool newFeature = featureDb.add(feature_id, feature_location);
            if (newFeature)
            {
                // Feature is new, so we add it to the environment first
                static_environment_filter->addSupportingFeature(feature_id);
            }
        }
    }
    featureDb.endUpdate();
}

void RigidBodyTracker::predictState(double deltaTime)
{
    // First, we update the filters using the internal state (system update)
    for (auto& filter : kalman_filters)
    {
        filter->predictState(deltaTime);
    }
}

void RigidBodyTracker::predictMeasurement()
{
    // NOTE: The location of the Features predicted by the static RBFilter is the initial location of these Features
    // When these predictions are used for the visual tracking the searching area for the Features is static until these Features can
    // be assigned to an existing RB (or a group of them create a new one)
    // The consequence is that the Features could go out of the searching area before they are detected as moving
    // There are two solutions:
    //      1- Use the static_motion_threshold in the estimation of the searching area. The searching area should cover motions of static_motion_threshold
    //         at the depth of the Feature (COMPLEX)
    //      2- Only for the static RBFilter the predicted locations retrieved here are the latest locations of the Features. This is ugly (treats the static
    //         RBFilter as an special one) but easier

    for (auto& filter : kalman_filters)
    {
        filter->predictMeasurement();
    }

    predicted_measurement->points.clear();

    // Add the predicted point cloud for each rigid body to the predicted measurement
    std::set<int> feature_ids;
    for (auto& filter : kalman_filters)
    {
        // We do not consider the static environment here
        if (filter.get() == static_environment_filter)
        {
            continue;
        }

        FeaturePointCloud::Ptr one_filter_predicted_measurement = filter->getBestPredictedMeasurement();
        for (pcl::PointXYZL point : one_filter_predicted_measurement->points)
        {
            predicted_measurement->points.push_back(point);
            feature_ids.insert(point.label);
        }
    }

    // The free Features are not in any RBFilter. We collect their latest locations
    std::set<int> free_features_ids = estimateFreeFeatures(feature_ids);
    for (int id : free_features_ids)
    {
        FeaturePosition location = featureDb.get(id)->lastLocation();
        pcl::PointXYZL free_feat = toPoint(location, id);

        // FIXME: Why is only one value set to 20?
        // We have to determine where the covariance of a point feature is used
        //free_feat.covariance[0] = 20;
        predicted_measurement->points.push_back(free_feat);
    }
}

void RigidBodyTracker::correctState()
{
    // 1: Estimate the supporting features of each filter
    std::set<int> all_filters_supporting_features = estimateBestPredictionsAndSupportingFeatures();

    // 2: Estimate the free features
    std::set<int> free_feat_ids = estimateFreeFeatures(all_filters_supporting_features);

    // 3: Try to assign free features to existing RBs
    std::set<int> really_free_feat_ids = reassignFreeFeatures(free_feat_ids);

//    std::cout << "MultiRBTracker::correctState: "
//              << "Moving bodies: " << kalman_filters.size()
//              << ", free features: " << really_free_feat_ids.size() << std::endl;

    // 4: Correct the predicted state of each RBFilter using the last acquired Measurement
    for (auto& filter : kalman_filters)
    {
        filter->correctState();
    }

    // 5: Try to create new filters for the "really free" features
    // NOTE: Keep this step after the correctState of the RBFilters, otherwise you will create a filter and correct it in the first iteration!
    if ((int)kalman_filters.size() < params.max_num_rb)
    {
        tryToCreateNewFilter(really_free_feat_ids);
    }
}

void RigidBodyTracker::setHigherLevelPrediction(const MultiRigidBodyState &state)
{
    for (RigidBodyState const& predicted_pose_and_vel : state)
    {
        for (auto& filter : kalman_filters)
        {
            if (filter->id == predicted_pose_and_vel.id)
            {
                filter->setPredictedState(predicted_pose_and_vel);
            }
        }
    }
}

std::vector<RigidBodyState> RigidBodyTracker::getState()
{
    std::vector<RigidBodyState> result;
    for (auto& filter : kalman_filters)
    {
        RigidBodyState state = filter->getState();
        if (filter.get() == static_environment_filter)
        {
            state.centroid = Eigen::Vector3d::Zero();
        }
        result.push_back(state);
    }
    return result;
}

std::set<int> RigidBodyTracker::estimateFreeFeatures(const std::set<int> & supporting_features)
{
    // We check the set of free features = alive features - supporting features
    std::set<int> free_feat_ids;
    for (int alive_feat_id :  featureDb.aliveIDs())
    {
        // If the feature ID is not in the list of supporting features -> Free feature
        if (supporting_features.count(alive_feat_id) == 0)
        {
            free_feat_ids.insert(alive_feat_id);
        }
    }
    return free_feat_ids;
}

std::set<int> RigidBodyTracker::reassignFreeFeatures(std::set<int> const& free_feat_ids)
{
    std::set<int> really_free_feat_ids;

    // Check for each free feature if we can add it to one of the existing vision-based rigid bodies
    std::vector<int> stats(kalman_filters.size());
    for (int free_feat_id : free_feat_ids)
    {
        Feature const* free_feat = featureDb.get(free_feat_id);
        FeaturePosition free_feature_last_location = free_feat->lastLocation();
        FeaturePosition free_feature_pre_last_location = free_feat->nextToLastLocation();

        // FIXME: This minimize loop can be simplified (do not save the index but a pointer to the filter)
        double feat_error = params.max_error_to_reassign_feats;
        int best_ekf_idx = -1;
        FeaturePosition best_predicted_location;

        // Get the prediction from each of the existing vision-based rigid bodies
        // TODO: Use the Mahalanobis distance between the uncertain feature location and its predicted location
        for (size_t filter_idx = 0; filter_idx < kalman_filters.size(); ++filter_idx)
        {
            // Get the most likely prediction about the next feature state (the likelihood is estimated in estimateSupportingFeatures and copied to the others
            // so it is equivalent to get the belief pose from any hypothesis)
            //prediction_error = this->_kalman_filters.at(filter_idx)->PredictFeatureLocationNew(free_feat, false, true);

            Displacement predicted_pose = kalman_filters[filter_idx]->pose.mean;

            FeaturePosition free_feature_predicted_location = kalman_filters[filter_idx]->predictFeatureLocation(*free_feat, predicted_pose, false);
            FeaturePosition positionDifference = free_feature_last_location - free_feature_predicted_location;
            double prediction_error = positionDifference.norm();

            if (prediction_error < feat_error)
            {
                feat_error = prediction_error;
                best_ekf_idx = filter_idx;
                best_predicted_location = free_feature_predicted_location;
            }
        }

        if (best_ekf_idx != -1)
        {
            kalman_filters[best_ekf_idx]->addSupportingFeature(free_feat_id);
            kalman_filters[best_ekf_idx]->addPredictedFeatureLocation(best_predicted_location, free_feature_pre_last_location, free_feat_id);
            ++stats[best_ekf_idx];
        }
        else
        {
            really_free_feat_ids.insert(free_feat_id);
        }
    }
//    for (std::size_t i = 0; i < stats.size(); ++i)
//    {
//        if (stats[i] > 0)
//        {
//            std::cout << "Adding free features to RB " << kalman_filters[i]->id
//                      << ": " << stats[i] << std::endl;
//        }
//    }
    return really_free_feat_ids;
}

std::set<int> RigidBodyTracker::estimateBestPredictionsAndSupportingFeatures()
{
    std::set<int> all_filters_supporting_features;
    // We have to iterate over all filters (including the static environment filter)
    for (auto iter = kalman_filters.begin(); iter != kalman_filters.end();)
    {
        auto& filter = *iter;
        filter->estimateBestPredictionAndSupportingFeatures();
        std::set<int> const& this_filter_supporting_features = filter->supporting_features_ids;

        // If there are no features supporting the EKF we delete it (no re-finding of RBs/EKFs possible)
        if (this_filter_supporting_features.size()  < (size_t)params.supporting_features_threshold)
        {
            //Twist last_pose_ec = toTwist(filter->pose);
            std::cout << "RigidBodyTracker: Lost tracked body "
                           << "ID " << filter->id
                           << ": Supporting feats: " << this_filter_supporting_features.size()
                           << " (" << params.supporting_features_threshold
                           << ")" << std::endl;

            iter = kalman_filters.erase(iter);
        }
        else
        {
            all_filters_supporting_features.insert(this_filter_supporting_features.begin(),
                                                   this_filter_supporting_features.end());
            ++iter;
        }
    }
    return all_filters_supporting_features;
}

static pcl::PointXYZ toXYZ(Eigen::Vector3f location)
{
    pcl::PointXYZ result;
    result.getArray3fMap() = location;
    return result;
}

void RigidBodyTracker::tryToCreateNewFilter(const std::set<int> &really_free_feat_ids)
{
    // First check that the number of free features is over the minimum number to estimate motion
    if ((int)really_free_feat_ids.size() < params.min_num_feats_for_new_rb)
    {
        return;
    }
    pcl::PointCloud<pcl::PointXYZ>::Ptr source = pcl::PointCloud<pcl::PointXYZ>::Ptr(new pcl::PointCloud<pcl::PointXYZ>());
    pcl::PointCloud<pcl::PointXYZ>::Ptr target = pcl::PointCloud<pcl::PointXYZ>::Ptr(new pcl::PointCloud<pcl::PointXYZ>());
    pcl::Correspondences initial_correspondeces, filtered_correspondences;
    int index = 0;
    std::map<int, int> index_to_feat_id;

    //Iterate over the free features
    for (int free_feat_id : really_free_feat_ids)
    {
        // If the free feature is old enough, we add it to the source-target point clouds and add a correspondence
        Feature const* feature = featureDb.get(free_feat_id);
        if (feature && feature->age() > params.ekf.min_num_frames_for_new_rb)
        {
            FeaturePosition first = feature->nToLastLocation(params.ekf.min_num_frames_for_new_rb);
            FeaturePosition second = feature->lastLocation();
            source->push_back(toXYZ(first));
            target->push_back(toXYZ(second));
            initial_correspondeces.push_back(pcl::Correspondence(index, index, 0.0));
            index_to_feat_id[index] = free_feat_id;
            index++;
        }
    }

    // If enough of the free features are old enough, we try to estimate the motion
    if(index < params.min_num_feats_for_new_rb)
    {
        return;
    }
    //pcl::console::setVerbosityLevel(pcl::console::L_DEBUG);
    // PCL RANSAC
    pcl::registration::CorrespondenceRejectorSampleConsensus<pcl::PointXYZ> rejector;
    rejector.setInputSource(source);
    rejector.setInputTarget(target);
    rejector.setInlierThreshold(params.new_rbm_error_threshold);
    rejector.setMaximumIterations(params.ransac_iterations);
    rejector.getRemainingCorrespondences(initial_correspondeces, filtered_correspondences);

    Eigen::Matrix4f best_transformation = rejector.getBestTransformation();

    // If the number of free features that are inliers of the best transformation is over the minimum number to estimate motion
    // AND if the best transformation is not just noise:
    //      - Translation is larger than min_amount_translation meters
    //      - Rotation around the axis is larger than min_amount_rotation degrees
    Eigen::Transform<float, 3, Eigen::Affine> best_transformation2(best_transformation);
    double amount_translation = best_transformation2.translation().norm();
    Eigen::AngleAxisf best_axis_angle;
    double amount_rotation = best_axis_angle.fromRotationMatrix(best_transformation2.rotation()).angle();

    bool newFilterShouldBeCreated = (int)filtered_correspondences.size() > params.min_num_feats_for_new_rb
            && (amount_translation > params.min_amount_translation_for_new_rb ||
                amount_rotation > params.min_amount_rotation_for_new_rb * (M_PI/180.0) );
    if (!newFilterShouldBeCreated)
    {
//        std::cout << "RBMTracker._createNewFilters: " << "Not enough Consensus to create a new Filter with the free Features ("
//                    << filtered_correspondences.size() << " inliers are too few, or the the amount of translation "
//                    << amount_translation << " < " << params.min_amount_translation_for_new_rb << " and the amount of rotation "
//                    << amount_rotation << " < " << params.min_amount_rotation_for_new_rb*(M_PI/180.0)
//                    << std::endl;
        return;
    }
    std::vector<Eigen::Matrix4d> trajectory;
    FeaturePosition centroid_in_cf = FeaturePosition::Zero();

    //Collect the ids of the matched features
    //and compute the centroid of the supporting features N frames ago
    //The centroid will be used to "place" the frame of the rigid body -> Initial transformation of the rigid body
    //is a pure translation to the location of the centroid
    std::set<int> ransac_best_trial_inliers;
    for (pcl::Correspondence const& filter_correspondence : filtered_correspondences)
    {
        int feature_id = index_to_feat_id.at(filter_correspondence.index_match);
        ransac_best_trial_inliers.insert(feature_id);
        FeaturePosition feat_loc = featureDb.get(feature_id)->nToLastLocation(params.ekf.min_num_frames_for_new_rb-1);
        if (std::abs(feat_loc.x()) > 100.0f
                || std::abs(feat_loc.y()) > 100.0f
                || std::abs(feat_loc.z()) > 100.0f)
        {
            feat_loc = featureDb.get(feature_id)->nToLastLocation(params.ekf.min_num_frames_for_new_rb-1);
            std::cerr << "feat_loc: " << feat_loc;
        }
        centroid_in_cf += feat_loc;
    }

    double invSize = 1.0 / filtered_correspondences.size();
    centroid_in_cf *= invSize;

    Eigen::Matrix4d pre_translation = Eigen::Matrix4d::Identity();
    pre_translation(0,3) = centroid_in_cf.x();
    pre_translation(1,3) = centroid_in_cf.y();
    pre_translation(2,3) = centroid_in_cf.z();

    trajectory.push_back(pre_translation);

    // Estimate the trajectory in the last _min_num_frames_for_new_rb frames
    for(int frame = params.ekf.min_num_frames_for_new_rb - 2; frame >= 0; --frame)
    {
        std::map<int, std::pair<FeaturePosition, FeaturePosition>> one_frame_best_subset;
        for (int matched_feat_id : ransac_best_trial_inliers)
        {
            Feature const* feature = featureDb.get(matched_feat_id);
            one_frame_best_subset[matched_feat_id] = std::make_pair(feature->nToLastLocation(frame),
                                                                    feature->nToLastLocation(params.ekf.min_num_frames_for_new_rb - 1) - centroid_in_cf);
        }
        Eigen::Matrix4d one_frame_best_transformation_matrix = estimateRigidTransformation(one_frame_best_subset);
        trajectory.push_back(one_frame_best_transformation_matrix);
    }

    Displacement last_delta(trajectory.at(trajectory.size()-1)*(trajectory.at(trajectory.size()-2).inverse()));
    Twist initial_velocity = last_delta.log();

    double measured_loop_period = measurement_timestamp - previous_measurement_timestamp;
    initial_velocity *= 1.0 / measured_loop_period;

    createNewFilter(trajectory, initial_velocity, ransac_best_trial_inliers);
}

Eigen::Matrix4d RigidBodyTracker::estimateRigidTransformation(const std::map<int, std::pair<FeaturePosition, FeaturePosition>>& last2locations)
{
    // Convert to Eigen format
    const int npts = static_cast<int>(last2locations.size());

    Eigen::Matrix<double, 3, Eigen::Dynamic> cloud_src(3, npts);
    Eigen::Matrix<double, 3, Eigen::Dynamic> cloud_tgt(3, npts);

    int i = 0;
    for (auto& pair : last2locations)
    {
        // FIXME: This can be done more concisely
        cloud_src(0, i) = pair.second.second.x();
        cloud_src(1, i) = pair.second.second.y();
        cloud_src(2, i) = pair.second.second.z();

        cloud_tgt(0, i) = pair.second.first.x();
        cloud_tgt(1, i) = pair.second.first.y();
        cloud_tgt(2, i) = pair.second.first.z();

        ++i;
    }

    // Call Umeyama directly from Eigen (PCL patched version until Eigen is released)
    return Eigen::umeyama(cloud_src, cloud_tgt, false);
}

void RigidBodyTracker::createNewFilter(const std::vector<Eigen::Matrix4d> &initial_trajectory,
                                       const Twist &initial_velocity,
                                       const std::set<int> &initial_supporting_feats)
{
    // FIXME: We should prevent this conversion here. It should be done earlier!
    std::vector<Displacement> initialTrajectoryDispl;
    initialTrajectoryDispl.reserve(initial_trajectory.size());
    for (Eigen::Matrix4d const& pose : initial_trajectory)
    {
        initialTrajectoryDispl.emplace_back(pose);
    }
    kalman_filters.emplace_back(new RigidBodyEKF(initialTrajectoryDispl, initial_velocity, &params.ekf, &featureDb));

    auto& new_kf = kalman_filters.back();
    for (int supporting_feat_id : initial_supporting_feats)
    {
        new_kf->addSupportingFeature(supporting_feat_id);
    }
    std::cout << "Created new filter with " << initial_supporting_feats.size() << " features"
              << std::endl;
}

}
