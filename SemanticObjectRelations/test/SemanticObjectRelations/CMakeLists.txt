
find_package(Eigen3 REQUIRED)
include_directories(SYSTEM ${Eigen3_INCLUDE_DIR})

find_package(Boost COMPONENTS unit_test_framework REQUIRED)
add_definitions(-DBOOST_TEST_DYN_LINK)

set(LIBS
    ${PROJECT_NAME}
    ${Boost_UNIT_TEST_FRAMEWORK_LIBRARY}
    #${PCL_LIBRARIES}
)

# Maybe we should execute all boost tests in a suite in a single CTest
function(add_boost_tests NAME TEST_SOURCE_FILES TEST_SOURCE_HEADERS)

    set(TEST_EXECUTABLE_NAME ${NAME})

    add_executable(${TEST_EXECUTABLE_NAME}
        ${TEST_SOURCE_FILES} ${NON_TEST_SOURCES} ${TEST_SOURCE_HEADERS})
    target_link_libraries(${TEST_EXECUTABLE_NAME} PRIVATE "${LIBS}")

    foreach(TEST_SOURCE_FILE ${TEST_SOURCE_FILES})
        file(READ "${TEST_SOURCE_FILE}" SOURCE_FILE_CONTENTS)

        string(REGEX MATCH "BOOST_AUTO_TEST_SUITE\\( *([A-Za-z_0-9]+) *\\)"
               FOUND_SUITE ${SOURCE_FILE_CONTENTS})
        if (FOUND_SUITE)
            string(REGEX REPLACE ".*\\( *([A-Za-z_0-9]+) *\\).*" "\\1"
                   SUITE_NAME "${FOUND_SUITE}")
        else()
            string(REGEX MATCH "BOOST_FIXTURE_TEST_SUITE\\( *([A-Za-z_0-9]+) *, [A-Za-z_0-9]+\\)"
                   FOUND_SUITE ${SOURCE_FILE_CONTENTS})
           string(REGEX REPLACE ".*\\( *([A-Za-z_0-9]+) *, [A-Za-z_0-9]+\\).*" "\\1"
                  SUITE_NAME "${FOUND_SUITE}")
        endif()


        string(REGEX MATCHALL "BOOST_(AUTO|FIXTURE)_TEST_CASE\\( *( *[A-Za-z_0-9]+ *,? *)* *\\)"
               FOUND_TESTS ${SOURCE_FILE_CONTENTS})

        foreach(HIT ${FOUND_TESTS})
            string(REGEX REPLACE ".*\\( *([A-Za-z_0-9]+) *,?.*\\).*" "\\1"
                   TEST_NAME ${HIT})

            add_test(
                NAME "${SUITE_NAME}.${TEST_NAME}"
                COMMAND ${TEST_EXECUTABLE_NAME}
                --run_test=${SUITE_NAME}/${TEST_NAME} --catch_system_error=yes
            )
        endforeach()

    endforeach()

endfunction()

set(TEST_SOURCES
    main.cpp
    ShapeListFactory.cpp

    RelationGraph/GraphVisualizationTest.cpp
    RelationGraph/RelationGraphTest.cpp

    ShapeExtraction/ShapeErrorTest.cpp

    Shapes/LineIntersectionTest.cpp
    Shapes/ShapeListTest.cpp
    Shapes/ShapeMapTest.cpp
    Shapes/ShapeTypeOverloadingTest.cpp

    SupportAnalysis/SupportGraphTest.cpp
)

set(TEST_HEADERS
    ShapeListFactory.h
)

add_boost_tests(SemanticObjectRelationsTest
    "${TEST_SOURCES}"
    "${TEST_HEADERS}"
)
