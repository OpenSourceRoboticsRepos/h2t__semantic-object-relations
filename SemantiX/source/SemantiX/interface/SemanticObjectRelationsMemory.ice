#pragma once


#include <SemantiX/interface/ShapeListener.ice>


module armarx
{

    interface SemanticObjectRelationsMemoryInterface extends ShapeListener
    {
        TimedShapeBaseList getLatestShapes();
    };

};

