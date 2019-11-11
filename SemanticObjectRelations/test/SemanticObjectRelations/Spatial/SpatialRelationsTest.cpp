
#include <SemanticObjectRelations/Spatial.h>

#include <boost/test/unit_test.hpp>
#include <boost/test/test_tools.hpp>

#include "../ShapeListFixture.h"

using namespace semrel;


using test::ShapeListFixture;


BOOST_AUTO_TEST_SUITE(SpatialRelationsTest)


ShapeID makeID(size_t x, size_t y, size_t z)
{
    return ShapeID(static_cast<long>(x * 100 + y * 10 + z));
}


BOOST_AUTO_TEST_CASE(test_spatial_evaluate_relations)
{
    ShapeList objects;

    const float lowMin = -2;
    const float lowMax = -1.5;

    const float midMin = -0.5;
    const float midMax =  0.5;

    const float highMin = 2;
    const float highMax = 4;

    std::vector<float> mins = { lowMin, midMin, highMin };
    std::vector<float> maxs = { lowMax, midMax, highMax };

    for (size_t x = 0; x < 3; ++x)
    {
        for (size_t y = 0; y < 3; ++y)
        {
            for (size_t z = 0; z < 3; ++z)
            {
                Eigen::Vector3f min(mins[x], mins[y], mins[z]);
                Eigen::Vector3f max(maxs[x], maxs[y], maxs[z]);
                objects.emplace_back(new Box(AxisAlignedBoundingBox(min, max), makeID(x, y, z)));
            }
        }
    }

    spatial::Parameters params;
    params.distanceEqualityThreshold = 0.01f;

    const SpatialGraph graph = spatial::evaluateRelations(toShapeMap(objects), toShapeMap(objects));

    BOOST_CHECK_EQUAL(graph.numVertices(), objects.size());
    BOOST_CHECK_EQUAL(graph.numEdges(), objects.size() * (objects.size() - 1));
}


BOOST_AUTO_TEST_SUITE_END()
