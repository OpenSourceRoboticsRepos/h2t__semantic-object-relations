
set(TARGET_NAME "${PROJECT_NAME}Example")

find_package(Eigen3 REQUIRED)
include_directories(System ${Eigen3_INCLUDE_DIR})

find_package(Boost)
if (Boost_FOUND)
    include_directories(${Boost_INCLUDE_DIR})
endif()

find_package(PCL 1.8 QUIET REQUIRED COMPONENTS common io)
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
endif()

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
    ${PCL_LIBRARIES}
    ${SemanticObjectRelations_LIBRARIES}
)

set(SOURCES
    example.cpp
)

set(HEADERS
    
)

file (COPY segmented-point-cloud.pcd DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})

add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} ${LIBRARIES})
