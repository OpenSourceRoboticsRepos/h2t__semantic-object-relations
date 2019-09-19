armarx_component_set_name("AABBShapeExtractor")


find_package(Simox QUIET)
armarx_build_if(Simox_FOUND "Simox not available")

#find_package(PCL 1.8 QUIET)
#armarx_build_if(PCL_FOUND "PCL not available")


set(COMPONENT_LIBS
#    ${PCL_COMMON_LIBRARY}
    VirtualRobot

    RobotAPICore
    VisionXInterfaces VisionXCore VisionXPointCloud

    SemantiXVariants
)

set(SOURCES
    shapes_from_aabbs.cpp
    AABBShapeExtractor.cpp
)
set(HEADERS
    shapes_from_aabbs.h
    AABBShapeExtractor.h
)


armarx_add_component("${SOURCES}" "${HEADERS}")


# Add application.

armarx_component_set_name("AABBShapeExtractorApp")
set(COMPONENT_LIBS AABBShapeExtractor)
armarx_add_component_executable(main.cpp)
