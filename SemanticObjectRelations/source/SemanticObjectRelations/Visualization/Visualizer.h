#pragma once

#include <functional>

#include <SemanticObjectRelations/Hooks/VisualizerInterface.h>


namespace semrel {


class Visualizer
{

public:
    
    Visualizer(const std::string& layer);

    
    void shortSleep();
    void longSleep();

    void clearAll();
    void clearLayer();

    
    // BASIC GEOMETRY

    void drawLine(const ParametrizedLine3f& line, const Eigen::Vector3f& at, int i);
    void drawLine(const ParametrizedLine3f& line, float minT, float maxT, int i);

    void drawPlane(const Hyperplane3f& plane, const Eigen::Vector3f& at,
                   int i, float planeSize = 750., float normalLength = 400., DrawColor colorInner = DrawColor(0., 0.8f, 0.8f, 0.3f));
    void drawPlanes(const std::vector<Hyperplane3f>& planes, const Eigen::Vector3f& at);

    
    // SHAPES AND TEXT
    
    void drawTag(const Shape& shape);
    void drawText(const std::string& name, const std::string& text, const Eigen::Vector3f& at, int size = 20);

    void drawBox(const Box& box, DrawColor color = DrawColor(0., 0., 0.8f, 0.5));
    void drawCylinder(const Cylinder& cylinder, DrawColor color = DrawColor(0., 0.8f, 0., 0.5));
    void drawSphere(const Sphere& sphere, DrawColor color = DrawColor(0.8f, 0., 0., 0.5));
    void drawMeshShape(const MeshShape& meshShape, DrawColor color = DrawColor(0.75, 0.75, 0.75, 0.5));

    
    // POINT CLOUD

    void drawPointCloud(const std::string& name, const std::vector<Eigen::Vector3f>& cloud, DrawColor color = DrawColor(0.5, 0.5, 0.5));

    
    const std::string& getLayer() const;
    
    
protected:

    static VisualizerInterface& impl();
    static void draw(VisuLevel level, std::function<void(void)> drawCall);
    
    static DrawColor redGreenBlue(int rgb, float alpha = 1.0);
    
    
    VisuMetaInfo visuID(const std::string& name);
    VisuMetaInfo visuID(int id, const std::string& prefix = "", const std::string& suffix = "");
    VisuMetaInfo visuID(const Shape& shape, const std::string& idPrefix = "", const std::string& idSuffix = "") const;
    
    
    void drawImportantPoint(const std::string& name, const Eigen::Vector3f& pos, float size, DrawColor color);
    
    
    std::string layer;
    
};

}
