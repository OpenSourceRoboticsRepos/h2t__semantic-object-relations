#pragma once

#include "CombinedJointFilter.h"

#include <deque>
#include <map>

namespace kinrel
{

typedef std::map<std::pair<int, int>, CombinedJointFilter> MultiJointState;

class MultiJointTracker
{
public:
    explicit MultiJointTracker(JointTrackerParameters const& params = JointTrackerParameters());

    void predictState(double time_interval);

    void predictMeasurement();

    void setMeasurement(MultiRigidBodyState const& measurement, double timestamp);

    void correctState();

    void estimateJointFilterProbabilities();

    MultiJointState& getState() { return joint_combined_filters; }

    double measurement_timestamp = 0.0;
    MultiRigidBodyState predicted_measurement;

private:
    JointTrackerParameters params;

    double previous_measurement_timestamp = 0.0;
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
    std::map<std::pair<int, int>, Eigen::Displacementd> rrb_pose_at_srb_birthday_in_sf;
    // Save the pose of the SRB in the SF when the SRB was born
    std::map<std::pair<int, int>, Eigen::Displacementd> srb_pose_at_srb_birthday_in_sf;
};

}
