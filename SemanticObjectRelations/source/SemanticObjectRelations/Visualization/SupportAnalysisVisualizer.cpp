#include "SupportAnalysisVisualizer.h"

using namespace semrel;

SupportAnalysisVisualizer& SupportAnalysisVisualizer::get()
{
    static SupportAnalysisVisualizer visu;
    return visu;
}


void SupportAnalysisVisualizer::drawGravity(const Eigen::Vector3f& gravity, const Eigen::Vector3f& at)
{
    DrawColor color(1.0, 0.25, 0., 0.375);
    float length = 300;
    float width = 30;

    impl().drawArrow(visuID("gravity"), at, gravity, length, width, color);
}

void SupportAnalysisVisualizer::drawActGraph(const SupportGraph& act)
{
    for (SupportGraph::ConstEdge edge : act.edges())
    {
        SupportGraph::ConstVertex a = edge.source();
        SupportGraph::ConstVertex b = edge.target();

        DrawColor color;
        if (edge.attrib().verticalSeparatingPlane)
        {
            color = redGreenBlue(2);
        }
        else
        {
            color = redGreenBlue(1);
        }

        ShapeID idA = a.object().getID();
        ShapeID idB = b.object().getID();

        Eigen::Vector3f posA = a.object().getPosition();
        Eigen::Vector3f posB = b.object().getPosition();

        float dist = (posA - posB).norm();
        float length = dist - 5;

        std::stringstream ss;
        ss << "actArrow_" << idA << "_" << idB;
        impl().drawArrow(visuID(ss.str()), posA, (posB - posA) / dist,
                         length, 2.0, color);
    }
}

void SupportAnalysisVisualizer::drawSupportGraph(const SupportGraph& graph)
{
    for (SupportGraph::ConstEdge edge : graph.edges())
    {
        SupportGraph::ConstVertex a = edge.source();
        SupportGraph::ConstVertex b = edge.target();

        DrawColor color;
        if (edge.attrib().fromUncertaintyDetection)
        {
            color.r = 1.0;
        }
        else if (edge.attrib().verticalSeparatingPlane)
        {
            color.b = 1.0;
        }

        ShapeID idA = a.object().getID();
        ShapeID idB = b.object().getID();

        Eigen::Vector3f posA = a.object().getPosition();
        Eigen::Vector3f posB = b.object().getPosition();

        float dist = (posA - posB).norm();
        float length = dist - 5;

        std::stringstream ss;
        ss << "actArrow_" << idA << "_" << idB;
        impl().drawArrow(visuID(ss.str()), posA, (posB - posA) / dist,
                         length, 2.0, color);
    }
}

void SupportAnalysisVisualizer::drawProjectionPolygons(
    const SupportAnalysisVisualizer::Polygon2D& object,
    const SupportAnalysisVisualizer::MultiPolygon2D& others,
    const SupportAnalysisVisualizer::Polygon2D& supportPolygon,
    const Eigen::Vector3f& basisA,
    const Eigen::Vector3f& basisB,
    ShapeID objectID)
{
    drawProjectionPolygon(visuID(int(objectID), "objectProjection_"),
                          object, basisA, basisB, redGreenBlue(0), 1.);

    DrawColor polyColor = { 0., 1., 1., 1. }; // turquoise
    std::size_t polyCounter = 0;
    for (const Polygon2D& poly : others)
    {
        std::stringstream ss;
        ss << "otherProjection_" << objectID << polyCounter++;

        drawProjectionPolygon(visuID(ss.str()), poly, basisA, basisB, polyColor, 1.);
    }

    drawProjectionPolygon(visuID(int(objectID), "supportPolygon_"),
                          supportPolygon, basisA, basisB, redGreenBlue(1), 2.);
}

namespace bg = boost::geometry;

void SupportAnalysisVisualizer::drawProjectionPolygon(
    VisuMetaInfo id,
    const SupportAnalysisVisualizer::Polygon2D& polygon,
    const Eigen::Vector3f& basisA,
    const Eigen::Vector3f& basisB,
    const DrawColor& color,
    float lineWidth)
{
    DrawColor inner = {color.r, color.g, color.b, 0.3f };
    DrawColor border = {color.r, color.g, color.b, 1.0 };

    std::vector<Eigen::Vector3f> points;
    for (Point2D p : polygon.outer())
    {
        Eigen::Vector3f point3D = basisA * bg::get<0>(p) + basisB * bg::get<1>(p);
        points.push_back(point3D);
    }

    impl().drawPolygon(id, points, lineWidth, inner, border);
}
