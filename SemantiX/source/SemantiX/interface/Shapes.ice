#pragma once
 
#include <ArmarXCore/interface/observers/VariantBase.ice>
#include <RobotAPI/interface/core/PoseBase.ice>


module armarx
{

    ["cpp:virtual"]
    class ShapeBase extends armarx::VariantDataClass
    {
        long id;
    };
    
    ["cpp:virtual"]
    class BoxBase extends ShapeBase
    {
        armarx::Vector3Base position;
        armarx::QuaternionBase orientation;
        armarx::Vector3Base extents;
    };

    ["cpp:virtual"]
    class CylinderBase extends ShapeBase
    {
        armarx::Vector3Base position;
        armarx::Vector3Base direction;
        float radius;
        float height;
    };
    
    ["cpp:virtual"]
    class SphereBase extends ShapeBase
    {
        armarx::Vector3Base position;
        float radius;
    };
    
    sequence<ShapeBase> ShapeListBase;
    
};
