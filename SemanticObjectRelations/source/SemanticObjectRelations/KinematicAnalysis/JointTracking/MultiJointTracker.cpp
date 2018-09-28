#include "MultiJointTracker.h"

#include <iostream>

namespace kinrel
{

MultiJointTracker::MultiJointTracker(const JointTrackerParameters &params)
    : params(params)
{
    // TODO: Initialization
}

MultiJointTrackerResult MultiJointTracker::process(const MultiRigidBodyState& measurement, double timestamp)
{
    setMeasurement(measurement, timestamp);

    if (!firstFrame)
    {
        correctState();
    }
    firstFrame = false;

    estimateJointFilterProbabilities();

    double deltaTime = measurement_timestamp - previous_measurement_timestamp;
    predictState(deltaTime);
    predictMeasurement();

    MultiJointTrackerResult result;
    // Prediction from joint tracker to rigid body tracker
    result.state = &joint_combined_filters;
    result.measurementPrediction = predicted_measurement;
    return result;
}

void MultiJointTracker::predictState(double time_interval)
{
    // Call predict state on all single joint filters
    for (auto& pair  : joint_combined_filters)
    {
        CombinedJointFilter& filter = pair.second;
        filter.predictState(time_interval);
    }
}

void MultiJointTracker::predictMeasurement()
{
    // We query the predictions from each joint
    // In order to propagate a prediction to the lower level, it must fulfill:
    //  1) It is not a prediction from a disconnected joint (we could remove this condition, it would be ignored at the lower level)
    //  2) There should be only one prediction for a rigid body. The prediction with highest likelihood gets propagated
    predicted_measurement.clear();

    RigidBodyState pose_and_vel_one_rb;

    std::map<int, double> rbid_predicted_and_likelihood;
    std::map<int, RigidBodyState> rbid_predicted_and_predictions;
    for (auto& pair : joint_combined_filters)
    {
        CombinedJointFilter& filter = pair.second;
        filter.predictMeasurement();
        int rbid_predicted = pair.first.second;

        JointFilter const& most_probable_joint_hypothesis = filter.getMostProbableJointFilter();

        // The prediction is useful only if the bodies are not disconnected
        if(most_probable_joint_hypothesis.getType() == JointType::Disconnected)
        {
            continue;
        }
        // Only one prediction per RB
        auto previous_prediction_it = rbid_predicted_and_likelihood.find(rbid_predicted);
        // If we already have a prediction for this (second) rigid body, we check which of the two generating models has higher probability
        double currentProbability = most_probable_joint_hypothesis.getProbabilityOfJointFilter();
        if (previous_prediction_it != rbid_predicted_and_likelihood.end())
        {
            // If the new prediction comes from a model that is more likely, we take this prediction
            double previousProbability = previous_prediction_it->second;
            if (previousProbability < currentProbability)
            {
                std::cout << "MultiJointTracker.predictMeasurement: " << "Replacing previous prediction with prediction from "
                            << toString(most_probable_joint_hypothesis.getType()) << std::endl;

                pose_and_vel_one_rb = most_probable_joint_hypothesis.getPredictedStateInSensorFrame();
                pose_and_vel_one_rb.id = rbid_predicted;

                rbid_predicted_and_predictions[rbid_predicted] = pose_and_vel_one_rb;
                rbid_predicted_and_likelihood[rbid_predicted] = currentProbability;
            }
        }
        // If we don't have any prediction for this (second) rigid body, we use this prediction
        else
        {
//            std::cout << "MultiJointTracker.predictMeasurement: " << "Using prediction from "
//                        << toString(most_probable_joint_hypothesis.getType()) << std::endl;

            pose_and_vel_one_rb = most_probable_joint_hypothesis.getPredictedStateInSensorFrame();
            pose_and_vel_one_rb.id = rbid_predicted;

            rbid_predicted_and_predictions[rbid_predicted] = pose_and_vel_one_rb;
            rbid_predicted_and_likelihood[rbid_predicted] = currentProbability;
        }
    }

    // We collect all the best predictions into the vector of predicted measurements
    for (auto& pair : rbid_predicted_and_predictions)
    {
        RigidBodyState& state = pair.second;
        predicted_measurement.push_back(state);
    }

}

void MultiJointTracker::setMeasurement(const MultiRigidBodyState &measurement, double timestamp)
{
    previous_measurement_timestamp = measurement_timestamp;
    measurement_timestamp = timestamp;

    std::swap(previous_rcvd_poses_and_vels, last_rcvd_poses_and_vels);
    last_rcvd_poses_and_vels = measurement;

    // This implements a circular buffer. Should we use one explicitly?
    n_previous_rcvd_poses_and_vels.push_back(measurement);
    if ((int)n_previous_rcvd_poses_and_vels.size() > params.min_num_frames_for_new_rb)
    {
        n_previous_rcvd_poses_and_vels.pop_front();
    }

    size_t rrb_idx_begin = 0;
    size_t rrb_idx_end = 0;

    // We do not make ks_analysis type configurable (always do full analysis)
    rrb_idx_begin = 0;
    rrb_idx_end = last_rcvd_poses_and_vels.size();

    // This loop iterates over all possible pairs of rigid bodies in the measurement
    // rrb: Reference rigid body
    // srb: Second rigid body (moving in relation to the reference)
    for (size_t rrb_idx = rrb_idx_begin; rrb_idx < rrb_idx_end; rrb_idx++)
    {
        auto& r_state = last_rcvd_poses_and_vels.at(rrb_idx);
        for (size_t srb_idx = rrb_idx + 1; srb_idx < last_rcvd_poses_and_vels.size(); srb_idx++)
        {
            auto& s_state = last_rcvd_poses_and_vels.at(srb_idx);
            // Extract RB ids
            int rrb_id = r_state.id;
            int srb_id = s_state.id;

            auto rrb_srb_ids = std::make_pair(rrb_id, srb_id);

            // Check if this pair of rbs were observed before -> joint was estimated before
            auto prev_joint_combined_filter_it = joint_combined_filters.find(rrb_srb_ids);

            // If this is a new pair of RB not analyzed before
            if (prev_joint_combined_filter_it != joint_combined_filters.end())
            {
                // It was previously stored -> Use it and pass the new measurements
                JointMeasurement jointMeasurement = {last_rcvd_poses_and_vels.at(rrb_idx),
                                                  last_rcvd_poses_and_vels.at(srb_idx) };
                prev_joint_combined_filter_it->second.setMeasurement(jointMeasurement, measurement_timestamp);
            }
        }
    }
}

void MultiJointTracker::correctState()
{
    // I create a new one so that the joints are either created, corrected, or deleted if there is no more information about them
    MultiJointState corrected_joint_combined_filters;

    size_t rrb_idx_begin = 0;
    size_t rrb_idx_end = 0;


    // case FULL_ANALYSIS:
    rrb_idx_begin = 0;
    rrb_idx_end = last_rcvd_poses_and_vels.size();

    for (size_t rrb_idx = rrb_idx_begin; rrb_idx < rrb_idx_end; rrb_idx++)
    {
        for (size_t srb_idx = rrb_idx + 1; srb_idx < last_rcvd_poses_and_vels.size(); srb_idx++)
        {
            // Extract RB ids
            int rrb_id = last_rcvd_poses_and_vels.at(rrb_idx).id;
            int srb_id = last_rcvd_poses_and_vels.at(srb_idx).id;

            std::pair<int, int> rrb_srb_ids = std::make_pair(rrb_id, srb_id);

            // Check if this pair of rbs were observed before and we already have a joint filter for it
            auto prev_joint_combined_filter_it = joint_combined_filters.find(rrb_srb_ids);

            // If we don't have a joint filter for it
            if (prev_joint_combined_filter_it == joint_combined_filters.end())
            {
                // If it is the very first time we see this pair rrb-srb (probably because it is the first frame we track the srb)
                if (precomputing_counter.find(rrb_srb_ids) == precomputing_counter.end())
                {
                    // 1)
                    // We create an entry for this pair rrb-srb into our counter and set the counter to zero
                    precomputing_counter[rrb_srb_ids] = 0;

                    // 2)
                    // We store the pose of the reference rigid body at the frame/time step when the new (second) rb was detected
                    // Since we estimate an initial trajectory of length _min_num_frames_for_new_rb we query the pose of the
                    // reference rigid body _min_num_frames_for_new_rb frames before
                    // Actually, we are not sure that the reference rb existed _min_num_frames_for_new_rb before
                    // so we query the oldest in our accumulator
                    Displacement rrb_pose_at_srb_birthday_in_sf_twist = Displacement::Identity();
                    auto acc_frames_it = n_previous_rcvd_poses_and_vels.begin();
                    auto acc_frames_end = n_previous_rcvd_poses_and_vels.end();

                    for(; acc_frames_it !=  acc_frames_end; acc_frames_it++)
                    {
                        for (RigidBodyState& state : *acc_frames_it)
                        //for(int rb_prev_idx = 0; rb_prev_idx < (*acc_frames_it)->rb_poses_and_vels.size(); rb_prev_idx++)
                        {
                            // The RRB was existing in the previous frame
                            if(state.id == rrb_id)
                            {
                                rrb_pose_at_srb_birthday_in_sf_twist = state.pose.mean;
                            }
                        }
                    }
                    rrb_pose_at_srb_birthday_in_sf[rrb_srb_ids] = rrb_pose_at_srb_birthday_in_sf_twist;

                    // 3)
                    // We store the first pose of the second rigid body
                    // Due to the initial trajectory estimation, the first pose received is actually not really the first pose.
                    // Before, with the OMIP version that does NOT place the body frames at the centroid of the body we could assume that the first pose
                    // of the body wrt the sensor was the identity
                    // Now, with the OMIP version that places the body frames at the centroid of the body that assumption does not hold any longer
                    // SOLUTION: at the first frame/time step we get from the RBTracker in the field centroid of the rigid body the centroid we used for the trajectory estimation
                    // We can use this centroid as initial translation
                    Displacement srb_pose_at_srb_birthday_in_sf_twist = Displacement::Identity();

                    for (RigidBodyState const& state : last_rcvd_poses_and_vels)
                    {
                        // The SRB was existing in the previous frame
                        if (state.id == srb_id)
                        {
                            srb_pose_at_srb_birthday_in_sf_twist.setTranslation(state.centroid);
                        }
                    }

                    srb_pose_at_srb_birthday_in_sf[rrb_srb_ids] = srb_pose_at_srb_birthday_in_sf_twist;
                }
                else
                {
                    // FIXME: Why is this variable not used?
                    // Tist new_twist = last_rcvd_poses_and_vels.at(srb_idx).pose;

                    // We accumulate _min_joint_age_for_ee iterations (pairs of poses) to initialize the filters with a better estimation
                    if (precomputing_counter[rrb_srb_ids] >= params.min_joint_age_for_ee)
                    {
                        // We need to create a new combined joint filter using
                        // * params: Configuration parameters
                        // * initial measurement: Current state of two linked rigid bodies and their initial poses
                        // => Then we need to run some initialization code

                        // This creates a new combined filter using the default constructor
                        CombinedJointFilter& newFilter = corrected_joint_combined_filters[rrb_srb_ids];
                        newFilter.setParams(params);

                        JointMeasurement measurement;
                        measurement.r = last_rcvd_poses_and_vels.at(rrb_idx);
                        measurement.s = last_rcvd_poses_and_vels.at(srb_idx);
                        newFilter.setInitialMeasurement(measurement,
                                                        rrb_pose_at_srb_birthday_in_sf[rrb_srb_ids],
                                                        srb_pose_at_srb_birthday_in_sf[rrb_srb_ids]);

                        newFilter.initialize();
                    }
                    else
                    {
                        precomputing_counter[rrb_srb_ids] += 1;
                    }
                }
            }
            else
            {
                prev_joint_combined_filter_it->second.correctState();
                corrected_joint_combined_filters.insert(std::move(*prev_joint_combined_filter_it));
            }
        }
    }

    joint_combined_filters = std::move(corrected_joint_combined_filters);
    //this->_reflectState();
}

void MultiJointTracker::estimateJointFilterProbabilities()
{
    for (auto& pair : joint_combined_filters)
    {
        CombinedJointFilter& filter = pair.second;
        filter.estimateJointFilterProbabilities();
    }
}

}
