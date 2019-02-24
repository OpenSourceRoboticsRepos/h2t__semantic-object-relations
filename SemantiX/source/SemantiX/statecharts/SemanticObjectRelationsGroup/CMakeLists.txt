armarx_component_set_name("SemanticObjectRelationsGroup")

set(COMPONENT_LIBS SemantiXVariants)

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
