#include "builtin.h"

#include "ShapeJsonSerializers.h"


void semrel::to_json(nlohmann::json& j, const Box& box)
{
    detail::to_json_Shape(j, box);
    j["extents"] = box.getExtents();
}

void semrel::from_json(const nlohmann::json& j, Box& cyl)
{
    detail::from_json_Shape(j, cyl);
    cyl.setExtents(j.at("extents").get<Eigen::Vector3f>());
}

void semrel::to_json(nlohmann::json& j, const Cylinder& cyl)
{
    detail::to_json_Shape(j, cyl);
    j["radius"] = cyl.getRadius();
    j["height"] = cyl.getHeight();
}

void semrel::from_json(const nlohmann::json& j, Cylinder& cyl)
{
    detail::from_json_Shape(j, cyl);
    cyl.setRadius(j.at("radius").get<float>());
    cyl.setHeight(j.at("height").get<float>());
}

void semrel::to_json(nlohmann::json& j, const Sphere& sph)
{
    detail::to_json_Shape(j, sph);
    j["radius"] = sph.getRadius();
}

void semrel::from_json(const nlohmann::json& j, Sphere& sph)
{
    detail::from_json_Shape(j, sph);
    sph.setRadius(j.at("radius").get<float>());
}

void semrel::detail::to_json_Shape(nlohmann::json& j, const Shape& shape)
{
    j["id"] = static_cast<long>(shape.getID());
    j["position"] = shape.getPosition();
    j["orientation"] = shape.getOrientation();
}

void semrel::detail::from_json_Shape(const nlohmann::json& j, Shape& shape)
{
    shape.setID(ShapeID(j.at("id").get<long>()));
    shape.setPosition(j.at("position").get<Eigen::Vector3f>());
    shape.setOrientation(j.at("orientation").get<Eigen::Quaternionf>());
}

void semrel::to_json(nlohmann::json& j, const Shape& shape)
{
    ShapeJsonSerializers::to_json(j, shape);
}

void semrel::from_json(const nlohmann::json& j, Shape& shape)
{
    ShapeJsonSerializers::from_json(j, shape);
}

void semrel::to_json(nlohmann::json& j, const ShapePtr& shapePtr)
{
    ShapeJsonSerializers::to_json(j, shapePtr);
}

void semrel::from_json(const nlohmann::json& j, ShapePtr& shapePtr)
{
    ShapeJsonSerializers::from_json(j, shapePtr);
}

void semrel::to_json(nlohmann::json& j, const semrel::Shape* shapePtr)
{
    if (!shapePtr)
    {
        throw std::invalid_argument("Passed shapePtr is null.");
    }
    to_json(j, *shapePtr);
}

void semrel::to_json(nlohmann::json& j, const ShapeMap& shapeMap)
{
    // Make it look like a ShapeList.
    j.clear();
    for (const auto& [id, shapePtr] : shapeMap)
    {
        nlohmann::json js = shapePtr;
        j.push_back(js);
    }
}
