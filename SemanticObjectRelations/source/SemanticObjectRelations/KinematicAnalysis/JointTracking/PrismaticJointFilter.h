#pragma once

#include "JointFilter.h"
#include "BFL.h"

#include <memory>

namespace kinrel
{

struct PrismaticFilterState
{
    Eigen::Vector4d mean;
    Eigen::Matrix4d covariance;
};

class PrismaticFilterImpl
{
public:
    virtual ~PrismaticFilterImpl() = default;

    virtual void initialize(JointTrackerParameters const& params,
                            Eigen::Vector3d joint_orientation,
                            double joint_state,
                            double joint_velocity) = 0;

    virtual void predictState(JointTrackerParameters const& params,
                              double deltaTime,
                              double joint_orientation_phi,
                              double joint_orientation_theta) = 0;

    virtual Eigen::Twistd predictMeasurement() = 0;

    virtual PrismaticFilterState correctState(Eigen::Twistd deltaPose,
                                              Covariance6D delta_pose_cov) = 0;

    virtual Covariance6D getMeasurementCovariance() = 0;

    virtual Eigen::Vector4d getMean() = 0;
};

class PrismaticJointFilter : public JointFilter
{
public:
    PrismaticJointFilter();

    void initialize() override;

    void predictState(double time_interval) override;

    void predictMeasurement() override;

    void correctState() override;

    JointType getType() const override { return JointType::Prismatic; }

    RigidBodyState getPredictedStateInSensorFrame() const override;

    void estimateMeasurementHistoryLikelihood() override;
    void estimateUnnormalizedModelProbability() override;

private:
    std::unique_ptr<PrismaticFilterImpl> impl;
};

}
