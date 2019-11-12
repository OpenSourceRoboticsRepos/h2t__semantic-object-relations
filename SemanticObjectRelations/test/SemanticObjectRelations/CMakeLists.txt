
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
    message(STATUS "Adding tests ...")

    set(TEST_EXECUTABLE_NAME ${NAME})

    add_executable(${TEST_EXECUTABLE_NAME}
        ${TEST_SOURCE_FILES} ${NON_TEST_SOURCES} ${TEST_SOURCE_HEADERS})
    target_link_libraries(${TEST_EXECUTABLE_NAME} PRIVATE "${LIBS}")

    foreach(TEST_SOURCE_FILE ${TEST_SOURCE_FILES})
        message(STATUS "  Scanning source file ${TEST_SOURCE_FILE}")

        file(READ "${TEST_SOURCE_FILE}" SOURCE_FILE_CONTENTS)

        # Look for test suites.
        string(REGEX MATCHALL "BOOST_(FIXTURE|AUTO)_TEST_SUITE\\( *([A-Za-z_0-9\,\ ]+) *\\)"
            FOUND_SUITES ${SOURCE_FILE_CONTENTS})

        foreach(FOUND_SUITE ${FOUND_SUITES})
            # message("    Found suite entry: ${FOUND_SUITE}")

            # Find suite name.
            string(REGEX REPLACE ".*\\( *([A-Za-z_0-9]+).*" "\\1"
                   SUITE_NAME "${FOUND_SUITE}")
            message(STATUS "    Found test suite ${SUITE_NAME}")

            # Find suite contents.
            string(FIND "${SOURCE_FILE_CONTENTS}" "${FOUND_SUITE}" SUITE_START)
            # message("      Suite starts at ${SUITE_START}")

            string(SUBSTRING "${SOURCE_FILE_CONTENTS}" "${SUITE_START}" -1 SUITE_CONTENTS)
            string(FIND "${SUITE_CONTENTS}" "BOOST_AUTO_TEST_SUITE_END()" SUITE_END)
            # message("      Suite ends at ${SUITE_END} after start.")

            string(SUBSTRING "${SUITE_CONTENTS}" 0 "${SUITE_END}" SUITE_CONTENTS)
            # message("      Suite contents: \n${SUITE_CONTENTS}")


            # Find test cases.
            string(REGEX MATCHALL "BOOST_(AUTO|FIXTURE)_TEST_CASE\\( *( *[A-Za-z_0-9]+ *,? *)* *\\)"
                   FOUND_CASES ${SUITE_CONTENTS})

            foreach(FOUND_CASE ${FOUND_CASES})
                string(REGEX REPLACE ".*\\( *([A-Za-z_0-9]+) *,?.*\\).*" "\\1"
                    CASE_NAME ${FOUND_CASE})

                set(TEST_NAME "${SUITE_NAME}.${CASE_NAME}")
                message(STATUS "      Adding test ${TEST_NAME}")

                add_test(
                    NAME "${TEST_NAME}"
                    COMMAND ${TEST_EXECUTABLE_NAME}
                    --run_test=${SUITE_NAME}/${CASE_NAME} --catch_system_error=yes
                    )
               endforeach()

        endforeach()

    endforeach()

endfunction()

set(TEST_SOURCES
    main.cpp
    ShapeListFixture.cpp

    RelationGraph/AttributedGraphTest.cpp
    RelationGraph/GraphVisualizationTest.cpp
    RelationGraph/RelationGraphTest.cpp

    ShapeExtraction/ShapeErrorTest.cpp

    Shapes/LineIntersectionTest.cpp
    Shapes/ShapeListTest.cpp
    Shapes/ShapeMapTest.cpp
    Shapes/ShapeTypeOverloadingTest.cpp

    Shapes/json/basic.cpp
    Shapes/json/containers.cpp
    Shapes/json/custom.cpp
    Shapes/json/tools.cpp
    Shapes/json/RegisteredShape.cpp

    Spatial/SpatialRelationsTest.cpp

    SupportAnalysis/SupportGraphTest.cpp
)

set(TEST_HEADERS
    ShapeListFixture.h

    Shapes/json/tools.h
    Shapes/json/RegisteredShape.h
)

add_boost_tests(SemanticObjectRelationsTest
    "${TEST_SOURCES}"
    "${TEST_HEADERS}"
)
