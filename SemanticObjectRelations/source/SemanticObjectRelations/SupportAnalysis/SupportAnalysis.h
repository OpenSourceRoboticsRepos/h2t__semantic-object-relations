#pragma once

#include <SemanticObjectRelations/Shapes/Shape.h>

#include "GeometricReasoning.h"
#include "SupportGraph.h"
#include "UncertaintyDetection.h"
#include "VisualizerInterface.h"


namespace semrel
{
    /**
     * @brief Support analysis determines the support relation between a 
     * number of objects in a scene.
     * 
     * @param Enable Uncertainty Detection: (default: true)
     *      Whether or not to run uncertainty detection on support graph.
     * @param @see GeometricReasoning
     * @param @see UncertaintyDetection
     */
    class SupportAnalysis
    {
    
    public:

        /// Set the visualizer for support analysis.
        static void setVisualizer(SupportAnalysisVisualizerInterfacePtr&& visualizer);
        /// Get the visualizer for support analysis.
        static SupportAnalysisVisualizerInterface& visu();
        
        
    public:
        
        /// Constructor.
        SupportAnalysis(bool enableUncertaintyDetection = true);

        
        /// Extract the support relation of the given shapes and return it as support graph.
        SupportGraph performSupportAnalysis(const ShapeSet& objects);


        // PARAMETERS
        
        /// Enable or disable uncertainty detection.
        void setUncertaintyDetectionEnabled(bool enabled);

        /// @see GeometricReasoning, @see UncertaintyDetection
        void setGravityVector(const Eigen::Vector3f& gravity);

        /// @see GeometricReasoning
        void setContactMargin(float margin);
        /// @see GeometricReasoning
        void setVertSepPlaneAngleMax(float angleMax);
        /// @see GeometricReasoning
        void setVertSepPlaneAssumeSupport(bool assumeSupport);
        
        /// @see UncertaintyDetection
        void setSupportAreaRatioMin(float supportAreaRatioMin);
        /// @see UncertaintyDetection
        void setFloorID(std::size_t floorID);
        /// @see UncertaintyDetection
        void setFloorAgnostic();

        
    private:
        
        /// The visualizer.
        static SupportAnalysisVisualizerInterfacePtr visualizer;
        
        
        /// Build the support graph from act graph.
        SupportGraph buildSupportGraph(const SupportGraph& act);
        
        /// The geometric reasoning.
        GeometricReasoning geometricReasoning;
        /// The uncertainty detection.
        UncertaintyDetection uncertaintyDetection;
        
        
        // PARAMETERS
        
        /// If true, run uncertainty detection on support graph.
        bool uncertaintyDetectionEnabled;

    };

}
