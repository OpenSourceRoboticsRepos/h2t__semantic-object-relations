#pragma once

#include "ActReasoning.h"
#include "SupportGraph.h"

#include <SemanticObjectRelations/ContactDetection/ContactDetection.h>

namespace semrel
{


    /**
     * @brief Geometric reasoning determines the act relation between each 
     * pair of objects.
     * 
     * @param Vertical separating plane - Assume support: (default: false)
     *      If true, edges are added if the separating plane is vertical.
     * 
     * @param @see ContactDetection
     * @param @see ActReasoning
     */
    class GeometricReasoning
    {
    public:
        
        /// Constructor.
        GeometricReasoning(float vertSepPlaneAssumeSupport = false);

        
        /// Compute contacts and act relation.
        SupportGraph performGeometricReasoning(const ShapeSet& objects);

        
        /// Set whether or not to add edges for vertical separating planes.
        void setVertSepPlaneAssumeSupport(bool assumeSupport);

        /// @see ContactDetection
        void setContactMargin(float margin);
        /// @see ActReasoning
        void setGravityVector(const Eigen::Vector3f& gravity);
        /// @see ActReasoning
        void setVertSepPlaneAngleMax(float angleMax);
        
        
    private:

        /// Build the act graph from the contact graph.
        SupportGraph buildActGraph(const semrel::ContactGraph& contactGraph,
                                   const ShapeSet& objects);

        /// The contact detection.
        ContactDetection contactDetection;

        /// The act reasoning.
        ActReasoning actReasoning;

        
        /// Whether or not to add edges for vertical separating planes.
        bool vertSepPlaneAssumeSupport;

    };

}
