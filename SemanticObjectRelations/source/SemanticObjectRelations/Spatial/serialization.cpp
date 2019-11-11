#include "serialization.h"


using namespace semrel;


std::vector<std::vector<int>> semrel::serialize(const SpatialGraph& graph)
{
    const size_t dim = graph.numVertices();
    std::vector<std::vector<int>> serialised_ssr_matrix(dim, std::vector<int>(dim));

    for (size_t i = 0; i < dim; ++i)
    {
        for (size_t j = 0; j < dim; ++j)
        {
            /*
            serialised_ssr_matrix.at(i).at(j) =
                    graph.edge(graph.vertex(i), graph.vertex(j)).serialize();
            */
        }
    }

    return serialised_ssr_matrix;
}


SpatialGraph semrel::deserialize(const std::vector<std::vector<int>>& ssr_matrix)
{
    const unsigned long dim = ssr_matrix.size();
    (void) dim;
    SpatialGraph unserialised_ssr_matrix; //{dim, std::vector<relations>(dim)};
#if 0

    for (unsigned int i = 0; i < ssr_matrix.size(); ++i)
    {
        for (unsigned int j = 0; j < ssr_matrix.size(); ++j)
        {
            unserialised_ssr_matrix.at(i).at(j) = ssr_matrix.at(i).at(j);
        }
    }
#endif

    return unserialised_ssr_matrix;
}

