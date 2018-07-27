#pragma once

#include <boost/geometry.hpp>
#include <boost/geometry/multi/geometries/multi_polygon.hpp>

#include <SemanticObjectRelations/ContactDetection/ContactPoint.h>
#include <SemanticObjectRelations/Visualization/Visualizer.h>

#include "SupportGraph.h"

namespace semrel
{

class SupportAnalysisVisualizer : public Visualizer
{
public:
    
    SupportAnalysisVisualizer() : Visualizer("SupportAnalysis") {}


    // Geometric Reasoning
    void drawGravity(const Eigen::Vector3f& gravity, const Eigen::Vector3f& at);
    void drawActGraph(const SupportGraph& act);
    void drawSupportGraph(const SupportGraph& graph);

    // Uncertainty Detection
    using Point2D = boost::geometry::model::point<float, 2, boost::geometry::cs::cartesian>;
    using Polygon2D = boost::geometry::model::polygon<Point2D>;
    using MultiPolygon2D = boost::geometry::model::multi_polygon<Polygon2D>;

    void drawProjectionPolygons(
            const Polygon2D& object, const MultiPolygon2D& others, const Polygon2D& supportPolygon,
            const Eigen::Vector3f& basisA, const Eigen::Vector3f& basisB, ShapeID objectID);

    
private:
    
    void drawProjectionPolygon(VisuID id, const Polygon2D& polygon,
                               const Eigen::Vector3f& basisA, const Eigen::Vector3f& basisB,
                               const DrawColor& color, float lineWidth);
    
};

using SupportAnalysisVisualizerPtr = std::unique_ptr<SupportAnalysisVisualizer>;

}
