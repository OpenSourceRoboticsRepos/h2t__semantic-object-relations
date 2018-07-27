#include "Visualizer.h"

using namespace semrel;

Visualizer::Visualizer(const std::string& layer) : layer(layer)
{
}

void Visualizer::shortSleep()
{
    impl().shortSleep();
}

void Visualizer::longSleep()
{
    impl().longSleep();
}

void Visualizer::clearAll()
{
    impl().clearAll();
}

void Visualizer::clearLayer()
{
    impl().clearLayer(layer);
}

void Visualizer::drawLine(const ParametrizedLine3f& line, const Eigen::Vector3f& at, int i)
{
    DrawColor color = redGreenBlue(i);
    float length = 1000.;
    float width = 0.5;
    
    Eigen::Vector3f atLine = line.projection(at);
    
    // LineDrawing ld;    
    draw(level, 
         [&]{
    impl().drawLine(visuID(i, "line_"), 
                    atLine - length/2 * line.direction(),
                    atLine + length/2 * line.direction(),
                    width, color);});
}

void Visualizer::drawLine(const ParametrizedLine3f& line, float minT, float maxT, int i)
{
    DrawColor color = redGreenBlue(i);
    float width = 10.;
    
    impl().drawLine(visuID(i, "line_"), line.pointAt(minT), line.pointAt(maxT), width, color);
}

void Visualizer::drawPlane(const Hyperplane3f& plane, const Eigen::Vector3f& at, int i, float planeSize, float normalLength, DrawColor colorInner)
{
    float lineWidth = 1;
    float normalWidth = 2.f;

    Eigen::Vector3f atPlane = plane.projection(at);
    Eigen::Vector3f otherAtPlane = plane.projection(at + Eigen::Vector3f(1., 1., 1.));

    Eigen::Vector3f dir1 = (otherAtPlane - atPlane).normalized() * planeSize;
    Eigen::Vector3f dir2 = plane.normal().cross(dir1).normalized() * planeSize;

    std::vector<Eigen::Vector3f> points = 
    {
        atPlane + dir1,
        atPlane + dir2,
        atPlane - dir1,
        atPlane - dir2
    };

    DrawColor colorBorder = redGreenBlue(i);

    // plane
    if (planeSize > 0)
    {
        impl().drawPolygon(visuID(i, "plane_"), points, lineWidth, colorInner, colorBorder);
    }

    // normal
    if (normalLength > 0)
    {
        impl().drawArrow(visuID(i, "normal"), atPlane, plane.normal(), normalLength, normalWidth, colorBorder);
    }
}

void Visualizer::drawPlanes(const std::vector<Hyperplane3f>& planes, const Eigen::Vector3f& at)
{
    for (std::size_t i = 0; i < planes.size(); ++i)
    {
        drawPlane(planes[i], at, int(i));
    }
}

void Visualizer::drawTag(const Shape& shape) 
{
    impl().drawText(visuID(shape, "", "_ID"), shape.tag(), shape.getPosition(), 20, DrawColor());
}

void Visualizer::drawText(const std::string& name, const std::string& text, const Eigen::Vector3f& at, int size)
{
    impl().drawText(visuID( name), text, at, size, DrawColor());
}

void Visualizer::drawBox(const Box& box, DrawColor color) 
{
    impl().drawBox(visuID(box), box, color);
}

void Visualizer::drawCylinder(const Cylinder& cylinder, DrawColor color) 
{
    impl().drawCylinder(visuID(cylinder), cylinder, color);
}

void Visualizer::drawSphere(const Sphere& sphere, DrawColor color)
{
    impl().drawSphere(visuID(sphere), sphere, color);
}

void Visualizer::drawMeshShape(const MeshShape& meshShape, DrawColor color)
{
    impl().drawTriMesh(visuID(meshShape), meshShape.getTriMesh(), color);
}

void Visualizer::drawPointCloud(const std::string& name, const std::vector<Eigen::Vector3f>& cloud, DrawColor color)
{
    impl().drawPointCloud(visuID(name), cloud, color);
}

const std::string&Visualizer::getLayer() const
{
    return layer;
}

VisualizerInterface& Visualizer::impl()
{
    return VisualizerInterface::get();
}

void Visualizer::draw(VisuLevel level, std::function<void ()> drawCall)
{
    if (level >= VisualizerInterface::getMinimumVisuLevel())
    {
        drawCall();
    }
}

DrawColor Visualizer::redGreenBlue(int rgb, float alpha)
{
    DrawColor color(0, 0, 0, alpha);
    switch (rgb % 3)
    {
        case 0:
            color.r = 1.;
            break;
        case 1:
            color.g = 1.;
            break;
        case 2:
            color.b = 1.;
            break;
        default: // i < 0
            color.r = color.g = color.b = 0.5; // grey
            break;
    }
    return color;
}

VisuMetaInfo Visualizer::visuID(const std::string& name)
{
    return VisuMetaInfo(layer, name);
}

VisuMetaInfo Visualizer::visuID(int id, const std::string& prefix, const std::string& suffix)
{
    std::stringstream ss;
    ss << prefix << id << suffix;
    return VisuMetaInfo(layer, ss.str());
}

VisuMetaInfo Visualizer::visuID(const Shape& shape, const std::string& idPrefix, const std::string& idSuffix) const
{
    std::stringstream id;
    id << idPrefix << shape.tag() << idSuffix;
    return VisuMetaInfo(layer, id.str());
}

void Visualizer::drawImportantPoint(const std::string& name, const Eigen::Vector3f& pos, float size, DrawColor color)
{
    impl().drawSphere(visuID(name), Sphere(pos, size), color);
}
