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
 * 
 * ## Parameters:
 * - Enable Uncertainty Detection: (default: true)
 *   Whether or not to run uncertainty detection on support graph.
 * 
 * ### Other parameters: 
 * @see GeometricReasoning
 * @see UncertaintyDetection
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


    /**
     * 
     * @brief Extract the support relation of the given shapes and return it
     * as support graph.
     * @param objects the objects
     * @param safeObjectIDs Specified objects will always be labeled safe by
     *  Uncertainty Detection (if enabled). If empty, all objects who are
     *  unsupported in the intermediate support graph (as determined by the 
     *  act relation) will be used instead.
     * @return the support graph
     */
    SupportGraph performSupportAnalysis(const ShapeList& objects,
                                        std::set<ShapeID> safeObjectIDs = {}) const;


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


private:

    /// The visualizer.
    static SupportAnalysisVisualizerInterfacePtr visualizer;

    /// Returns the IDs of all vertices which have no in-edges.
    static void insertUnsupportedObjects(const SupportGraph& supportGraph, std::set<ShapeID>& ids);

    /// Build the support graph from act graph.
    SupportGraph buildSupportGraph(const SupportGraph& act) const;

    /// The geometric reasoning.
    GeometricReasoning geometricReasoning;
    /// The uncertainty detection.
    UncertaintyDetection uncertaintyDetection;


    // PARAMETERS

    /// If true, run uncertainty detection on support graph.
    bool uncertaintyDetectionEnabled;

};

}
