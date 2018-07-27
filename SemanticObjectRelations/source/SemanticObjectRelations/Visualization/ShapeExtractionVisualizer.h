#pragma once

#include "Visualizer.h"

namespace semrel
{

class ShapeExtractionVisualizer : public Visualizer
{
    
public:
    
    static ShapeExtractionVisualizer& get();
    
    
    ShapeExtractionVisualizer() : Visualizer("ShapeExtraction") {}

    void drawMSS(const std::vector<Eigen::Vector3f>& mss);

    void drawAxes(const Eigen::Matrix3f& axes, const Eigen::Vector3f& at);

    void drawInliers(const std::vector<Eigen::Vector3f>& inliers, int i = 0);
    void drawPlaneInliers(const std::vector<std::vector<Eigen::Vector3f>>& planeInliers);

};

}
