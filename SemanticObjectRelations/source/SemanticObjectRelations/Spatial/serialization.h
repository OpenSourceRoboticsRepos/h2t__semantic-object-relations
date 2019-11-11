#pragma once

#include <vector>

#include "SpatialGraph.h"


namespace semrel
{

    std::vector<std::vector<int>> serialize(const SpatialGraph& graph);

    SpatialGraph deserialize(const std::vector<std::vector<int>>& ssr_matrix);

}

