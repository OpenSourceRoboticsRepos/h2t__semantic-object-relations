#include "ShapeSetFactory.h"

#include <random>

namespace semrel
{
namespace test
{

ShapeList makeShapeList(std::size_t num, long maxID)
{
    ShapeList objects;
    
    std::random_device r;
    
    // Choose a random mean between 1 and 6
    std::default_random_engine eng(r());
    std::uniform_int_distribution<long> distID(0, maxID);
    std::uniform_int_distribution<int> distType(0, 3);
    
    for (std::size_t i = 0; i < num; ++i)
    {
        std::unique_ptr<Shape> shape = nullptr;

        ShapeID id;
        do
        {
            id = ShapeID(distID(eng));
        } while (containsShapeID(objects, id));

        int type = distType(eng);
        switch(type)
        {
            case 0:
                shape.reset(new Box(id));
                break;
            case 1:
                shape.reset(new Cylinder(id));
                break;
            case 2:
                shape.reset(new Sphere(id));
                break;
            case 3:
                shape.reset(new MeshShape(id));
                break;
        }

        objects.push_back(std::move(shape));
    }
    
    return objects;
}

}
}
