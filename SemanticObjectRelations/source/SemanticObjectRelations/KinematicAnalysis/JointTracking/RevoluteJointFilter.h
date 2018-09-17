#pragma once

#include "JointFilter.h"
#include "BFL.h"

#include <memory>

namespace kinrel
{

typedef Eigen::Matrix<double, 7, 1> RevoluteStateVector;
typedef Eigen::Matrix<double, 7, 7> RevoluteCovariance;

struct RevoluteFilterState
{
    RevoluteStateVector mean;
    RevoluteCovariance covariance;
};

class RevoluteFilterImpl
{
public:
    virtual ~RevoluteFilterImpl() = default;

    virtual void initialize(JointTrackerParameters const& params,
                            Eigen::Vector3d joint_position,
                            Eigen::Vector3d joint_orientation,
                            double joint_state,
                            double joint_velocity) = 0;

    virtual void predictState(JointTrackerParameters const& params,
                              double deltaTime) = 0;

    virtual Eigen::Twistd predictMeasurement() = 0;

    virtual RevoluteFilterState correctState(JointTrackerParameters const& params,
                                             Eigen::Twistd deltaPose,
                                             Covariance6D delta_pose_cov) = 0;

    virtual Covariance6D getMeasurementCovariance() = 0;

    virtual RevoluteStateVector getMean() = 0;
};

class RevoluteJointFilter : public JointFilter
{
public:
    RevoluteJointFilter();

    void initialize() override;

    void predictState(double time_interval) override;

    void predictMeasurement() override;

    void correctState() override;

    JointType getType() const override { return JointType::Revolute; }

    RigidBodyState getPredictedStateInSensorFrame() const override;

    void estimateMeasurementHistoryLikelihood() override;
    void estimateUnnormalizedModelProbability() override;

    Eigen::Vector3d initial_joint_orientation;
    Eigen::Vector3d linear_part;
    Eigen::Vector3d ori_cross_linear;
    double initial_joint_state;

private:
    std::unique_ptr<RevoluteFilterImpl> impl;

    double accumulated_rotation = 0.0;
};

}
