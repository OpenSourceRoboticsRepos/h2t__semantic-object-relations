#pragma once

#include "RigidBodyEKF.h"

namespace kinrel
{


enum class RigidBodyEnvironmentTrackerType
{
    ICP,
    EKF
};

/**
 * @brief The StaticEnvironmentFilter class
 *
 * We want to handle the background as a simple filter.
 * Is this the best idea?
 */
class RigidBodyEnvironmentEKF : public RigidBodyEKF
{
public:

    RigidBodyEnvironmentEKF(RigidBodyEKFParameters const& params);

    // RigidBodyEKF interface
    void predictState(double timeDelta) override;
    void correctState(FeatureDatabase const& featureDb) override;
    void addSupportingFeature(FeatureDatabase const& featureDb, int supporting_feat_id) override;

private:
    int max_iterations = 100;
    double tf_epsilon_linear = 1.0e-8;
    double tf_epsilon_angular = 1.7e-9;

    RigidBodyEnvironmentTrackerType type = RigidBodyEnvironmentTrackerType::EKF;
};

}
