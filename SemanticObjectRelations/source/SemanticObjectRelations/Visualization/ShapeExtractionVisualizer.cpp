#include "ShapeExtractionVisualizer.h"

using namespace semrel;

ShapeExtractionVisualizer& ShapeExtractionVisualizer::get()
{
    static ShapeExtractionVisualizer instance;
    return instance;
}

void ShapeExtractionVisualizer::drawMSS(const std::vector<Eigen::Vector3f>& mss)
{
    DrawColor color123 = {1., 0., 0., 1.};
    DrawColor color45 = {0., 0., 1., 1.};

    for (std::size_t i = 0; i < mss.size(); ++i)
    {
        DrawColor color = color123;
        if (i >= 3)
        {
            color = color45;
        }

        std::stringstream ss;
        ss << "MSS_" << i;
        drawImportantPoint(ss.str(), mss[i], 15.f, color);
    }
    
}

void ShapeExtractionVisualizer::drawAxes(const Eigen::Matrix3f& axes, const Eigen::Vector3f& at)
{
    float length = 500.f;
    float width = 2.5f;

    impl().drawArrow(visuID("normal1"), at, axes.col(0), length, width, redGreenBlue(0));
    impl().drawArrow(visuID("normal2"), at, axes.col(1), length, width, redGreenBlue(1));
    impl().drawArrow(visuID("normal3"), at, axes.col(2), length, width, redGreenBlue(2));
}

void ShapeExtractionVisualizer::drawInliers(const std::vector<Eigen::Vector3f>& inliers, int i)
{
    std::stringstream ss;
    ss << "inliers_" << i;
    drawPointCloud(ss.str(), inliers, redGreenBlue(i));
}

void ShapeExtractionVisualizer::drawPlaneInliers(const std::vector<std::vector<Eigen::Vector3f> >& planeInliers)
{
    for (std::size_t i = 0; i < planeInliers.size(); ++i)
    {
        drawInliers(planeInliers[i], int(i));
    }
}
