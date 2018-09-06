#include "CombinedJointFilter.h"

namespace kinrel
{


static int g_CombinedJointFilterID = 0;

CombinedJointFilter::CombinedJointFilter()
{
    id = g_CombinedJointFilterID++;
    normalizing_term = 0.25;

    for (JointFilter* filter : filters())
    {
        filter->setID(id);
    }
    joint_normalized_prediction_errors.fill(-1.0);
}

void CombinedJointFilter::setParams(const JointTrackerParameters& params)
{
    this->params = &params;
    for (JointFilter* filter : filters())
    {
        filter->setParams(params);
    }
}

void CombinedJointFilter::setInitialMeasurement(const JointMeasurement &measurement, Eigen::Displacementd rrb_pose_at_srb_birthday_in_sf, Eigen::Displacementd srb_pose_at_srb_birthday_in_sf)
{
    for (JointFilter* filter : filters())
    {
        filter->setInitialMeasurement(measurement, rrb_pose_at_srb_birthday_in_sf, srb_pose_at_srb_birthday_in_sf);
    }
}

void CombinedJointFilter::initialize()
{
    for (JointFilter* filter: filters())
    {
        filter->initialize();
    }
}

void CombinedJointFilter::setMeasurement(const JointMeasurement &measurement, double timestamp)
{
    for (JointFilter* filter : filters())
    {
        filter->setMeasurement(measurement, timestamp);
    }
}

void CombinedJointFilter::predictMeasurement()
{
    for (JointFilter* filter : filters())
    {
        filter->predictMeasurement();
    }
}

void CombinedJointFilter::predictState(double time_interval)
{
    for (JointFilter* filter : filters())
    {
        filter->predictState(time_interval);
    }
}

void CombinedJointFilter::correctState()
{
    for (JointFilter* filter : filters())
    {
        filter->correctState();
    }
}

void CombinedJointFilter::estimateJointFilterProbabilities()
{
    for (JointFilter* filter : filters())
    {
        filter->estimateMeasurementHistoryLikelihood();
        filter->estimateUnnormalizedModelProbability();
    }
    // normalizeJointFilterProbabilities();
}

JointFilter& CombinedJointFilter::getMostProbableJointFilter()
{
    double max_probability_of_a_model = 0.0;
    JointFilter* most_probable_joint_type = &disconnectedFilter;
    for (JointFilter* filter : filters())
    {
        double probability_of_a_model =filter->getProbabilityOfJointFilter();
        if (probability_of_a_model > max_probability_of_a_model)
        {
            max_probability_of_a_model = probability_of_a_model;
            most_probable_joint_type = filter;
        }
    }
    return *most_probable_joint_type;
}

std::array<JointFilter*, JointTypes::COUNT> CombinedJointFilter::filters()
{
    std::array<JointFilter*, JointTypes::COUNT> result;
    result[JointType::Disconnected] = &disconnectedFilter;
    result[JointType::Rigid] = &rigidFilter;
    result[JointType::Prismatic] = &prismaticFilter;
    result[JointType::Revolute] = &revoluteFilter;
    return result;
}


}
