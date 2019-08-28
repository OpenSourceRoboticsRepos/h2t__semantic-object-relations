#include "ArmarXVisualizer.h"

#include <RobotAPI/libraries/core/Pose.h>

#include <SemantiX/libraries/SemantiXVariants/ShapeVariants.h>


using namespace armarx;

static Vector3Ptr toArmarx(const Eigen::Vector3f& v)
{
    return Vector3Ptr(new armarx::Vector3(v));
}

static QuaternionPtr toArmarx(const Eigen::Quaternionf& q)
{
    return QuaternionPtr(new armarx::Quaternion(q));
}

static PosePtr toArmarx(const Eigen::Vector3f& pos, const Eigen::Quaternionf& ori)
{
    return PosePtr(new armarx::Pose(toArmarx(pos), toArmarx(ori)));
}

static armarx::DrawColor toArmarx(const semrel::DrawColor& color)
{
    return DrawColor { color.r, color.g, color.b, color.a };
}


void ArmarXVisualizer::setAsImplementation(DebugDrawerInterfacePrx debugDrawer)
{
    semrel::VisualizerInterface::setImplementation(std::make_shared<ArmarXVisualizer>(debugDrawer));
}


ArmarXVisualizer::ArmarXVisualizer(DebugDrawerInterfacePrx debugDrawer) :
    drawer(debugDrawer)
{
}

void ArmarXVisualizer::clearAll()
{
    drawer->clearAll();
}

void ArmarXVisualizer::clearLayer(const std::string& layer)
{
    drawer->clearLayer(layer);
}

void ArmarXVisualizer::drawLine(semrel::VisuMetaInfo id, const Eigen::Vector3f& start, const Eigen::Vector3f& end, float lineWidth, semrel::DrawColor color)
{
    drawer->setLineVisu(id.layer, id.name, toArmarx(start), toArmarx(end), lineWidth, toArmarx(color));
}

void ArmarXVisualizer::drawArrow(semrel::VisuMetaInfo id, const Eigen::Vector3f& origin, const Eigen::Vector3f& direction, float length, float width, semrel::DrawColor color)
{
    drawer->setArrowVisu(id.layer, id.name, toArmarx(origin), toArmarx(direction), toArmarx(color), length, width);
}

void ArmarXVisualizer::drawBox(semrel::VisuMetaInfo id, const semrel::Box& box, semrel::DrawColor color)
{
    drawer->setBoxVisu(id.layer, id.name, toArmarx(box.getPosition(), box.getOrientation()), 
                       toArmarx(box.getExtents()), toArmarx(color));
}

void ArmarXVisualizer::drawCylinder(semrel::VisuMetaInfo id, const semrel::Cylinder& cylinder, semrel::DrawColor color)
{
    drawer->setCylinderVisu(id.layer, id.name, toArmarx(cylinder.getPosition()), toArmarx(cylinder.getAxisDirection()), 
                            cylinder.getHeight(), cylinder.getRadius(), toArmarx(color));
}

void ArmarXVisualizer::drawSphere(semrel::VisuMetaInfo id, const semrel::Sphere& sphere, semrel::DrawColor color)
{
    drawer->setSphereVisu(id.layer, id.name, toArmarx(sphere.getPosition()), toArmarx(color), sphere.getRadius());
}

void ArmarXVisualizer::drawPolygon(semrel::VisuMetaInfo id, const std::vector<Eigen::Vector3f>& polygonPoints, float lineWidth, semrel::DrawColor colorInner, semrel::DrawColor colorBorder)
{
    PolygonPointList armarxPoints;
    for (const Eigen::Vector3f& v : polygonPoints)
    {
        armarxPoints.push_back(toArmarx(v));
    }
    
    drawer->setPolygonVisu(id.layer, id.name, armarxPoints, toArmarx(colorInner), toArmarx(colorBorder), lineWidth);
}

void ArmarXVisualizer::drawTriMesh(semrel::VisuMetaInfo id, const semrel::TriMesh& mesh, semrel::DrawColor color)
{
    /*
    // use variant to create armarx tri mesh (DebugDrawerTriMesh)
    MeshShapeVariant variant(semrel::MeshShape(Eigen::Vector3f::Zero(), Eigen::Quaternionf::Identity(), mesh));
    DebugDrawerTriMesh ddMesh = variant.getMesh();
    
    // replace default color
    ddMesh.colors.front() = toArmarx(color);
    
    drawer->setTriMeshVisu(id.layer, id.name, ddMesh);
    */
    
    int i = 0;
    for (semrel::TriMesh::Triangle triangle : mesh.getTriangles())
    {
        semrel::VisuMetaInfo triID = id;
        std::stringstream ss;
        ss << triID.name << "_" << i;
        triID.name = ss.str();
        
        std::vector<Eigen::Vector3f> points =
        {
            mesh.getVertex(triangle.v0),
            mesh.getVertex(triangle.v1),
            mesh.getVertex(triangle.v2),
        };
        
        semrel::DrawColor inner = color;
        color.a = 0.1f;
        
        drawPolygon(triID, points, 1, inner, color);
        i++;
    }
}

void ArmarXVisualizer::drawText(semrel::VisuMetaInfo id, const std::string& text, const Eigen::Vector3f& position, float size, semrel::DrawColor color)
{
    drawer->setTextVisu(id.layer, id.name, text, toArmarx(position), toArmarx(color), int(roundf(size)));
}

void ArmarXVisualizer::drawPointCloud(semrel::VisuMetaInfo id, const std::vector<Eigen::Vector3f>& cloud, float pointSize, semrel::DrawColor color)
{
    DrawColor armarxColor = toArmarx(color);
    
    DebugDrawerColoredPointCloud ddPointcloud;
    ddPointcloud.pointSize = pointSize;
    
    for (const Eigen::Vector3f& v : cloud)
    {
        DebugDrawerColoredPointCloudElement el { v(0), v(1), v(2), armarxColor };
        ddPointcloud.points.push_back(el);
    }
    
    drawer->setColoredPointCloudVisu(id.layer, id.name, ddPointcloud);
}

