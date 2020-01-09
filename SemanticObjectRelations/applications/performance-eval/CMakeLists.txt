set(TARGET_NAME "${PROJECT_NAME}PerformanceEval")

find_package(SemanticObjectRelations REQUIRED)
set(LIBRARIES ${SemanticObjectRelations_LIBRARIES})

set(SOURCES
    performance-eval.cpp
)

set(HEADERS
)

add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} PRIVATE ${LIBRARIES})
