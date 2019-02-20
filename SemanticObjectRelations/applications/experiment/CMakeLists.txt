
set(TARGET_NAME "${PROJECT_NAME}Experiment")

find_package(Eigen3 REQUIRED)
include_directories(SYSTEM ${Eigen3_INCLUDE_DIR})

find_package(Boost)
if (Boost_FOUND)
    include_directories(SYSTEM ${Boost_INCLUDE_DIR})
endif()

find_package(PCL 1.8 REQUIRED COMPONENTS common io sample_consensus)
link_directories(${PCL_LIBRARY_DIRS})
include_directories(SYSTEM ${PCL_INCLUDE_DIRS})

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
    ${PCL_SAMPLE_CONSENSUS_LIBRARY}
    ${PCL_IO_LIBRARY}
    ${SemanticObjectRelations_LIBRARIES}
)

set(SOURCES
    experiment.cpp
    CommonParameterSet.cpp
    ParameterSet.cpp
    StrategyParameterSet.cpp
)

set(HEADERS
    CommonParameterSet.h
    ParameterSet.h
    StrategyParameterSet.h
)

file (COPY params-strategy.txt DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
file (COPY params-common.txt DESTINATION ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})


add_executable(${TARGET_NAME} ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} PRIVATE ${LIBRARIES})
