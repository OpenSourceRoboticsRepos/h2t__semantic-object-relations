armarx_component_set_name("SegmentFilterApp")

#find_package(MyLib QUIET)
#armarx_build_if(MyLib_FOUND "MyLib not available")
#
# all include_directories must be guarded by if(Xyz_FOUND)
# for multiple libraries write: if(X_FOUND AND Y_FOUND)....
#if(MyLib_FOUND)
#    include_directories(${MyLib_INCLUDE_DIRS})
#endif()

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


set(COMPONENT_LIBS
    ArmarXCoreInterfaces
    ArmarXCore
    SegmentFilter
    VisionXInterfaces
)

set(EXE_SOURCE main.cpp)

armarx_add_component_executable("${EXE_SOURCE}")
