#include "VisualizerInterface.h"


using namespace semrel;


DrawColor::DrawColor() : DrawColor(0, 0, 0, 1)
{
}

DrawColor::DrawColor(float r, float g, float b, float a) : r(r), g(g), b(b), a(a)
{
}

VisuID::VisuID() : VisuID("", "")
{
}

VisuID::VisuID(const std::string layer, const std::string& id) : 
    layer(layer), id(id)
{
}


std::shared_ptr<VisualizerInterface> VisualizerInterface::implementation = 
        std::make_shared<VisualizerInterface>();


VisualizerInterface& VisualizerInterface::get()
{
    return *implementation;
}

void VisualizerInterface::setImplementation(std::shared_ptr<VisualizerInterface> implementation)
{
    VisualizerInterface::implementation = implementation;
}

VisualizerInterface::VisualizerInterface() {}
VisualizerInterface::~VisualizerInterface() {}

void VisualizerInterface::shortSleep() {}
void VisualizerInterface::longSleep() {}

void VisualizerInterface::clearAll() {}
void VisualizerInterface::clearLayer(const std::string& layer)
{ 
    (void) layer; 
}

void VisualizerInterface::drawLine(VisuID id, const Eigen::Vector3f& start, const Eigen::Vector3f& end, float lineWidth, DrawColor color)
{
    (void) id, (void) start, (void) end, (void) lineWidth, (void) color; // unused
}

void VisualizerInterface::drawArrow(VisuID id, const Eigen::Vector3f& origin, const Eigen::Vector3f& direction, float length, float width, DrawColor color)
{
    (void) id, (void) origin, (void) direction, (void) length, (void) width, (void) color; // unused
}

void VisualizerInterface::drawBox(VisuID id, const Box& box, DrawColor color)
{
    (void) id, (void) box, (void) color; // unused
}

void VisualizerInterface::drawCylinder(VisuID id, const Cylinder& cylinder, DrawColor color)
{
    (void) id, (void) cylinder, (void) color;
}

void VisualizerInterface::drawSphere(VisuID id, const Sphere& sphere, DrawColor color)
{
    (void) id, (void) sphere, (void) color;
}

void VisualizerInterface::drawTriMesh(VisuID id, const TriMesh& mesh, DrawColor color)
{
    (void) id, (void) mesh, (void) color;
}

void VisualizerInterface::drawPolygon(VisuID id, const std::vector<Eigen::Vector3f>& polygonPoints, float lineWidth, DrawColor colorInner, DrawColor colorBorder)
{
    (void) id, (void) polygonPoints, (void) lineWidth, (void) colorInner, (void) colorBorder;
}

void VisualizerInterface::drawText(VisuID id, const std::string& text, const Eigen::Vector3f& position, float size, DrawColor color)
{
    (void) id, (void) text, (void) position, (void) color;
}

void VisualizerInterface::drawPointCloud(VisuID id, const std::vector<Eigen::Vector3f>& cloud, DrawColor color)
{
    (void) id, (void) cloud, (void) color;
}


