#pragma once

#include <SemanticObjectRelations/Hooks/VisualizerInterface.h>

#include <SemanticObjectRelations/ContactDetection/ContactPoint.h>

namespace semrel
{

    class ContactDetectionVisualizerInterface : public VisualizerInterface
    {
    public:
        ContactDetectionVisualizerInterface() {}
        
        // Contact detection
        virtual void drawShapeMargin(const ShapePtr& shape, float margin) {}
        virtual void drawContactPoints(const ContactPointList& contactPointList) {}
        
    };
    
    using ContactDetectionVisualizerInterfacePtr = std::unique_ptr<ContactDetectionVisualizerInterface>;

}
