SET(TEST_ROOT_DIR "${CMAKE_BINARY_DIR}/tests")

# this must be set by ./{c,cxx}/CMakeLists.txt
SET(TEST_DIR "")

# Dummy target that causes all the specific test targets to run due to its
# dependency on them. This makes available a 'tests' target the user can call
# explicitly.
SET(test-runner "tests")
add_custom_target(${test-runner}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

MACRO(SUBDIRLIST result curdir)
  FILE(GLOB children RELATIVE ${curdir} ${curdir}/*)
  SET(dirlist "")
  FOREACH(child ${children})
    IF(IS_DIRECTORY ${curdir}/${child})
      LIST(APPEND dirlist ${child})
    ENDIF()
  ENDFOREACH()
  SET(${result} ${dirlist})
ENDMACRO()

#

# configure the executable test target that has name tgname.
MACRO(CONFIGURE_TARGET tgname)
    # naming the target with a test. prefix to take advantage of tab
    # autocompletion when looking for test targets to run.
    SET(test_runtg test.${tgname})

    target_include_directories(${tgname} PRIVATE
            ${PROJECT_SOURCE_DIR}/src/
    )

    target_link_libraries(${tgname} libtarp)

    set_target_properties(${tgname} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${TEST_DIR}"
    )

    # add a target that runs the test binary; note this typically does not
    # run so the user must call it explicitly; having a separate target for
    # each subdirectory given is convenient if the test takes a long time to
    # run.
    # The dependency on the test binary ensures the binary is always built
    # first.
    add_custom_target(${test_runtg}
        DEPENDS ${tgname}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        COMMENT "Running ${TEST_DIR}/${tgname} ..."
        COMMAND ${tgname}
    )

    add_dependencies(${test-runner} ${test_runtg})
ENDMACRO()

#

# For tests to be run the following structure is expected.
# 1) each logically separate set of tests should be in its own subdirectory,
#    nested directly under <ROOT PROJECT DIR>/tests/.
# 2) this subdirectory must contain .c or .cxx source files, and one of these
#    files must contain a main() function.
#
# For each subdirectory a separate executable binary is built (since each
# subdirectory contains a file with a main()) and then executed to run the tests.
# The binary is named tgname.test. tgname is whatever name was given to
# add_executable. Typically it will be the subdirectory name of the respective
# test e.g. avl => avl.test.
# Each binary/set of tests can be run by calling a test.tgname
# target e.g. test.avl. All these targets can be invoked all at the same time
# by running the 'tests' target.

#

add_subdirectory(c)
add_subdirectory(cxx)


