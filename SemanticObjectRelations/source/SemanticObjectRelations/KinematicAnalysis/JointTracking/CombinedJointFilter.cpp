#include "CombinedJointFilter.h"

namespace kinrel
{


static int g_CombinedJointFilterID = 0;

CombinedJointFilter::CombinedJointFilter()
{
    // Move this to initialize()! This is called more than once due to value semantic!
    // The map constructs combinedJointFilters multiple times

}

void CombinedJointFilter::setParams(const JointTrackerParameters& params)
{
    this->params = &params;
    for (JointFilter* filter : filters())
    {
        filter->setParams(params);
    }
}

void CombinedJointFilter::setInitialMeasurement(
        const JointMeasurement &measurement,
        Displacement const& rrb_pose_at_srb_birthday_in_sf,
        Displacement const& srb_pose_at_srb_birthday_in_sf)
{
    for (JointFilter* filter : filters())
    {
        filter->setInitialMeasurement(measurement, rrb_pose_at_srb_birthday_in_sf, srb_pose_at_srb_birthday_in_sf);
    }
}

void CombinedJointFilter::initialize()
{
    id = g_CombinedJointFilterID++;
    normalizing_term = 0.25;

    for (JointFilter* filter : filters())
    {
        filter->setID(id);
    }
    joint_normalized_prediction_errors.fill(-1.0);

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
    normalizeJointFilterProbabilities();
}

void CombinedJointFilter::normalizeJointFilterProbabilities()
{
    normalizing_term = 0.0;
    double sum_of_unnormalized_model_probabilities = 0.0;

    // First we iterate over all the joints and collect their unnormalized likelihoods
    // Except the disconnected joint that is already normalized!
    for (JointFilter* filter : filters())
    {
        sum_of_unnormalized_model_probabilities +=
                filter->getUnnormalizedProbabilityOfJointFilter();
    }

    //double normalized_disconnected_probability = this->_joint_filters[DISCONNECTED_JOINT]->getProbabilityOfJointFilter();
    normalizing_term = sum_of_unnormalized_model_probabilities;

    // If the normalizing term is 0 the probabilities would become infinite!
    if(normalizing_term < 1.0e-5)
    {
        normalizing_term = 1.0e-5;
    }

    for (JointFilter* filter : filters())
    {
        filter->setNormalizingTerm(normalizing_term);
    }
}

JointFilter const& CombinedJointFilter::getMostProbableJointFilter() const
{
    double max_probability_of_a_model = 0.0;
    JointFilter const* most_probable_joint_type = &disconnectedFilter;
    for (JointFilter const* filter : filters())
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

std::array<JointFilter const*, JointTypes::COUNT> CombinedJointFilter::filters() const
{
    std::array<JointFilter const*, JointTypes::COUNT> result;
    result[JointType::Disconnected] = &disconnectedFilter;
    result[JointType::Rigid] = &rigidFilter;
    result[JointType::Prismatic] = &prismaticFilter;
    result[JointType::Revolute] = &revoluteFilter;
    return result;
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
