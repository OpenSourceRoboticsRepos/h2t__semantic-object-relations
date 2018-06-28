
find_package(Eigen3 REQUIRED)
include_directories(System ${Eigen3_INCLUDE_DIR})

find_package(Boost COMPONENTS unit_test_framework REQUIRED)
add_definitions(-DBOOST_TEST_DYN_LINK)

find_package(PCL 1.8 QUIET REQUIRED)
if(PCL_FOUND)
    include_directories(${PCL_INCLUDE_DIRS})
    #link_directories(${PCL_LIBRARY_DIRS})
endif()


set(NON_TEST_SOURCES
    ShapeSetFactory.cpp
)
set(NON_TEST_HEADERS
    ShapeSetFactory.h
)


set(LIBS
    ${PROJECT_NAME}
    ${Boost_UNIT_TEST_FRAMEWORK_LIBRARY}
    #${PCL_LIBRARIES}    
)


# make paths absolute
function(make_absolute FILE_LIST_NAME)
    foreach(rel_file ${${FILE_LIST_NAME}})
        get_filename_component(abs_file ${rel_file} ABSOLUTE)
        list(APPEND ABSOLUTE_FILES ${abs_file})
    endforeach()
    set(${FILE_LIST_NAME} ${ABSOLUTE_FILES} PARENT_SCOPE)
endfunction()

make_absolute(NON_TEST_SOURCES)
make_absolute(NON_TEST_HEADERS)

# == usage ==
# set(TEST_SOURCE_FILES TestOne.cpp TestTwo.cpp)
# add_tests("${TEST_SOURCE_FILES}")

function(add_boost_tests TEST_SOURCE_FILES)

    foreach(TEST_SOURCE_FILE ${TEST_SOURCE_FILES})
    
        get_filename_component(TEST_EXECUTABLE_NAME ${TEST_SOURCE_FILE} NAME_WE)
    
        add_executable(${TEST_EXECUTABLE_NAME} 
            ${TEST_SOURCE_FILE} ${NON_TEST_SOURCES} ${NON_TEST_HEADERS})
        target_link_libraries(${TEST_EXECUTABLE_NAME} "${LIBS}")
    
        file(READ "${TEST_SOURCE_FILE}" SOURCE_FILE_CONTENTS)
        
        string(REGEX MATCHALL "BOOST_AUTO_TEST_CASE\\( *([A-Za-z_0-9]+) *\\)"
               FOUND_TESTS ${SOURCE_FILE_CONTENTS})
        
        foreach(HIT ${FOUND_TESTS})
            string(REGEX REPLACE ".*\\( *([A-Za-z_0-9]+) *\\).*" "\\1" 
                   TEST_NAME ${HIT})
               
               add_test(
                   NAME "${TEST_EXECUTABLE_NAME}.${TEST_NAME}"
                   COMMAND ${TEST_EXECUTABLE_NAME}
                   --run_test=${TEST_NAME} --catch_system_error=yes
               )
        endforeach()
        
    endforeach()
    
endfunction()


add_subdirectory(RelationGraph)
add_subdirectory(ShapeExtraction)
add_subdirectory(Shapes)
add_subdirectory(SupportAnalysis)
