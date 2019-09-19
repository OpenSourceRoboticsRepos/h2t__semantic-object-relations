#pragma once


#include <SemantiX/interface/Shapes.ice>


module armarx
{

    struct TimedShapeBaseList
    {
        long timestampMilliseconds;
        ShapeBaseList shapes;
    };

    interface ShapeListener
    {
        void reportShapes(TimedShapeBaseList timedShapeList);
    };


    interface ShapeMemoryInterface
    {
        TimedShapeBaseList getLatestShapes();
    };

};

