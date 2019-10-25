#pragma once

#include <SemanticObjectRelations/Shapes/shape_containers.h>


namespace semrel::test
{

    ShapeList makeShapeList(std::size_t num, long maxID = 100);


    struct ShapeListFixture
    {
        ShapeList shapeList;

        ShapeListFixture(std::size_t numShapes = 5) : shapeList(test::makeShapeList(numShapes))
        {}


        ShapeID getID(const std::size_t i)
        {
            return shapeList.at(i)->getID();
        }

        std::vector<ShapeID> getIdList() const
        {
            std::vector<ShapeID> ids;
            for (const auto& shape : shapeList)
            {
                ids.push_back(shape->getID());
            }
            return ids;
        }
    };


}
