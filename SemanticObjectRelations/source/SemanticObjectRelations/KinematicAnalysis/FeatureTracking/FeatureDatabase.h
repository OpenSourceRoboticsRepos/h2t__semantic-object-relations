#pragma once

#include "Feature.h"

#include <set>
#include <map>

namespace kinrel
{

/**
 * @brief The FeatureDatabase keeps track of feature over multiple frames.
 */
class FeatureDatabase
{
public:
    void beginUpdate();

    void endUpdate();

    bool add(int id, FeaturePosition position);

    bool isStored(int id) const;

    Feature const* get(int id) const;

    std::set<int> const& aliveIDs() const { return alive; }

private:
    int time = 0;
    std::set<int> alive;
    std::map<int, Feature> features;
};

}
