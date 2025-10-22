ADD_DEFINITIONS(-I..)
INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(mqtt_example example.c)
target_link_libraries(mqtt_example PRIVATE mqtt_uloop_static )