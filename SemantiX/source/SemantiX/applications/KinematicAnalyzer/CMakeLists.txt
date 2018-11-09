armarx_component_set_name("KinematicAnalyzerApp")

find_package(IVT COMPONENTS ivt ivtopencv QUIET)
if (IVT_FOUND)
    include_directories(${IVT_INCLUDE_DIRS})
endif()
armarx_build_if(IVT_FOUND "ivt opencv bridge not available")

find_package(PCL 1.8 QUIET)
armarx_build_if(PCL_FOUND "PCL not available")
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
    link_directories(${PCL_LIBRARY_DIRS})
endif()

find_package(SemanticObjectRelations)
armarx_build_if(SemanticObjectRelations_FOUND "SemanticObjectRelations not available")
if (SemanticObjectRelations_FOUND)
    include_directories(${SemanticObjectRelations_INCLUDE_DIRS})
endif()

set(COMPONENT_LIBS
    ArmarXCoreInterfaces
    ArmarXCore
    KinematicAnalyzer
)

set(EXE_SOURCE main.cpp)

armarx_add_component_executable("${EXE_SOURCE}")
