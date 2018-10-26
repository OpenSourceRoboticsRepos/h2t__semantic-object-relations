armarx_component_set_name("KinematicAnalyzer")

if (IVT_FOUND)
    include_directories(${IVT_INCLUDE_DIRS})
endif()

find_package(OpenCV)
if(OpenCV_FOUND)
    include_directories(SYSTEM ${OpenCV_INCLUDE_DIRS})
endif()

find_package(SemanticObjectRelations)
armarx_build_if(SemanticObjectRelations_FOUND "SemanticObjectRelations not available")
if (SemanticObjectRelations_FOUND)
    include_directories(${SemanticObjectRelations_INCLUDE_DIRS})
endif()

set(COMPONENT_LIBS
    ArmarXCoreInterfaces
    ArmarXCore
    VisionXInterfaces
    VisionXCore

    ${IVT_LIBRARIES}
    ${OpenCV_LIBRARIES}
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
