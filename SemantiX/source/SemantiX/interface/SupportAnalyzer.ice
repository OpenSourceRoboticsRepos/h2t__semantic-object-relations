#pragma once

#include <RobotAPI/interface/core/PoseBase.ice>

#include <SemantiX/interface/ShapeExtractor.ice>
#include <SemantiX/interface/SupportGraph.ice>

module armarx
{

    interface SupportAnalyzerInterface
    {
        SupportGraphBase extractSupportGraph(ShapeBaseList objects);
    };

    interface SupportGraphListener
    {
        void reportSupportGraph(SupportGraphBase supportGraph);
    };
    
};
