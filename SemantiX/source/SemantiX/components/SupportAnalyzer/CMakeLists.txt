armarx_component_set_name("SupportAnalyzer")

set(COMPONENT_LIBS
    ${SemanticObjectRelations_LIBRARIES}
    VisionXComponentPlugins
    SemanticObjectRelationsHooks
    SemantiXVariants
)

set(SOURCES
    SupportAnalyzer.cpp
)
set(HEADERS
    SupportAnalyzer.h
)

armarx_add_component("${SOURCES}" "${HEADERS}")
# add unit tests
add_subdirectory(test)
