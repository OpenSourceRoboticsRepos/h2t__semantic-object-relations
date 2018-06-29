

set(SOURCES_LOCAL
    BulletRigidBody.cpp
    BulletWorld.cpp
    ContactDetection.cpp
    ContactGraph.cpp
    ContactPoint.cpp
    VisualizerInterface.cpp
)

set(HEADERS_LOCAL   
    BulletRigidBody.h
    BulletWorld.h
    ContactDetection.h
    ContactGraph.h
    ContactPoint.h
    VisualizerInterface.h
)



add_files("${SOURCES_LOCAL}" "${HEADERS_LOCAL}")
set(SOURCES ${SOURCES} PARENT_SCOPE)
set(HEADERS ${HEADERS} PARENT_SCOPE)
