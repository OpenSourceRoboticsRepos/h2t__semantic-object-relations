
set(TARGET_NAME "${PROJECT_NAME}Example")

find_package(Eigen3 REQUIRED)
include_directories(SYSTEM  ${Eigen3_INCLUDE_DIR})

find_package(Boost)
if (Boost_FOUND)
    include_directories(SYSTEM ${Boost_INCLUDE_DIR})
endif()

find_package(PCL 1.8 REQUIRED COMPONENTS io sample_consensus)
include_directories(SYSTEM ${PCL_INCLUDE_DIRS})
link_directories(${PCL_LIBRARY_DIRS})

find_package(Bullet REQUIRED)
if(BULLET_FOUND)
    include_directories(SYSTEM ${BULLET_INCLUDE_DIR})

    BulletCheckPrecision()
endif()

find_package(SemanticObjectRelations REQUIRED)
if (SemanticObjectRelations_FOUND)
    include_directories(${SemanticObjectRelations_INCLUDE_DIR})
endif()


set(LIBRARIES
    ${PCL_IO_LIBRARY}
    ${PCL_SAMPLE_CONSENSUS_LIBRARY}
    ${SemanticObjectRelations_LIBRARIES}
)

set(SOURCES
    example.cpp
)

set(HEADERS
    
)

file (COPY segmented-point-cloud.pcd DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} PRIVATE ${LIBRARIES})
