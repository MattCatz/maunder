cmake_minimum_required(VERSION 3.10)
project(libubox_mqtt VERSION 1.0.0 LANGUAGES C)

# Set C standard
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
set(CMAKE_C_FLAGS "-g -Wall -Wextra")

# Find required packages
# find_package(PkgConfig REQUIRED)

# Find libubox
FIND_LIBRARY(UBOX NAMES ubox)

# Find libmosquitto
FIND_LIBRARY(MOSQUITTO NAMES mosquitto)

# Build with address sanitizer
# add_compile_options(-fsanitize=address)
# add_link_options(-fsanitize=address)

# Library source files
set(LIB_SOURCES mqtt.c topic.c topic_tree.c)
set(LIB_HEADERS mqtt.h topic.h)

# Create static library
add_library(libubox_mqtt_static STATIC ${LIB_SOURCES})
target_sources(libubox_mqtt_static PUBLIC FILE_SET HEADERS FILES ${LIB_HEADERS})
target_include_directories(libubox_mqtt_static PUBLIC ${UBOX_INCLUDE_DIRS} ${MOSQUITTO_INCLUDE_DIRS})
target_link_libraries(libubox_mqtt_static PUBLIC ubox mosquitto)
set_target_properties(libubox_mqtt_static PROPERTIES OUTPUT_NAME ubox_mqtt)

# Create shared library
add_library(libubox_mqtt_shared SHARED ${LIB_SOURCES})
target_sources(libubox_mqtt_shared PUBLIC FILE_SET HEADERS FILES ${LIB_HEADERS})
target_include_directories(libubox_mqtt_shared PUBLIC ${UBOX_INCLUDE_DIRS} ${MOSQUITTO_INCLUDE_DIRS})
target_link_libraries(libubox_mqtt_shared PRIVATE ubox mosquitto)
set_target_properties(libubox_mqtt_shared PROPERTIES 
    OUTPUT_NAME ubox_mqtt
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

option(BUILD_TESTING "..." ON)
if (BUILD_TESTING)
    add_subdirectory(test)
endif()

option(BUILD_EXAMPLES "..." ON)
if (BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Installation
install(TARGETS libubox_mqtt_static libubox_mqtt_shared
    LIBRARY COMPONENT Runtime
    ARCHIVE COMPONENT Development
    FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/libubox_mqtt
)