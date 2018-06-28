#include "SphereRansac.h"

#include <boost/smart_ptr.hpp>

#include <pcl/sample_consensus/sac_model_sphere.h>


using namespace semrel;

SphereRansac::SphereRansac()
{
}

SphereRansac::SphereRansac(int maxIterations, float distanceThreshold) :
    RansacPCL(maxIterations, distanceThreshold)
{
}

pcl::SampleConsensusModel<SphereRansac::PointR>::Ptr SphereRansac::getSampleConsensusModel()
{
    return boost::make_shared<pcl::SampleConsensusModelSphere<PointR>>(pointCloud);
}

ShapePtr SphereRansac::makeShape(const Eigen::VectorXf& coefficients, 
                                 const std::vector<int>& inlierIndices)
{
    (void) inlierIndices; // unused
    /*
     * Sphere coefficients (4D):
     * [center.x center.y center.z radius]
     * Source: http://docs.pointclouds.org/trunk/group__sample__consensus.html
     */
    Eigen::Vector3f center = coefficients.head(3);
    float radius = coefficients(3);

    return std::make_shared<Sphere>(center, radius);
}

const ShapeError& SphereRansac::getShapeError() const
{
    return sphereError;
}

std::string SphereRansac::shapeName() const
{
    return "Sphere";
}
