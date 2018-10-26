find_package(IVT COMPONENTS ivt ivtopencv QUIET)
armarx_build_if(IVT_FOUND "ivt opencv bridge not available")

add_subdirectory(SegmentFilter)
add_subdirectory(ShapeExtractor)
add_subdirectory(SupportAnalyzer)

add_subdirectory(KinematicAnalyzer)
