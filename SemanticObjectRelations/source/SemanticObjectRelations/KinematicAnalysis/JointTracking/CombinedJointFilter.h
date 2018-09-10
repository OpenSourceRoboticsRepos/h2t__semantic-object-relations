#pragma once

#include "JointFilter.h"
#include "DisconnectedJointFilter.h"
#include "RigidJointFilter.h"
#include "PrismaticJointFilter.h"
#include "RevoluteJointFilter.h"

namespace kinrel
{

/**
 * @brief The CombinedJointFilter class tracks all possible joint types.
 * The most probable joint type can be predicted.
 */
class CombinedJointFilter
{
public:
    CombinedJointFilter();

    void setParams(JointTrackerParameters const& params);

    void setInitialMeasurement(JointMeasurement const& measurement,
                               Eigen::Displacementd rrb_pose_at_srb_birthday_in_sf,
                               Eigen::Displacementd srb_pose_at_srb_birthday_in_sf);

    void initialize();

    void setMeasurement(JointMeasurement const& measurement, double timestamp);

    void predictMeasurement();

    void predictState(double time_interval);

    void correctState();

    void estimateJointFilterProbabilities();

    void normalizeJointFilterProbabilities();

    JointFilter& getMostProbableJointFilter();

    std::array<JointFilter*, JointType::COUNT> filters();

    int id = 0;
private:
    double normalizing_term = 0.0;
    JointTrackerParameters const* params = nullptr;


    // Contains the probabilities of each joint type
    std::array<double, JointType::COUNT> joint_normalized_prediction_errors;

    DisconnectedJointFilter disconnectedFilter;
    RigidJointFilter rigidFilter;
    PrismaticJointFilter prismaticFilter;
    RevoluteJointFilter revoluteFilter;
};

}
