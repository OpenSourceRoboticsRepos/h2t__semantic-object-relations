#include "FeatureDatabase.h"

namespace kinrel
{


void FeatureDatabase::beginUpdate()
{
    // We clear the set of alive feature IDs at the beginning of the update.
    // That way, we know which features have been added, i.e. are still alive.
    alive.clear();
}

void FeatureDatabase::endUpdate()
{
    // Delete all features from the data base that has not been updated in the last loop
    for (auto iter = features.begin(); iter != features.end();)
    {
        int id = iter->first;
        if (alive.count(id))
        {
            ++iter;
        }
        else
        {
            iter = features.erase(iter);
        }
    }
    time += 1;
}

bool FeatureDatabase::add(int id, FeaturePosition position)
{
    alive.insert(id);

    auto iter = features.find(id);
    bool isNew = iter == features.end();
    if (isNew)
    {
        Feature newFeature(id, time);
        auto result = features.emplace(id, newFeature);
        iter = result.first;
    }

    iter->second.addLocation(position);
    return isNew;
}

bool FeatureDatabase::isStored(int id) const
{
    return get(id) != nullptr;
}

const Feature* FeatureDatabase::get(int id) const
{
    auto iter = features.find(id);
    if (iter == features.end())
    {
        return nullptr;
    }
    else
    {
        return &iter->second;
    }
}

}
