#pragma once

#include "FeatureTypes.h"

namespace kinrel
{

struct Feature
{
    int id = 0;
    int initialFrameNumber = 0;
    FeatureTrajectory trajectory;

    Feature() = default;

    Feature(int id, int initialFrame)
        : id(id)
        , initialFrameNumber(initialFrame)
    { }

    FeaturePosition initialLocation() const
    {
        if (trajectory.empty())
        {
            return FeaturePosition::Zero();
        }
        return trajectory.front();
    }

    FeaturePosition lastLocation() const
    {
        if (trajectory.empty())
        {
            throw std::runtime_error("Feature trajectory is empty when last location is requested");
        }
        else
        {
            return trajectory.back();
        }
    }

    FeaturePosition nToLastLocation(std::size_t frames_to_last) const
    {
        if (trajectory.size() < frames_to_last + 1)
        {
            return FeaturePosition::Zero();
        }
        else
        {
            return trajectory[trajectory.size() - frames_to_last - 1];
        }
    }

    FeaturePosition nextToLastLocation() const
    {
        if (trajectory.size() < 2)
        {
            return FeaturePosition::Zero();
        }
        else
        {
            return trajectory[trajectory.size() - 2];
        }
    }

    int age() const
    {
        // Since each feature is tracked every frame, and discarded if we do not find it,
        // the size of the trajectory is the age of the feature in frames/steps.
        return (int)trajectory.size();
    }

    void addLocation(FeaturePosition location)
    {
        trajectory.push_back(location);
    }
};

}
