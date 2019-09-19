#pragma once


#include <SemantiX/interface/Shapes.ice>


module armarx
{

    interface ShapeListener
    {
        void reportShapes(TimedShapeBaseList timedShapeList);
    };


    interface ShapeMemoryInterface
    {
        TimedShapeBaseList getLatestShapes();
    };

};

