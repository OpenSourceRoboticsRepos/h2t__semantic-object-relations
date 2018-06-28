#include "ShapeSetFactory.h"

using namespace semrel;

ShapeSetFactory::ShapeSetFactory()
{
}

ShapeSet ShapeSetFactory::makeShapeSet(std::size_t num, long maxID)
{
    ShapeSet shapeSet;
    
    std::random_device r;
    
    // Choose a random mean between 1 and 6
    std::default_random_engine eng(r());
    std::uniform_int_distribution<long> distID(0, maxID);
    std::uniform_int_distribution<int> distType(0, 3);
    
    while (shapeSet.size() < num)
    {
        ShapePtr shape = nullptr;

        ShapeID id = ShapeID(distID(eng));
        int type = distType(eng);
        
        switch(type)
        {
            case 0:
                shape = std::make_shared<Box>(id);
                break;
            case 1:
                shape = std::make_shared<Cylinder>(id);
                break;
            case 2:
                shape = std::make_shared<Sphere>(id);
                break;
            case 3:
                shape = std::make_shared<MeshShape>(id);
                break;
        }
        shapeSet.insert(shape);
    }
    
    return shapeSet;
}
