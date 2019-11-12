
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


BOOST_AUTO_TEST_CASE(test_static_spatial_evaluate_relations)
{
    /* Construct the following scene (viewed from any side):
     *
     * +-+  +--+   +----+   - low min
     * +-+  +--+   +----+   - low max
     *
     * +-+  +--+   +----+   - mid min
     * | |  |  |   |    |   - origin
     * +-+  +--+   +----+   - mid max
     *
     * +-+  +--+   +----+   - high min
     * | |  |  |   |    |
     * | |  |  |   |    |
     * +-+  +--+   +----+   - high max
     *
     * In addition, all of these 27 objects are contained in a large sphere.
     */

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
    // Add an object containing all.
    ShapeID surroundID(999);
    objects.emplace_back(new Sphere({0, 0, 0}, 2 * (std::max(std::abs(lowMin), highMax) + 1), surroundID));


    spatial::Parameters params;
    params.distanceEqualityThreshold = 0.01f;

    const SpatialGraph graph = spatial::evaluateStaticRelations(toShapeMap(objects));

    BOOST_CHECK_EQUAL(graph.numVertices(), objects.size());
    BOOST_CHECK_EQUAL(graph.numEdges(), objects.size() * (objects.size() - 1));

    using Type = SpatialRelations::Type;


    auto getRelation = [&graph](Type type, size_t ux, size_t uy, size_t uz, size_t vx, size_t vy, size_t vz)
    {
        return graph.edge(graph.vertex(makeID(ux, uy, uz)), graph.vertex(makeID(vx, vy, vz))).attrib().relations.get(type);
    };

    // Check Left/Right, Below/Above, Behind/Front
    for (size_t x = 0; x < 2; ++x)
    {
        for (size_t y = 0; y < 2; ++y)
        {
            for (size_t z = 0; z < 2; ++z)
            {
                BOOST_CHECK(getRelation(Type::static_left_of, x, y, z, x+1, y, z));
                BOOST_CHECK(getRelation(Type::static_right_of, x+1, y, z, x, y, z));

                BOOST_CHECK(getRelation(Type::static_below, x, y, z, x, y+1, z));
                BOOST_CHECK(getRelation(Type::static_above, x, y+1, z, x, y, z));

                BOOST_CHECK(getRelation(Type::static_behind, x, y, z, x, y, z+1));
                BOOST_CHECK(getRelation(Type::static_in_front_of, x, y, z+1, x, y, z));
            }
        }
    }

    // Check Inside/Surround.
    for (size_t x = 0; x < 3; ++x)
    {
        for (size_t y = 0; y < 3; ++y)
        {
            for (size_t z = 0; z < 3; ++z)
            {

                auto obj = graph.vertex(makeID(x, y, z));
                auto sur = graph.vertex(surroundID);
                auto obj2sur = graph.edge(obj, sur);
                auto sur2obj = graph.edge(sur, obj);
                (void) obj2sur;
                (void) sur2obj;
                BOOST_TEST_CONTEXT("Comparing object " << x << y << z << " to surrounding."
                                   << "\n- object AABB:   " << obj.attrib().currentAABB
                                   << "\n- surround AABB: " << sur.attrib().currentAABB
                                   << "\n- object -> surrounding: " << obj2sur.attrib().relations
                                   << "\n- surrounding -> object: " << sur2obj.attrib().relations)
                {
                    BOOST_CHECK(obj2sur.attrib().relations.get(Type::static_inside));
                    BOOST_CHECK(sur2obj.attrib().relations.get(Type::static_surrounding));
                }
            }
        }
    }
}


BOOST_AUTO_TEST_SUITE_END()
