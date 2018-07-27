#pragma once

#include <SemanticObjectRelations/Visualization/Visualizer.h>

namespace semrel
{

class ShapeExtractionVisualizer : public Visualizer
{
public:
    ShapeExtractionVisualizer() : Visualizer("ShapeExtraction") {}

    virtual void drawMSS(const std::vector<Eigen::Vector3f>& mss) {}

    virtual void drawAxes(const Eigen::Matrix3f& axes, const Eigen::Vector3f& at) {}

    virtual void drawInliers(const std::vector<Eigen::Vector3f>& inliers, std::size_t i = 0) {}
    virtual void drawPlaneInliers(const std::vector<std::vector<Eigen::Vector3f>>& planeInliers) {}

};

using ShapeExtractionVisualizerPtr = std::unique_ptr<ShapeExtractionVisualizer>;

}
