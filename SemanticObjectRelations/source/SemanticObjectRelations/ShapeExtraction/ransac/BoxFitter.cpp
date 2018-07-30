#include "BoxFitter.h"

#include <algorithm>
#include <iostream>
#include <fstream>
#include <chrono>


#include <SemanticObjectRelations/Hooks/Log.h>
#include <SemanticObjectRelations/Visualization/BoxRansacVisualizer.h>

#include <SemanticObjectRelations/ShapeExtraction/ShapeExtraction.h>
#include <SemanticObjectRelations/ShapeExtraction/util/Histogram.h>
#include <SemanticObjectRelations/ShapeExtraction/util/SoftMinMax.h>


namespace semrel
{

static BoxRansacVisualizer lifeVisu = BoxRansacVisualizer::get();


static void dumpHistogram(const Histogram& histo, const std::string& name)
{
    std::chrono::microseconds ms = std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::system_clock::now().time_since_epoch());

    char* homePath = std::getenv("HOME");
    if (homePath == nullptr)
    {
        return;
    }

    std::stringstream ss;
    ss << homePath << "/Documents/Histograms/" << name << "_" << ms.count() << ".csv";

    std::string filePath = ss.str();

    std::ofstream file;
    file.open(filePath);
    if (file.is_open())
    {
        file << histo;
        file.close();

        SR_LOG_INFO << "Histogram dumped to " << filePath;
    }
    else
    {
        SR_LOG_INFO << "Failed to open " << filePath;
    }
}

BoxFitter::BoxFitter(float outlierRate) : outlierRate(outlierRate)
{
}

Eigen::Matrix3f BoxFitter::fitBoxAxesToMSS(const std::vector<Eigen::Vector3f>& mss)
{
    if (mss.size() < MSS_SIZE)
    {
        std::stringstream msg;
        msg << "MSS must contain at least " << MSS_SIZE << " points, but contained only"
            << mss.size() << ".";
        throw std::invalid_argument(msg.str());
    }
    
    Eigen::Vector3f p1 = mss[0], p2 = mss[1], p3 = mss[2], p4 = mss[3], p5 = mss[4];

    Hyperplane3f planeOne = Hyperplane3f::Through(p1, p2, p3);

    // bad MSS
    if (std::abs(planeOne.signedDistance(p4)) < 0.01f 
            || std::abs(planeOne.signedDistance(p5)) < 0.01f)
    {
        return Eigen::Matrix3f::Zero();
    }

    Eigen::Vector3f p4Proj = planeOne.projection(p4);
    Hyperplane3f planeTwo = Hyperplane3f::Through(p4, p4Proj, p5);

    
    Eigen::Matrix3f axes;
    axes.col(0) = planeOne.normal();
    axes.col(1) = planeTwo.normal();
    axes.col(2) = axes.col(0).cross(axes.col(1));

    return axes;
}


std::vector<Hyperplane3f> BoxFitter::computeVisiblePlanes(const Eigen::Matrix3f& axes,
                                                          const std::vector<Eigen::Vector3f>& points)
{
    // compute displacements for each normal
    std::vector<float> displacements1, displacements2, displacements3;
    for (const Eigen::Vector3f& p : points)
    {
        displacements1.push_back(- axes.col(0).dot(p));
        displacements2.push_back(- axes.col(1).dot(p));
        displacements3.push_back(- axes.col(2).dot(p));
    }

    // find most frequent displacements
    Histogram histo1(displacements1), histo2(displacements2), histo3(displacements3);

    bool dump = false;
    if (dump)
    {
        dumpHistogram(histo1, "histo1");
        dumpHistogram(histo2, "histo2");
        dumpHistogram(histo3, "histo3");

        // Median filter is not necessary / blurres the max
        histo1.applyMedianFilter();
        histo2.applyMedianFilter();
        histo3.applyMedianFilter();

        dumpHistogram(histo1, "histo1-filtered");
        dumpHistogram(histo2, "histo2-filtered");
        dumpHistogram(histo3, "histo3-filtered");
    }

    // back side not visible => popPeak not necessary
    Hyperplane3f plane1(axes.col(0), histo1.getMaxBinValue());
    Hyperplane3f plane2(axes.col(1), histo2.getMaxBinValue());
    Hyperplane3f plane3(axes.col(2), histo3.getMaxBinValue());

    return std::vector<Hyperplane3f>({plane1, plane2, plane3});
}



