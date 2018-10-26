armarx_component_set_name("KinematicAnalyzerApp")

find_package(IVT COMPONENTS ivt ivtopencv QUIET)
if (IVT_FOUND)
    include_directories(${IVT_INCLUDE_DIRS})
endif()
armarx_build_if(IVT_FOUND "ivt opencv bridge not available")

set(COMPONENT_LIBS
    ArmarXCoreInterfaces
    ArmarXCore
    KinematicAnalyzer
)

set(EXE_SOURCE main.cpp)

armarx_add_component_executable("${EXE_SOURCE}")
