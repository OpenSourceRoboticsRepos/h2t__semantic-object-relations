armarx_component_set_name("ShapeExtractor")

set(COMPONENT_LIBS
    VisionXPointCloud VisionXCore

    ${SemanticObjectRelations_LIBRARIES}

    SemanticObjectRelationsHooks
    SemantiXVariants
)

set(SOURCES
    ShapeExtractor.cpp
)
set(HEADERS
    ShapeExtractor.h
)

armarx_add_component("${SOURCES}" "${HEADERS}")
# add unit tests
add_subdirectory(test)
