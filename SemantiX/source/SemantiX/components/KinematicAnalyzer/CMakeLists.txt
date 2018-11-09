armarx_component_set_name("KinematicAnalyzer")

if (IVT_FOUND)
    include_directories(${IVT_INCLUDE_DIRS})
endif()

find_package(OpenCV)
if(OpenCV_FOUND)
    include_directories(SYSTEM ${OpenCV_INCLUDE_DIRS})
endif()

find_package(PCL 1.8 QUIET)
armarx_build_if(PCL_FOUND "PCL not available")
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
    link_directories(${PCL_LIBRARY_DIRS})
endif()

find_package(Simox QUIET)
armarx_build_if(Simox_FOUND "Simox not available")
if (Simox_FOUND)
    include_directories(${Simox_INCLUDE_DIRS})
endif()

find_package(SemanticObjectRelations)
armarx_build_if(SemanticObjectRelations_FOUND "SemanticObjectRelations not available")
if (SemanticObjectRelations_FOUND)
    include_directories(${SemanticObjectRelations_INCLUDE_DIRS})
endif()

set(COMPONENT_LIBS
    ArmarXCoreInterfaces
    ArmarXCore
    RobotAPICore
    VisionXInterfaces
    VisionXCore
    VisionXPointCloud

    ${IVT_LIBRARIES}
    ${OpenCV_LIBRARIES}
    ${Simox_LIBRARIES}
    ${SemanticObjectRelations_LIBRARIES}
    )

set(SOURCES
./KinematicAnalyzer.cpp
#@TEMPLATE_LINE@@COMPONENT_PATH@/@COMPONENT_NAME@.cpp
)
set(HEADERS
./KinematicAnalyzer.h
#@TEMPLATE_LINE@@COMPONENT_PATH@/@COMPONENT_NAME@.h
)

armarx_add_component("${SOURCES}" "${HEADERS}")

# add unit tests
add_subdirectory(test)
