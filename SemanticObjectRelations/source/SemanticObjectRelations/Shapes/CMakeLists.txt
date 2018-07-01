

set(SOURCES_LOCAL
    Box.cpp
    Cylinder.cpp
    MeshShape.cpp
    Shape.cpp
    Sphere.cpp
    TriMesh.cpp
    
    utils/LineIntersection.cpp
)

set(HEADERS_LOCAL
    Box.h
    Cylinder.h
    EigenTypedefs.h
    MeshShape.h
    Shape.h
    Shapes.h
    Sphere.h
    TriMesh.h
    
    utils/LineIntersection.h
)


add_files("${SOURCES_LOCAL}" "${HEADERS_LOCAL}")


