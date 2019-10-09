###
### CMakeLists.txt file for SemantiX Interfaces
###

# Dependencies on interface libraries to other ArmarX Packages must be specified
# in the following variable separated by whitespaces
set(SemantiX_INTERFACE_DEPEND
    ArmarXCore
    RobotAPI
    VisionX
)

# List of slice files to include in the interface library
set(SLICE_FILES
    SegmentFilter.ice
    SemanticObjectRelationsMemory.ice
    ShapeExtractor.ice
    ShapeListener.ice
    Shapes.ice
    SupportAnalyzer.ice
    SupportGraph.ice
    SupportGraphListener.ice
)

# generate the interface library
armarx_interfaces_generate_library(SemantiX "${SemantiX_INTERFACE_DEPEND}")
