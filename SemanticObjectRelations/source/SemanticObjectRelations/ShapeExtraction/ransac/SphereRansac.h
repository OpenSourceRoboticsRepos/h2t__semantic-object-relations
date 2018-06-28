#pragma once

#include <SemanticObjectRelations/Shapes/Sphere.h>

#include "RansacPCL.h"
#include "error/SphereError.h"


namespace semrel {

    /**
     * @brief RANSAC for spheres based on PCL sample consensus.
     * 
     * @param @see RansacBase
     */
    class SphereRansac : public RansacPCL
    {
    public:
        
        /// Constructor for default parameters.
        SphereRansac();
        
        /// Constructor with max iterations and distance threshold.
        SphereRansac(int maxIterations, float distanceThreshold);
        
        
    protected:
        
        /// @see RansacPCL::getSampleConsensusModel()
        virtual pcl::SampleConsensusModel<PointR>::Ptr getSampleConsensusModel() override;
        
        /// @see RansacPCL::makeShape()
        virtual ShapePtr makeShape(const Eigen::VectorXf& coefficients,
                                   const std::vector<int>& inlierIndices) override;
        
        /// @see RansacBase::getShapeError()
        virtual const ShapeError& getShapeError() const override;
        virtual std::string shapeName() const override;
        
        
    private:
        
        /// Shape error for spheres.
        SphereError sphereError;
        
    };

}
