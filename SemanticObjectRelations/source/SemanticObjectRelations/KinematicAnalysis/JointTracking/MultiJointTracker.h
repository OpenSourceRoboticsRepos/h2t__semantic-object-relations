#pragma once

#include "CombinedJointFilter.h"

#include <boost/optional.hpp>
#include <deque>
#include <map>

namespace kinrel
{

typedef std::map<std::pair<int, int>, CombinedJointFilter> MultiJointState;

struct MultiJointTrackerResult
{
    MultiJointState const* state;
    MultiRigidBodyState measurementPrediction;
};

class MultiJointTracker
{
public:
    explicit MultiJointTracker(JointTrackerParameters const& params = JointTrackerParameters());

    MultiJointTrackerResult process(MultiRigidBodyState const& measurement, double timestamp);

private:
    void predictState(double time_interval);

    void predictMeasurement();

    void setMeasurement(MultiRigidBodyState const& measurement, double timestamp);

    void correctState();

    void estimateJointFilterProbabilities();

private:
    bool firstFrame = true;
    JointTrackerParameters params;

    double measurement_timestamp = 0.0;
    double previous_measurement_timestamp = 0.0;
    MultiRigidBodyState predicted_measurement;

    MultiRigidBodyState previous_rcvd_poses_and_vels;
    MultiRigidBodyState last_rcvd_poses_and_vels;
    std::deque<MultiRigidBodyState> n_previous_rcvd_poses_and_vels;

    // One filter for each pair of RBs
    MultiJointState joint_combined_filters;

    // FIXME: This associated data should be stored together
    //        (maybe even with the joint data)

    // Reject the first transformations so that the RBM is more stable
    std::map<std::pair<int, int>, int> precomputing_counter;
    // Save the pose of the RRB in the SF when the SRB was born
    std::map<std::pair<int, int>, Displacement> rrb_pose_at_srb_birthday_in_sf;
    // Save the pose of the SRB in the SF when the SRB was born
    std::map<std::pair<int, int>, Displacement> srb_pose_at_srb_birthday_in_sf;
};

}
