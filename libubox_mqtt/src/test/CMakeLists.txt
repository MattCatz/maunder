# Enable testing
enable_testing()

# Download and build Unity testing framework
include(FetchContent)

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG        v2.5.2
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(unity)

# Create Unity library target
add_library(unity_framework STATIC
    ${unity_SOURCE_DIR}/src/unity.c
)

target_include_directories(unity_framework PUBLIC
    ${unity_SOURCE_DIR}/src
)

ADD_DEFINITIONS(-I..)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/..)

# Custom target to run tests with verbose output
add_custom_target(check
    COMMAND ${CMAKE_CTEST_COMMAND} --verbose
    DEPENDS topic_test
    COMMENT "Running unit tests"
)

macro(add_unit_test TEST_NAME)
    # Generate target names based on input
    set(TEST_EXECUTABLE "${TEST_NAME}_test")
    set(TEST_SOURCE "${TEST_NAME}.test.c")
    set(TEST_TARGET_NAME "${TEST_NAME}_tests")
    
    # Test executable
    add_executable(${TEST_EXECUTABLE}
        ${TEST_SOURCE}
    )
    
    # Link test executable with main library and Unity
    target_link_libraries(${TEST_EXECUTABLE}
        mqtt_uloop_static
        unity_framework
    )
    
    # Include Unity headers for tests
    target_include_directories(${TEST_EXECUTABLE} PRIVATE
        ${unity_SOURCE_DIR}/src
    )
    
    # Set compiler flags for tests
    target_compile_options(${TEST_EXECUTABLE} PRIVATE ${LIBUBOX_CFLAGS_OTHER})
    
    # Add test to CTest
    add_test(
        NAME ${TEST_TARGET_NAME}
        COMMAND ${TEST_EXECUTABLE}
    )
    
    # Add the test executable as a dependency to the global check target
    # (The check target itself should be defined once in your main CMakeLists.txt)
    if(TARGET check)
        add_dependencies(check ${TEST_EXECUTABLE})
    endif()
    
endmacro()

add_unit_test(topic)
add_unit_test(topic_tree)