Box BoxFitter::computeBox(std::vector<Hyperplane3f>& visiblePlanes,
                          std::vector<std::vector<Eigen::Vector3f>>& planeInliers)
{
    /* Ideally, we now have the visible three planes.
     * We have to find their parallel (invisible) counterparts
     * aka, we have to find the dimensions of the box
     *
     * However, assume we only see two sides.
     * Knowing the dimension of two sides, the third can be extended
     * => take the two planes with most inliers
     * (assume the third one is garbage, besides its normal)
     */

    sortByNumberOfInliers(visiblePlanes, planeInliers);

    SR_LOG_DEBUG << "Got plane inliers of sizes: " << planeInliers[0].size()
                 << ", " << planeInliers[1].size() << ", " << planeInliers[2].size();

    Hyperplane3f planeOne = visiblePlanes[0];
    std::vector<Eigen::Vector3f>& inliersOne = planeInliers.at(0);

    Hyperplane3f planeTwo = visiblePlanes[1];
    std::vector<Eigen::Vector3f>& inliersTwo = planeInliers.at(1);


    SR_LOG_DEBUG << "Drawing selected planes and inliers";
    lifeVisu.clearLayer();
    lifeVisu.shortSleep();

    lifeVisu.drawFittingPlane(planeOne, inliersOne[0], 0);
    lifeVisu.drawFittingPlane(planeTwo, inliersTwo[0], 1);
    lifeVisu.drawInliers(inliersOne, 0);
    lifeVisu.drawInliers(inliersTwo, 1);
    lifeVisu.shortSleep();


    SR_LOG_DEBUG << "Constructing lines...";

    Eigen::Vector3f lineIntersection = planeOne.projection(planeTwo.projection(inliersOne[0]));

    // 1st: directed along normal of plane 1
    // 2nd: directed along normal plane 2
    // 3rd: along intersection line of planeOne and planeTwo

    ParametrizedLine3f line1(lineIntersection, planeOne.normal());
    ParametrizedLine3f line2(lineIntersection, planeTwo.normal());
    ParametrizedLine3f line12(lineIntersection, planeOne.normal().cross(planeTwo.normal()));

    lifeVisu.drawFittingLine(line1, line1.origin(), 0);
    lifeVisu.drawFittingLine(line2, line2.origin(), 1);
    lifeVisu.drawFittingLine(line12, line12.origin(), 2);

    lifeVisu.shortSleep();


    // project inliers onto lines and get min/max line parameters

    SR_LOG_DEBUG << "Projecting inliers onto lines";

    // on line12 from planeOne
    SoftMinMax minMaxT12One(outlierRate, inliersOne.size());
    // on line12 frmo planeTwo
    SoftMinMax minMaxT12Two(outlierRate, inliersTwo.size());
    // on line1 (in planeTwo, orthotogonal to planeOne)
    SoftMinMax minMaxT1(outlierRate, inliersTwo.size());
    // on line2 (in planeOne, orthotogonal to planeTwo)
    SoftMinMax minMaxT2(outlierRate, inliersOne.size());

    /* Visualization: for planeOne (P1)
     *
     *       _____________________/ line parallel to line2
     *      /             maxT2  /
     *     /        P1          /
     *    /                    /
     *___/______________minT2 /_____ line12
     *   |                   /|
     *   |        P2        / |
     *   |                    |
     *   |____________________|
     *  minT12              maxT12
     *
     */

    // planeOne => line 2
    for (Eigen::Vector3f& inlier : inliersOne)
    {
        float t12 = lineProjectionParameter(line12, inlier);
        float t2 = lineProjectionParameter(line2, inlier);
        minMaxT12One.add(t12);
        minMaxT2.add(t2);
    }

    // planeTwo => line 1
    for (Eigen::Vector3f& inlier : inliersTwo)
    {
        float t12 = lineProjectionParameter(line12, inlier);
        float t1 = lineProjectionParameter(line1, inlier);
        minMaxT12Two.add(t12);
        minMaxT1.add(t1);
    }

    float minT1 = minMaxT1.getSoftMin();
    float maxT1 = minMaxT1.getSoftMax();

    float minT2 = minMaxT2.getSoftMin();
    float maxT2 = minMaxT2.getSoftMax();

    // dimensions on 12 are shared between planeOne and planeTwo
    // => take min/max (same line => same parameter space)
    float minT12 = std::min(minMaxT12One.getSoftMin(), minMaxT12Two.getSoftMin());
    float maxT12 = std::max(minMaxT12One.getSoftMax(), minMaxT12Two.getSoftMax());

    SR_LOG_DEBUG << "Got min/maxTs";
    lifeVisu.drawFittingLine(line1, minT1, maxT1, 0);
    lifeVisu.drawFittingLine(line2, minT2, maxT2, 1);
    lifeVisu.drawFittingLine(line12, minT12, maxT12, 2);
    lifeVisu.shortSleep();


    // compute dimensions and directed normals
    float dim12 = maxT12 - minT12;

    float dim1;
    float dim2;
    Eigen::Vector3f normalOne;
    Eigen::Vector3f normalTwo;

    std::tie(dim1, normalOne) = computeDimAndNormal(minT1, maxT1, line1, line12, planeOne);
    std::tie(dim2, normalTwo) = computeDimAndNormal(minT2, maxT2, line2, line12, planeTwo);
    
    // normals shall point towards line12 (towards projections)

    SR_LOG_DEBUG << "Dimensions: " << dim1 << ", " << dim2 << ", " << dim12;


    // now the position remains to be computed

    // start from center point on line12, move along normals to center
    // (dim1/2 along normalOne, dim2/2 along normalTwo)

    Eigen::Vector3f line12Mid = 0.5 * (line12.pointAt(minT12) + line12.pointAt(maxT12));

    Eigen::Vector3f position = line12Mid - (dim1 / 2) * normalOne - (dim2 / 2) * normalTwo;


    /* Visualization:
     *
     *                   ^ n1
     *        M__________|___________ P1   <---> line2
     *        |                         ^      ^
     *    n2  |                         |      |
     *  <-----|          P             dim1  line1
     *        |                         |      |
     *        |                         v      v
     *       P2
     *         <------- dim2 ------->
     */


    Eigen::Vector3f dimensions; // along n1, n2, n3
    dimensions << dim1, dim2, dim12;

    Eigen::Matrix3f axes;
    axes.col(0) = normalOne;
    axes.col(1) = normalTwo;
    axes.col(2) = normalOne.cross(normalTwo);
    
    return Box(position, axes, dimensions);
    
}

