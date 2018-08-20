armarx_component_set_name("SemanticObjectRelationsGroup")

#find_package(MyLib QUIET)
#armarx_build_if(MyLib_FOUND "MyLib not available")
#
# all include_directories must be guarded by if(Xyz_FOUND)
# for multiple libraries write: if(X_FOUND AND Y_FOUND)....
#if(MyLib_FOUND)
#    include_directories(${MyLib_INCLUDE_DIRS})
#endif()

find_package(Eigen3 QUIET)
armarx_build_if(Eigen3_FOUND "Eigen3 not available")
if (Eigen3_FOUND)
    include_directories(${Eigen3_INCLUDE_DIR})
endif()

#find_package(Simox QUIET)
#armarx_build_if(Simox_FOUND "Simox-VirtualRobot not available")
#if (Simox_FOUND)
#    include_directories(${Simox_INCLUDE_DIRS})
#endif()


find_package(SemanticObjectRelations)
armarx_build_if(SemanticObjectRelations_FOUND "SemanticObjectRelations not available")
if (SemanticObjectRelations_FOUND)
    include_directories(${SemanticObjectRelations_INCLUDE_DIRS})
endif()

set(COMPONENT_LIBS
#   ${Simox_LIBRARIES}
    SemantiXVariants
)

# Sources

set(SOURCES
SemanticObjectRelationsGroupRemoteStateOfferer.cpp
)

set(HEADERS
SemanticObjectRelationsGroupRemoteStateOfferer.h
SemanticObjectRelationsGroup.scgxml
)

# adds all existing state headers and sources to CMake
armarx_generate_statechart_cmake_lists()

armarx_add_component("${SOURCES}" "${HEADERS}")
