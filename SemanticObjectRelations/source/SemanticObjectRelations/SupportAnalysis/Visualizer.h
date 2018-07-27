#pragma once

#include <boost/geometry.hpp>
#include <boost/geometry/multi/geometries/multi_polygon.hpp>

#include <SemanticObjectRelations/ContactDetection/ContactPoint.h>
#include <SemanticObjectRelations/Visualization/Visualizer.h>

#include "SupportGraph.h"

namespace semrel
{

class SupportAnalysisVisualizerInterface : public Visualizer
{
public:
    
    SupportAnalysisVisualizerInterface() : Visualizer("SupportAnalysis") {}
    virtual ~SupportAnalysisVisualizerInterface() {}

    // Contact detection
    virtual void drawShapeMargin(const Shape& shape, float margin) {}
    virtual void drawContactPoints(const ContactPointList& contactPointList) {}

    // Geometric Reasoning
    virtual void drawGravity(const Eigen::Vector3f& gravity, const Eigen::Vector3f& at) {}
    // @Cleanup: These draw methods do not need to know the ShapeList since the graph references the objects directly
    virtual void drawActGraph(const SupportGraph& graph, const ShapeList& objects) {}
    virtual void drawSupportGraph(const SupportGraph& graph, const ShapeList& objects) {}

    // Uncertainty Detection
    using Point2D = boost::geometry::model::point<float, 2, boost::geometry::cs::cartesian>;
    using Polygon2D = boost::geometry::model::polygon<Point2D>;
    using MultiPolygon2D = boost::geometry::model::multi_polygon<Polygon2D>;

    virtual void drawProjectionPolygons(
            const Polygon2D& object, const MultiPolygon2D& others, const Polygon2D& supportPolygon,
            const Eigen::Vector3f& basisA, const Eigen::Vector3f& basisB) {}

};

using SupportAnalysisVisualizerInterfacePtr = std::unique_ptr<SupportAnalysisVisualizerInterface>;

}
