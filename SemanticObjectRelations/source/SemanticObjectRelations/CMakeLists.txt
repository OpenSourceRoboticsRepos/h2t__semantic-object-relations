
set(TARGET_NAME ${PROJECT_NAME})

find_package(Eigen3 REQUIRED)
include_directories(System ${Eigen3_INCLUDE_DIR})

find_package(Boost)
if (Boost_FOUND)
    include_directories(${Boost_INCLUDE_DIR})
endif()

find_package(PCL 1.8 QUIET REQUIRED COMPONENTS common features io sample_consensus)
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
endif()


find_package(Bullet REQUIRED)
if(BULLET_FOUND)
    include_directories(SYSTEM ${BULLET_INCLUDE_DIR})
endif()

if(BULLET_USE_SINGLE_PRECISION)
    message("Using Bullet single precision")
else(BULLET_USE_SINGLE_PRECISION)
    message("Using Bullet double precision")
    add_definitions(-DBT_USE_DOUBLE_PRECISION)
endif(BULLET_USE_SINGLE_PRECISION)


set(LIBRARIES
    ${BULLET_LIBRARIES}
    ${PCL_LIBRARIES}
)

set(SOURCES
    
)

set(HEADERS
    
)


macro(add_files SRC_LIST HDR_LIST)
    get_filename_component(DIR ${CMAKE_CURRENT_SOURCE_DIR} NAME)
    
    foreach(file ${SRC_LIST})
        list(APPEND SOURCES "${DIR}/${file}")
    endforeach()
    
    foreach(file ${HDR_LIST})
        list(APPEND HEADERS "${DIR}/${file}")
    endforeach()
    
    set(SOURCES ${SOURCES} PARENT_SCOPE)
    set(HEADERS ${HEADERS} PARENT_SCOPE)
endmacro()


add_subdirectory(ContactDetection)
add_subdirectory(Hooks)
add_subdirectory(RelationGraph)
add_subdirectory(ShapeExtraction)
add_subdirectory(Shapes)
add_subdirectory(SupportAnalysis)


add_library(${TARGET_NAME} SHARED ${SOURCES} ${HEADERS})
target_link_libraries(${TARGET_NAME} ${LIBRARIES})
set_target_properties(${TARGET_NAME} PROPERTIES PUBLIC_HEADER "${HEADERS}")


install(TARGETS ${TARGET_NAME}
    EXPORT ${TARGET_NAME}Targets
    RUNTIME DESTINATION "${INSTALL_BIN_DIR}" COMPONENT bin
    LIBRARY DESTINATION "${INSTALL_LIB_DIR}" COMPONENT shlib
    PUBLIC_HEADER DESTINATION "${INSTALL_INCLUDE_DIR}/${TARGET_NAME}"
    COMPONENT dev
)

