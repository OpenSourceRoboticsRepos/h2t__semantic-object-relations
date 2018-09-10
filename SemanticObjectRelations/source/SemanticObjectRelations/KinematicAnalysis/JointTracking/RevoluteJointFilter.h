#pragma once

#include "JointFilter.h"
#include "BFL.h"

#include <memory>

namespace kinrel
{

class RevoluteJointFilter : public JointFilter
{
public:
    RevoluteJointFilter();

    RevoluteJointFilter(RevoluteJointFilter const& other) = delete;
    RevoluteJointFilter& operator = (RevoluteJointFilter const& other) = delete;

    RevoluteJointFilter(RevoluteJointFilter&& other);
    RevoluteJointFilter& operator = (RevoluteJointFilter&& other);

    ~RevoluteJointFilter();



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
    std::unique_ptr<BFL::LinearAnalyticConditionalGaussian> sys_PDF;
    std::unique_ptr<BFL::LinearAnalyticSystemModelGaussianUncertainty> sys_MODEL;
    std::unique_ptr<BFL::NonLinearRevoluteMeasurementPdf> meas_PDF;
    std::unique_ptr<BFL::AnalyticMeasurementModelGaussianUncertainty> meas_MODEL;
    std::unique_ptr<BFL::ExtendedKalmanFilter> ekf;

    double accumulated_rotation = 0.0;
};

}
