
set(SOURCES_LOCAL
    ShapeExtraction.cpp
    PointCloudSegments.cpp
    
    ransac/BoxFitter.cpp
    ransac/BoxRansac.cpp
    ransac/CylinderRansac.cpp
    ransac/SphereRansac.cpp
    ransac/RansacPCL.cpp
    ransac/RansacBase.cpp
    ransac/ShapeErrorFunction.cpp
    
    util/Histogram.cpp
    util/PlaneIntersection.cpp
    util/SoftMinMax.cpp
)

set(HEADERS_LOCAL
    ShapeExtraction.h
    PointCloudSegments.h
    VisualizerInterface.h
    
    ransac/BoxFitter.h
    ransac/BoxRansac.h
    ransac/CylinderRansac.h
    ransac/SphereRansac.h
    ransac/RansacPCL.h
    ransac/RansacBase.h
    ransac/ShapeErrorFunction.h
    
    util/Histogram.h
    util/PlaneIntersection.h
    util/SoftMinMax.h
)


add_files("${SOURCES_LOCAL}" "${HEADERS_LOCAL}")
