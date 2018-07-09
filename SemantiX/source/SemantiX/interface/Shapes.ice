#pragma once
 
#include <ArmarXCore/interface/observers/VariantBase.ice>
#include <RobotAPI/interface/core/PoseBase.ice>


module armarx
{

    ["cpp:virtual"]
    class ShapeBase extends VariantDataClass
    {
        long id;
    };
    
    ["cpp:virtual"]
    class BoxBase extends ShapeBase
    {
        Vector3Base position;
        QuaternionBase orientation;
        Vector3Base extents;
    };

    ["cpp:virtual"]
    class CylinderBase extends ShapeBase
    {
        Vector3Base position;
        Vector3Base direction;
        float radius;
        float height;
    };
    
    ["cpp:virtual"]
    class SphereBase extends ShapeBase
    {
        Vector3Base position;
        float radius;
    };
    
    
    class TriangleBase
    {
        int v0;
        int v1;
        int v2;
        int n0;
        int n1;
        int n2;
    };
    
    sequence<TriangleBase> TriangleBaseList;
    
    class TriMeshBase
    {
        Vector3BaseList vertices;
        Vector3BaseList normals;
        TriangleBaseList triangles;
    };
    
    
    ["cpp:virtual"]
    class MeshShapeBase extends ShapeBase
    {
        Vector3Base position;
        QuaternionBase orientation;
        TriMeshBase mesh;
    };
    
    sequence<ShapeBase> ShapeBaseList;
    
};
