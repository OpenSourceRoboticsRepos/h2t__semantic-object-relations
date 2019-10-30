#pragma once



#include <VirtualRobot/Util/json.h>

#include <SemanticObjectRelations/Shapes.h>


namespace semrel
{

    void to_json(nlohmann::json& j, const Box& box);
    void from_json(const nlohmann::json& j, Box& box);

    void to_json(nlohmann::json& j, const Cylinder& cyl);
    void from_json(const nlohmann::json& j, Cylinder& cyl);

    void to_json(nlohmann::json& j, const Sphere& sph);
    void from_json(const nlohmann::json& j, Sphere& sph);

    /*
     * Not supported.
    void to_json(nlohmann::json& j, const MeshShape& mesh);
    void from_json(const nlohmann::json& j, MeshShape& mesh);
    */


    namespace detail
    {
        void to_json_Shape(nlohmann::json& j, const Shape& shape);
        void from_json_Shape(const nlohmann::json& j, Shape& shape);
    }


    void to_json(nlohmann::json& j, const Shape& shape);
    void from_json(const nlohmann::json& j, Shape& shape);

    void to_json(nlohmann::json& j, const ShapePtr& shapePtr);
    void from_json(const nlohmann::json& j, ShapePtr& shapePtr);

    void to_json(nlohmann::json& j, const Shape* shapePtr);

    void to_json(nlohmann::json& j, const ShapeMap& shapeMap);


    /*
    static int dummy = []()
    {
        ShapeSerializer::registerShapeType<Box>();
        return 0;
    }();
    */
}
