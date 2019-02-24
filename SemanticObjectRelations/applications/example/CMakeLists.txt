set(TARGET_NAME "${PROJECT_NAME}Example")

find_package(SemanticObjectRelations REQUIRED)
set(LIBRARIES ${SemanticObjectRelations_LIBRARIES})

set(SOURCES
    example.cpp
)

set(HEADERS
    
)

file (COPY segmented-point-cloud.pcd DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} PRIVATE ${LIBRARIES})
