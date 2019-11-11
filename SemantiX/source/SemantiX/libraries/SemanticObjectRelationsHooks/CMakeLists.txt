set(LIB_NAME       SemanticObjectRelationsHooks)

armarx_component_set_name("${LIB_NAME}")
armarx_set_target("Library: ${LIB_NAME}")

set(LIBS
    SemantiXHooks
)

set(LIB_FILES
    ArmarXLog.cpp
    ArmarXVisualizer.cpp
)

set(LIB_HEADERS
    ArmarXLog.h
    ArmarXVisualizer.h
)

armarx_add_library("${LIB_NAME}" "${LIB_FILES}" "${LIB_HEADERS}" "${LIBS}")
