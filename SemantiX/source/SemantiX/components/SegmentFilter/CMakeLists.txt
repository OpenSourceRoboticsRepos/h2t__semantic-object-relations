armarx_component_set_name("SegmentFilter")

set(COMPONENT_LIBS
    RobotAPICore
    VisionXCore VisionXPointCloud
    SemantiXInterfaces
)
set(SOURCES
    SegmentFilter.cpp
)
set(HEADERS
    SegmentFilter.h
)

armarx_add_component("${SOURCES}" "${HEADERS}")
# add unit tests
add_subdirectory(test)
