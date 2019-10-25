#include "ShapeListFixture.h"

#include <random>
#include <set>

#include <boost/test/test_tools.hpp>

#include <SemanticObjectRelations/Shapes.h>


semrel::ShapeList semrel::test::makeShapeList(std::size_t num, long maxID)
{
    std::default_random_engine eng(std::random_device{}());
    std::uniform_int_distribution<long> distID(0, maxID);
    std::uniform_int_distribution<int> distType(0, 3);

    std::set<ShapeID> ids;
    while (ids.size() < num)
    {
        ids.emplace(distID(eng));
    }

    ShapeList objects;
    for (auto id : ids)
    {
        int type = distType(eng);
        switch (type)
        {
        case 0:
            objects.emplace_back(new Box(id));
            break;
        case 1:
            objects.emplace_back(new Cylinder(id));
            break;
        case 2:
            objects.emplace_back(new Sphere(id));
            break;
        case 3:
            objects.emplace_back(new MeshShape(id));
            break;
        }
    }

    BOOST_REQUIRE_EQUAL(objects.size(), num);

    return objects;
}
