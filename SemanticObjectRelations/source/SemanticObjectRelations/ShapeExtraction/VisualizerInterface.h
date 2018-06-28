#pragma once

#include <SemanticObjectRelations/Hooks/VisualizerInterface.h>

namespace semrel {

    class ShapeExtractionVisualizerInterface : public VisualizerInterface
    {
    public:
        ShapeExtractionVisualizerInterface() {}
        
        virtual void drawMSS(const std::vector<Eigen::Vector3f>& mss) {}

        virtual void drawAxes(const Eigen::Matrix3f& axes, const Eigen::Vector3f& at) {}

        virtual void drawInliers(const std::vector<Eigen::Vector3f>& inliers, std::size_t i = 0) {}
        virtual void drawPlaneInliers(const std::vector<std::vector<Eigen::Vector3f>>& planeInliers) {}

    };
    
    using ShapeExtractionVisualizerInterfacePtr = std::unique_ptr<ShapeExtractionVisualizerInterface>;

}
