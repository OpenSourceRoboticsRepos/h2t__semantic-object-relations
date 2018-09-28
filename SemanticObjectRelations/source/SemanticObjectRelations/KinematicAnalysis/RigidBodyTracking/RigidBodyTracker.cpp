#include "RigidBodyTracker.h"

#include <SemanticObjectRelations/KinematicAnalysis/Utils.h>

#include <pcl/correspondence.h>
#include <pcl/registration/correspondence_rejection_sample_consensus.h>

namespace kinrel
{


RigidBodyTracker::RigidBodyTracker(RigidBodyTrackerParameters const& params)
    : params(params)
{
    // The static environment exists always as initial hypothesis
    // We can track the static enviroment (visual odometry) using different computation methods: ICP or EKF

    // We need a permanent pointer to the parameters (do not use the parameter)
    RigidBodyEKFParameters const* ekfParams = &this->params.ekf;
    staticEnvironmentFilter = new RigidBodyEnvironmentEKF(ekfParams, &featureDb);
    kalmanFilters.emplace_back(staticEnvironmentFilter);
}

RigidBodyTrackerResult RigidBodyTracker::process(FeatureTrackerState const& measurement, boost::optional<MultiRigidBodyState> const& prediction)
{
    double deltaTime = measurement.timestamp - previousMeasurementTimestamp;
    previousMeasurementTimestamp = measurement.timestamp;

    // Prediction from joint tracker to rigid body tracker
    setMeasurement(measurement.features);
    if (prediction)
    {
        setHigherLevelPrediction(*prediction);

        correctState(deltaTime);
    }

    // First, we update the filters using the internal state (system update)
    for (auto& filter : kalmanFilters)
    {
        filter->predictState(deltaTime);
    }
    FeaturePointCloud::Ptr measurementPrediction = predictMeasurement();

    RigidBodyTrackerResult result;
    result.state = getState();
    result.measurementPrediction.features = measurementPrediction;
    result.measurementPrediction.timestamp = measurement.timestamp;
    return result;
}

const Feature*RigidBodyTracker::getFeature(int id) const
{
    return featureDb.get(id);
}

void RigidBodyTracker::setMeasurement(FeaturePointCloud::Ptr const& measurement)
{
    featureDb.beginUpdate();
    for (pcl::PointXYZL point : measurement->points)
    {
        int featureID = point.label;
        if (featureID > 0)
        {
            FeaturePosition feature_location(point.x, point.y, point.z);
            bool newFeature = featureDb.add(featureID, feature_location);
            if (newFeature)
            {
                // Feature is new, so we add it to the environment first
                staticEnvironmentFilter->addSupportingFeature(featureID);
            }
        }
    }
    featureDb.endUpdate();
}

FeaturePointCloud::Ptr RigidBodyTracker::predictMeasurement()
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

    for (auto& filter : kalmanFilters)
    {
        filter->predictMeasurement();
    }

    FeaturePointCloud::Ptr predicted_measurement(new FeaturePointCloud());
    predicted_measurement->reserve(params.ekf.num_tracked_feats);

    // Add the predicted point cloud for each rigid body to the predicted measurement
    std::set<int> feature_ids;
    for (auto& filter : kalmanFilters)
    {
        // We do not consider the static environment here
        if (filter.get() == staticEnvironmentFilter)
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

        predicted_measurement->points.push_back(free_feat);
    }

    return predicted_measurement;
}

void RigidBodyTracker::correctState(double deltaTime)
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
    for (auto& filter : kalmanFilters)
    {
        filter->correctState();
    }

    // 5: Try to create new filters for the "really free" features
    // NOTE: Keep this step after the correctState of the RBFilters, otherwise you will create a filter and correct it in the first iteration!
    if ((int)kalmanFilters.size() < params.max_num_rb)
    {
        tryToCreateNewFilter(really_free_feat_ids, deltaTime);
    }
}

