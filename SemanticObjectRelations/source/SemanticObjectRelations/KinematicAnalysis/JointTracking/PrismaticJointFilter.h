#pragma once

#include "JointFilter.h"
#include "BFL.h"

#include <memory>

namespace kinrel
{

class PrismaticJointFilter : public JointFilter
{
public:
    PrismaticJointFilter();

    PrismaticJointFilter(PrismaticJointFilter const& other) = delete;
    PrismaticJointFilter& operator = (PrismaticJointFilter const& other) = delete;

    PrismaticJointFilter(PrismaticJointFilter&& other);
    PrismaticJointFilter& operator = (PrismaticJointFilter&& other);

    ~PrismaticJointFilter();


    void initialize() override;

    void predictState(double time_interval) override;

    void predictMeasurement() override;

    void correctState() override;

    JointType getType() const override { return JointType::Prismatic; }

    RigidBodyState getPredictedStateInSensorFrame() const override;

    void estimateMeasurementHistoryLikelihood() override;
    void estimateUnnormalizedModelProbability() override;

private:
    std::unique_ptr<BFL::LinearAnalyticConditionalGaussian> sys_PDF;
    std::unique_ptr<BFL::LinearAnalyticSystemModelGaussianUncertainty> sys_MODEL;
    std::unique_ptr<BFL::NonLinearPrismaticMeasurementPdf> meas_PDF;
    std::unique_ptr<BFL::AnalyticMeasurementModelGaussianUncertainty> meas_MODEL;
    std::unique_ptr<BFL::ExtendedKalmanFilter> ekf;
};

}
