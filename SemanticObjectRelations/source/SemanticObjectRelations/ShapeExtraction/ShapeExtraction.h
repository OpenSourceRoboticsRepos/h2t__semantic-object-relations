#pragma once

#include "PointCloudSegments.h"
#include "VisualizerInterface.h"

#include "ransac/BoxRansac.h"
#include "ransac/CylinderRansac.h"
#include "ransac/SphereRansac.h"


namespace semrel {


    class ShapeExtractionResult;

    
    /**
     * @brief The ShapeExtraction class
     * 
     * 
     * @param Model error threshold:
     */
    class ShapeExtraction
    {
        
    public:
        
        /// Set the visualizer for support analysis.
        static void setVisualizer(ShapeExtractionVisualizerInterfacePtr&& visualizer);
        /// Get the visualizer for support analysis.
        static ShapeExtractionVisualizerInterface& visu();
        
        
    public:
        
        /// Constructor with default parameters.
        ShapeExtraction(float modelErrorThreshold = 10000);
        
        
        // COMPUTE
        
        /// Extract shapes from the given point cloud.
        /// If concurrency is not disabled, one thread per segment is started.
        ShapeExtractionResult extract(const pcl::PointCloud<pcl::PointXYZRGBL>& labeledPointCloud);

        
        // PARAMETERS
        
        /// Set the maximal number of iterations. 
        /// @see RansacBase
        void setMaxIterations(int iterations);
        
        /// Set the distance threshold (box, cylinder and sphere).
        /// @see RansacBase
        void setDistanceThreshold(float distanceThreshold);
        /// Set the distance threshold for box RANSAC.
        void setDistanceThresholdBox(float distanceThreshold);
        /// Set the distance threshold for PCL based RANSAC (cylinder and sphere).
        void setDistanceThresholdPCL(float distanceThreshold);
        
        /// Set the outlier rate.
        /// @see RansacBase
        void setOutlierRate(float outlierRate);
        
        /// Set the minimal inlier rate. (Box RANSAC)
        void setMinInlierRate(float minInlierRate);
        
        /// Set the size penalty factor and exponent. 
        /// @see RansacBase
        void setSizePenalty(float factor, float exponent);
        
        
        /// Enable/disable box extraction.
        void setBoxExtractionEnabled(bool enabled);
        /// Enable/disable box extraction.
        void setCylinderExtractionEnabled(bool enabled);
        /// Enable/disable box extraction.
        void setSphereExtractionEnabled(bool enabled);

        /// Whether to extract each segment in a separate thread or not.
        void setConcurrencyEnabled(bool enabled);
        
        
    private:
        
        /// The visualizer.
        static ShapeExtractionVisualizerInterfacePtr visualizer;
        
        /// Whether or not box shall be extracted.
        bool enabledBoxExtraction = true;
        /// Whether or not cylinder shall be extracted.
        bool enabledCylinderExtraction = true;
        /// Whether or not spheres shall be extracted.
        bool enabledSphereExtraction = true;

        /// Whether to extract in multiple threads.
        bool enabledConcurrency = true;
        
        
        // PROTOTYPES (get copied for parallel usage)
        // this is useful to store the respective parameters
        
        /// The box ransac.
        BoxRansac protoBoxRansac;
        /// The cylinder ransac.
        CylinderRansac protoCylinderRansac;
        /// The sphere ransac.
        SphereRansac protoSphereRansac;
        
        /// Vector of all ransacs. Useful for actions on all shape ransacs.
        std::vector<std::reference_wrapper<RansacBase>> allRansacs = { 
            protoBoxRansac, protoCylinderRansac, protoSphereRansac 
        };
        
        
        // PARAMETERS
        
        /// Discard a model if its error is above this threshold.
        float modelErrorThreshold;
        
    };
    
    
    /// Result of shape extraction from a labeled point cloud (multiple segments).
    struct ShapeExtractionResult
    {
        /// Map from labels to extracted shapes. 
        /// Mapped shape may be nullptr if no good shape was found.
        std::map<uint32_t, RansacResult> extractedShapes;
        
        /// Returns a ShapeSet containing all found shapes.
        /// Each shape's ID is set to the respective segment label.
        ShapeSet getShapeSet() const;
    };

}