void RigidBodyTracker::setHigherLevelPrediction(MultiRigidBodyState const& allStates)
{
    for (RigidBodyState const& predictedState : allStates)
    {
        for (auto& filter : kalmanFilters)
        {
            if (filter->id == predictedState.id)
            {
                filter->setPredictedState(predictedState);
            }
        }
    }
}

std::vector<RigidBodyState> RigidBodyTracker::getState()
{
    std::vector<RigidBodyState> result;
    for (auto& filter : kalmanFilters)
    {
        RigidBodyState state = filter->getState();
        if (filter.get() == staticEnvironmentFilter)
        {
            state.centroid = Eigen::Vector3d::Zero();
        }
        result.push_back(state);
    }
    return result;
}

std::set<int> RigidBodyTracker::estimateFreeFeatures(std::set<int> const& featureIDs)
{
    // We check the set of free features = alive features - supporting features
    std::set<int> free_feat_ids;
    for (int alive_feat_id :  featureDb.aliveIDs())
    {
        // If the feature ID is not in the list of supporting features -> Free feature
        if (featureIDs.count(alive_feat_id) == 0)
        {
            free_feat_ids.insert(alive_feat_id);
        }
    }
    return free_feat_ids;
}

std::set<int> RigidBodyTracker::reassignFreeFeatures(std::set<int> const& freeFeatureIDs)
{
    std::set<int> really_free_feat_ids;

    // Check for each free feature if we can add it to one of the existing vision-based rigid bodies
    std::vector<int> stats(kalmanFilters.size());
    for (int freeFeatureID : freeFeatureIDs)
    {
        Feature const* freeFeature = featureDb.get(freeFeatureID);
        FeaturePosition lastLocation = freeFeature->lastLocation();
        FeaturePosition preLastLocation = freeFeature->nextToLastLocation();

        // FIXME: This minimize loop can be simplified (do not save the index but a pointer to the filter)
        double minPredictionError = params.max_error_to_reassign_feats;
        int bestFilterIndex = -1;
        FeaturePosition bestPredictedLocation;

        // Get the prediction from each of the existing vision-based rigid bodies
        // TODO: Use the Mahalanobis distance between the uncertain feature location and its predicted location
        for (size_t filterIndex = 0; filterIndex < kalmanFilters.size(); ++filterIndex)
        {
            Displacement const& predictedPose = kalmanFilters[filterIndex]->pose.mean;

            FeaturePosition predictedLocation = kalmanFilters[filterIndex]->predictFeatureLocation(*freeFeature, predictedPose, false);
            FeaturePosition positionDifference = lastLocation - predictedLocation;
            double predictionError = positionDifference.norm();

            if (predictionError < minPredictionError)
            {
                minPredictionError = predictionError;
                bestFilterIndex = filterIndex;
                bestPredictedLocation = predictedLocation;
            }
        }

        if (bestFilterIndex != -1)
        {
            kalmanFilters[bestFilterIndex]->addSupportingFeature(freeFeatureID);
            kalmanFilters[bestFilterIndex]->addPredictedFeatureLocation(bestPredictedLocation, preLastLocation, freeFeatureID);
            ++stats[bestFilterIndex];
        }
        else
        {
            really_free_feat_ids.insert(freeFeatureID);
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
    for (auto iter = kalmanFilters.begin(); iter != kalmanFilters.end();)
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

            iter = kalmanFilters.erase(iter);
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

static Displacement estimateRigidTransformation(std::vector<std::pair<Eigen::Vector3d, Eigen::Vector3d>> const& last2locations)
{
    std::size_t npts = last2locations.size();
    Eigen::Matrix<double, 3, Eigen::Dynamic> cloudSource(3, npts);
    Eigen::Matrix<double, 3, Eigen::Dynamic> cloudTarget(3, npts);

    int i = 0;
    for (auto& pair : last2locations)
    {
        cloudSource.block<3, 1>(0, i) = pair.second;
        cloudTarget.block<3, 1>(0, i) = pair.first;

        ++i;
    }

    Eigen::Matrix4d estimatedTransformation = Eigen::umeyama(cloudSource, cloudTarget, false);
    return Displacement(estimatedTransformation);
}

void RigidBodyTracker::tryToCreateNewFilter(std::set<int> const& really_free_feat_ids, double deltaTime)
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
    std::vector<int> index_to_feat_id;

    //Iterate over the free features
    index_to_feat_id.resize(really_free_feat_ids.size());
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
    if (index < params.min_num_feats_for_new_rb)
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
    Eigen::Vector3d centroid_in_cf = Eigen::Vector3d::Zero();

    // Collect the IDs of the matched features
    // and compute the centroid of the supporting features N frames ago
    // The centroid will be used to "place" the frame of the rigid body -> Initial transformation of the rigid body
    // is a pure translation to the location of the centroid
    std::vector<int> ransac_best_trial_inliers;
    ransac_best_trial_inliers.reserve(filtered_correspondences.size());
    for (pcl::Correspondence const& filter_correspondence : filtered_correspondences)
    {
        int feature_id = index_to_feat_id.at(filter_correspondence.index_match);
        ransac_best_trial_inliers.push_back(feature_id);

        FeaturePosition feat_loc = featureDb.get(feature_id)->nToLastLocation(params.ekf.min_num_frames_for_new_rb-1);
        if (std::abs(feat_loc.norm()) > 100.0f)
        {
            // Check for errornouos locations (not plausible values)
            std::cerr << "feat_loc: " << feat_loc << std::endl;
        }
        centroid_in_cf += feat_loc.cast<double>();
    }

    double invSize = 1.0 / filtered_correspondences.size();
    centroid_in_cf *= invSize;

    Displacement pre_translation = Displacement::Identity();
    pre_translation.setTranslation(centroid_in_cf);

    std::vector<Displacement> trajectory;
    trajectory.push_back(pre_translation);

    // Estimate the trajectory in the last min_num_frames_for_new_rb frames
    for(int frame = params.ekf.min_num_frames_for_new_rb - 2; frame >= 0; --frame)
    {
        std::vector<std::pair<Eigen::Vector3d, Eigen::Vector3d>> one_frame_best_subset;
        one_frame_best_subset.reserve(ransac_best_trial_inliers.size());
        for (int matched_feat_id : ransac_best_trial_inliers)
        {
            Feature const* feature = featureDb.get(matched_feat_id);
            Eigen::Vector3d positionAtBirthOfRB = feature->nToLastLocation(params.ekf.min_num_frames_for_new_rb - 1).cast<double>();
            one_frame_best_subset.emplace_back(feature->nToLastLocation(frame).cast<double>(),
                                               positionAtBirthOfRB - centroid_in_cf);
        }
        Displacement one_frame_best_transformation_matrix = estimateRigidTransformation(one_frame_best_subset);
        trajectory.push_back(one_frame_best_transformation_matrix);
    }

    Displacement last_delta(trajectory.at(trajectory.size()-1)*(trajectory.at(trajectory.size()-2).inverse()));
    Twist initial_velocity = last_delta.log();

    initial_velocity *= 1.0 / deltaTime;

    createNewFilter(trajectory, initial_velocity, ransac_best_trial_inliers);
}

void RigidBodyTracker::createNewFilter(std::vector<Displacement> const& initialTrajectory,
                                       Twist const& initialVelocity,
                                       std::vector<int> const& initialSupportingFeatures)
{
    int newRigidBodyID = ++rigidBodyIDGenerator;
    kalmanFilters.emplace_back(new RigidBodyEKF(newRigidBodyID, initialTrajectory, initialVelocity, &params.ekf, &featureDb));

    auto& newRigidBody = kalmanFilters.back();
    for (int supporting_feat_id : initialSupportingFeatures)
    {
        newRigidBody->addSupportingFeature(supporting_feat_id);
    }
    std::cout << "Created new filter with " << initialSupportingFeatures.size()
              << " features" << std::endl;
}

}
