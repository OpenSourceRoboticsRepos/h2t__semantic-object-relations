set(TARGET_NAME "${PROJECT_NAME}PerformanceEval")

find_package(SemanticObjectRelations REQUIRED)
#find_package(Python2 COMPONENTS Development NumPy)

set(LIBRARIES ${SemanticObjectRelations_LIBRARIES}
              ${PCL_LIBRARIES}

    )

set(SOURCES
    performance-eval.cpp
)

set(HEADERS
)

#target_include_directories(${PROJECT_NAME} PRIVATE ${Python2_common/homes/students/helmond2/repos/semantic-object-relations/SemanticObjectRelations/build/applications/performance-eval})
#target_link_libraries(${TARGET_NAME}  ${PYTHON_LIBRARIES})

add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} PRIVATE ${LIBRARIES})



#include_directories(${PCL_INCLUDE_DIRS})
#link_directories(${PCL_LIBRARY_DIRS})
#add_definitions(${PCL_DEFINITIONS})

#add_executable (voxel_grid voxel_grid.cpp)
#target_link_libraries (voxel_grid ${PCL_LIBRARIES})
