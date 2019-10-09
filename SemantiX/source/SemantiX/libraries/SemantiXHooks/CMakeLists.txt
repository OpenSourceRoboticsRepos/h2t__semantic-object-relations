set(LIB_NAME       SemantiXHooks)

armarx_component_set_name("${LIB_NAME}")
armarx_set_target("Library: ${LIB_NAME}")

set(LIBS
    RobotAPICore
    SemantiXVariants
)

set(LIB_FILES
    ArmarXLog.cpp
    ArmarXVisualizer.cpp
)

set(LIB_HEADERS
    ArmarXLog.h
    ArmarXVisualizer.h
    SemantiXHooks.h
)

armarx_add_library("${LIB_NAME}" "${LIB_FILES}" "${LIB_HEADERS}" "${LIBS}")
# add unit tests
add_subdirectory(test)
