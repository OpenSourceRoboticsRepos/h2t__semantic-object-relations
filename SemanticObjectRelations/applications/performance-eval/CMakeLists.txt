set(TARGET_NAME "${PROJECT_NAME}PerformanceEval")

find_package(SemanticObjectRelations REQUIRED)
find_package(PCL 1.2 REQUIRED)


set(LIBRARIES ${SemanticObjectRelations_LIBRARIES}
              ${PCL_LIBRARIES}
              ${PCL_LIBRARY_DIRS} #me

    )

set(SOURCES
    performance-eval.cpp
    #random_sample_consensus.cpp #me
)

set(HEADERS
)

include_directories(${PCL_INCLUDE_DIRS}) #me
link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})

#add_executable (random_sample_consensus random_sample_consensus.cpp)
#target_link_libraries (random_sample_consensus ${PCL_LIBRARIES})

add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} PRIVATE ${LIBRARIES})

#add_executable (random_sample_consensus random_sample_consensus.cpp)
#target_link_libraries (random_sample_consensus ${PCL_LIBRARIES})
