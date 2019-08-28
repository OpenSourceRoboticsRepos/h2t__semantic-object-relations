#include "ShapeListFactory.h"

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
                ShapeID id;
                do
                {
                    id = ShapeID(distID(eng));
                }
                while (objects.containsShapeID(id));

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

            return objects;
        }

    }
}
