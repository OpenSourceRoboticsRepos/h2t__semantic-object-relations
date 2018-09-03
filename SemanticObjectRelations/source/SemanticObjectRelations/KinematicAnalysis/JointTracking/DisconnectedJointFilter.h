#pragma once

#include "JointFilter.h"

namespace kinrel
{


class DisconnectedJointFilter : public JointFilter
{
public:
    DisconnectedJointFilter();

    // Default implementation is sufficient
    //double getProbabilityOfJointFilter() const override;

    JointType getType() const override { return JointType::Disconnected; }

    RigidBodyState getPredictedStateInSensorFrame() const override;

    void predictState(double time_interval) override;

    void predictMeasurement() override;

    void correctState() override;

    void estimateMeasurementHistoryLikelihood() override;
    void estimateUnnormalizedModelProbability() override;
};

}
