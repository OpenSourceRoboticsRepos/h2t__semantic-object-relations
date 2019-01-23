armarx_component_set_name("SegmentFilter")

#find_package(MyLib QUIET)
#armarx_build_if(MyLib_FOUND "MyLib not available")
#
# all include_directories must be guarded by if(Xyz_FOUND)
# for multiple libraries write: if(X_FOUND AND Y_FOUND)....
#if(MyLib_FOUND)
#    include_directories(${MyLib_INCLUDE_DIRS})
#endif()

find_package(IVT QUIET)
find_package(VTK QUIET)

find_package(PCL 1.8 QUIET)
armarx_build_if(PCL_FOUND "PCL not available")
if(PCL_FOUND)
    include_directories(SYSTEM ${PCL_INCLUDE_DIRS})
    link_directories(${PCL_LIBRARY_DIRS})
endif()

find_package(Simox QUIET)
armarx_build_if(Simox_FOUND "Simox not available")
if (Simox_FOUND)
    include_directories(${Simox_INCLUDE_DIRS})
endif()


set(COMPONENT_LIBS 
    ArmarXCoreInterfaces ArmarXCore
    RobotAPICore
    VisionXCore VisionXPointCloud VisionXInterfaces
    #ArmarXSimulationInterfaces

    ${PCL_LIBRARIES}
    ${Simox_LIBRARIES}

    ivt
    ivtopencv

    SemantiXInterfaces
)

set(SOURCES
    SegmentFilter.cpp
    #@TEMPLATE_LINE@@COMPONENT_PATH@/@COMPONENT_NAME@.cpp
)
set(HEADERS
    SegmentFilter.h
    #@TEMPLATE_LINE@@COMPONENT_PATH@/@COMPONENT_NAME@.h
)

armarx_add_component("${SOURCES}" "${HEADERS}")

# add unit tests
add_subdirectory(test)
