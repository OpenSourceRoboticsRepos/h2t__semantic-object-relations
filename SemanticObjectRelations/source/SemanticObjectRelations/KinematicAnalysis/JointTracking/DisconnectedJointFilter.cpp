#include "DisconnectedJointFilter.h"

#include <random>

namespace kinrel
{


DisconnectedJointFilter::DisconnectedJointFilter()
{
    unnormalized_model_probability = 0.8;
}

RigidBodyState DisconnectedJointFilter::getPredictedStateInSensorFrame() const
{
    RigidBodyState hypothesis;

    // Pose
    // We just give a random prediction
    std::default_random_engine generator;
    std::uniform_real_distribution<double> distr(-100.0, 100.0); // define the range
    Eigen::Twistd srb_delta_pose_in_sf_next = Eigen::Twistd(distr(generator),distr(generator),distr(generator),
                                                      distr(generator),distr(generator),distr(generator) );

    hypothesis.pose = srb_delta_pose_in_sf_next.exp();

    // If the bodies are disconnected, we cannot use the kinematic structure to give an accurate predition
    for (unsigned int i = 0; i < 6; i++)
    {
        for (unsigned int j = 0; j < 6; j++)
        {
            if(i == j)
            {
                hypothesis.poseCovariance(j, i) = 1.0e6;
            }
            else
            {
                hypothesis.poseCovariance(j, i) = 1.0e3;
            }
        }
    }

    // Velocity
    // We just give a random prediction
    Eigen::Twistd srb_vel_in_sf_next = Eigen::Twistd(distr(generator),distr(generator),distr(generator),
                                                      distr(generator),distr(generator),distr(generator) );

    hypothesis.velocity = srb_vel_in_sf_next;

    // If the bodies are disconnected, we cannot use the kinematic structure to give an accurate predition
    for (unsigned int i = 0; i < 6; i++)
    {
        for (unsigned int j = 0; j < 6; j++)
        {
            if(i == j)
            {
                hypothesis.velocityCovariance(j, i) = 1.0e6;
            }
            else
            {
                hypothesis.velocityCovariance(j, i) = 1.0e3;
            }
        }
    }

    return hypothesis;
}

void DisconnectedJointFilter::predictState(double time_interval)
{
    // Do nothing
}

void DisconnectedJointFilter::predictMeasurement()
{
    // Do nothing
}

void DisconnectedJointFilter::correctState()
{
    // Do nothing
}

}


void kinrel::DisconnectedJointFilter::estimateMeasurementHistoryLikelihood()
{
}

void kinrel::DisconnectedJointFilter::estimateUnnormalizedModelProbability()
{
}