int BoxFitter::getMssSize() const
{
    return MSS_SIZE;
}


std::pair<float, Eigen::Vector3f> BoxFitter::computeDimAndNormal(float minT, float maxT,
                                                                 const ParametrizedLine3f& line,
                                                                 const ParametrizedLine3f& line12,
                                                                 const Hyperplane3f& plane)
{
    // we compute the distance in steps and keep track of the results
    // to avoid unnecessary computations
    Eigen::Vector3f lineLimits[] = { line.pointAt(minT), line.pointAt(maxT) };

    Eigen::Vector3f lineProjs[] = { line12.projection(lineLimits[0]), line12.projection(lineLimits[1]) };

    float lineDists[] = { (lineLimits[0] - lineProjs[0]).squaredNorm(),
                          (lineLimits[1] - lineProjs[1]).squaredNorm()
                        };

    int max = lineDists[0] >= lineDists[1] ? 0 : 1;

    float dim = std::sqrt(lineDists[max]);

    Eigen::Vector3f normalDir = lineProjs[max] - lineLimits[max];
    // align with normalDir (assure normal * normalDir >= 0)
    Eigen::Vector3f normal = plane.normal().dot(normalDir) <= 0
            ? Eigen::Vector3f(- plane.normal())    // invert (needs cast)
            : plane.normal();               // correct

    return std::make_pair(dim, normal);
}


float BoxFitter::lineProjectionParameter(const ParametrizedLine3f& line, const Eigen::Vector3f& vector)
{
    Eigen::Vector3f pOnLine = line.projection(vector);

    // line(t) = o + t*d = p => t*d = p - o
    // => t = "(p-o)/d"  (ture in each dimension, including 0)

    return (pOnLine(0) - line.origin()(0)) / line.direction()(0);
}

void BoxFitter::sortByNumberOfInliers(std::vector<Hyperplane3f>& visiblePlanes,
                                      std::vector<std::vector<Eigen::Vector3f>>& planeInliers)
{
    std::vector<std::size_t> sizes({planeInliers[0].size(),
                                    planeInliers[1].size(),
                                    planeInliers[2].size()
                                   });

    std::size_t iMax = std::distance(sizes.begin(), std::max_element(sizes.begin(), sizes.end()));

    auto swap = [&](std::size_t i, std::size_t j)
    {
        auto tempPlane = visiblePlanes[i];
        visiblePlanes[i] = visiblePlanes[j];
        visiblePlanes[j] = tempPlane;
        auto tempInliers = planeInliers[i];
        planeInliers[i] = planeInliers[j];
        planeInliers[j] = tempInliers;
    };

    // swap iMax to 0
    if (iMax != 0)
    {
        swap(0, iMax);
    }

    // sort 1 and 2
    if (planeInliers[1].size() < planeInliers[2].size())
    {
        swap(1, 2);
    }

}

}

