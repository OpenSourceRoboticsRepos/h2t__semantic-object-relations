#pragma once

#include "JointFilter.h"

namespace kinrel
{

class RigidJointFilter : public JointFilter
{
public:
    RigidJointFilter();

    void initialize() override;

    void predictState(double time_interval) override;

    void predictMeasurement() override;

    void correctState() override;

    JointType getType() const override { return JointType::Rigid; }

    RigidBodyState getPredictedStateInSensorFrame() const override;

    void estimateMeasurementHistoryLikelihood() override;
    void estimateUnnormalizedModelProbability() override;

private:
    double motion_memory_prior = 0.0;
};

}
