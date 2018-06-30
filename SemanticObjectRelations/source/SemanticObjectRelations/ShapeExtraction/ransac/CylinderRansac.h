#pragma once

#include <SemanticObjectRelations/Shapes/Cylinder.h>

#include "RansacPCL.h"


namespace semrel
{

/**
 * @brief RANSAC for cylinders based on PCL sample consensus.
 *
 * @param @see RansacBase
 */
class CylinderRansac : public RansacPCL
{
public:

    /// Constructor for default parameters.
    CylinderRansac();

    /// Constructor with max iterations and distance threshold.
    CylinderRansac(int maxIterations, float distanceThreshold);


protected:

    /// @see RansacPCL::getSampleConsensusModel()
    virtual pcl::SampleConsensusModel<PointR>::Ptr getSampleConsensusModel() override;

    /// @see RansacPCL::makeShape()
    virtual ShapePtr makeShape(const Eigen::VectorXf& coefficients,
                               const std::vector<int>& inlierIndices) override;

    /// @see RansacBase::shapeName()
    virtual std::string shapeName() const override;
};

}
