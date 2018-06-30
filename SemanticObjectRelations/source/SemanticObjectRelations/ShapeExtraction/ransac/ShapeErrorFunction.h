#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>

#include <Eigen/Core>

namespace semrel
{

/// Returns the squared distance of the given point to the shape.
typedef float ShapeErrorFunction(const Eigen::Vector3f& point, const Shape& model);

float BoxErrorFunction(const Eigen::Vector3f& point, const Shape& model);

float SphereErrorFunction(const Eigen::Vector3f& point, const Shape& model);

float CylinderErrorFunction(const Eigen::Vector3f& point, const Shape& model);

}
