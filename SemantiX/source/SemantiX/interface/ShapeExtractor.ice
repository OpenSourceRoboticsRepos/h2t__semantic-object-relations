#pragma once

#include <VisionX/interface/core/PointCloudProcessorInterface.ice>

#include <SemantiX/interface/Shapes.ice>


module armarx
{

    interface ShapeExtractorInterface extends visionx::PointCloudProcessorInterface
    {
        /** 
         * Returns the latest extracted object hypotheses.
         * Does not wait for a running process to finish.
         */
        ShapeBaseList getLatestObjectHypotheses();
        /** 
         * Returns the current object hypotheses. 
         * Waits for a currently running process to finish and returns its result.
         */
        ShapeBaseList getCurrentObjectHypotheses();
    };

    interface ShapeExtractorListener
    {
        void reportExtractedShapes(ShapeBaseList shapes);
    };

};
    
