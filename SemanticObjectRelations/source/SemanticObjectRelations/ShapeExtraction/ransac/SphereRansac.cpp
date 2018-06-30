#include "SphereRansac.h"

#include <pcl/sample_consensus/sac_model_sphere.h>
#include <boost/smart_ptr.hpp>


namespace semrel
{

SphereRansac::SphereRansac()
{
    // @Cleanup: Do we need the default constructor?
    errorFunction = &SphereErrorFunction;
}

SphereRansac::SphereRansac(int maxIterations, float distanceThreshold) :
    RansacPCL(maxIterations, distanceThreshold)
{
    errorFunction = &SphereErrorFunction;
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

std::string SphereRansac::shapeName() const
{
    return "Sphere";
}

}
