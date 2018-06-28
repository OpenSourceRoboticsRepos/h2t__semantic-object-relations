#pragma once

#include <SemanticObjectRelations/Shapes/Shapes.h>

namespace semrel {

    class DrawColor
    {
    public:
        DrawColor();
        DrawColor(float r, float g, float b, float a = 1) : r(r), g(g), b(b), a(a) {}
        
        float r = 0;
        float g = 0;
        float b = 0;
        float a = 1;
    };

    class VisualizerInterface
    {
    public:
        VisualizerInterface() {}
        virtual ~VisualizerInterface() {}

        virtual void shortSleep() {}
        virtual void longSleep() {}
        
        virtual void clearAll() {}
        virtual void clearLayer() {}

        
        // SHAPES AND TEXT
        
        virtual void drawBox(const BoxPtr& box, DrawColor color = DrawColor(0., 0., 0.8, 0.5)) {}
        virtual void drawCylinder(const CylinderPtr& cylinder, DrawColor color = DrawColor(0., 0.8, 0., 0.5)) {}
        virtual void drawSphere(const SpherePtr& sphere, DrawColor color = DrawColor(0.8, 0., 0., 0.5)) {}
        virtual void drawMesh(const MeshShapePtr& meshShape, DrawColor color = DrawColor(0.8, 0., 0., 0.5)) {}
        virtual void drawID(const ShapePtr& shape) {}
        virtual void drawText(const std::string& visuName, const std::string& text, const Eigen::Vector3f& at, int size = 20) {}

        
        // POINT CLOUD
        
        virtual void drawPointCloud(const std::vector<Eigen::Vector3f>& cloud) {}
        
        
        // GEOMETRY
        
        virtual void drawLine(const Eigen::ParametrizedLine3f& line, const Eigen::Vector3f& at, std::size_t i) {}
        virtual void drawLine(const Eigen::ParametrizedLine3f& line, float minT, float maxT, std::size_t i) {}
        
        virtual void drawPlane(const Eigen::Hyperplane3f& plane, const Eigen::Vector3f& at, 
                               std::size_t i, float planeSize = 750., float normalLength = 400.) {}
        virtual void drawPlanes(const std::vector<Eigen::Hyperplane3f>& planes, const Eigen::Vector3f& at) {}
        
    };


    using VisualizerInterfacePtr = std::unique_ptr<VisualizerInterface>;
    
}
