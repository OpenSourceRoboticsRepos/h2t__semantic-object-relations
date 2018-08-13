#pragma once

#include <ArmarXCore/interface/observers/VariantBase.ice>

module armarx
{

    class SupportVertexBase extends armarx::VariantDataClass
    {
        long shapeID; // the ID of the shape corresponding to this vertex
        
        bool udEnabled;
        float udSupportAreaRatio;
        bool udSafe = true;
    };
    
    class SupportEdgeBase extends armarx::VariantDataClass
    {
        int source; // source vertex index
        int target; // target vertex index
        
        bool verticalSeparatingPlane;
        bool fromUncertaintyDetection;
    };
    
    sequence<SupportVertexBase> SupportVertexBaseList;
    sequence<SupportEdgeBase> SupportEdgeBaseList;
    
    class SupportGraphBase extends armarx::VariantDataClass
    {
        SupportVertexBaseList vertices;
        SupportEdgeBaseList edges;
    };
    
    
};
    
