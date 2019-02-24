set(LIB_NAME       SemantiXVariants)

armarx_component_set_name("${LIB_NAME}")
armarx_set_target("Library: ${LIB_NAME}")

find_package(SemanticObjectRelations)
armarx_build_if(SemanticObjectRelations_FOUND "SemanticObjectRelations not available")

set(LIBS RobotAPICore ${SemanticObjectRelations_LIBRARIES} SemantiXInterfaces)

set(LIB_FILES
    SemantiXVariantsFactories.cpp
    ShapeVariants.cpp
    SupportGraphVariant.cpp
#@TEMPLATE_LINE@@COMPONENT_PATH@/@COMPONENT_NAME@.cpp
)
set(LIB_HEADERS
    SemantiXVariantsFactories.h
    ShapeVariants.h
    SupportGraphVariant.h
    VariantListSerialization.h
#@TEMPLATE_LINE@@COMPONENT_PATH@/@COMPONENT_NAME@.h
)


armarx_add_library("${LIB_NAME}" "${LIB_FILES}" "${LIB_HEADERS}" "${LIBS}")

# add unit tests
add_subdirectory(test)
