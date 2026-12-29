add_library(host_logger src/logger/logger.cpp platforms/host/bsp/bsp.cpp)
target_include_directories(host_logger PUBLIC src/logger platforms/host/bsp)
target_compile_definitions(host_logger PRIVATE LOGGER_VERSION="${PROJECT_VER}")
target_compile_features(host_logger PUBLIC cxx_std_17)
target_compile_options(host_logger PRIVATE -Wall -Wextra)
add_executable(logger_host app/host.cpp)
target_link_libraries(logger_host PRIVATE host_logger)
enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_executable(failure_test platforms/host/bsp/failure_test.cpp)
target_link_libraries(failure_test PRIVATE host_logger)
add_test(NAME synthetic_sessions COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_sessions.py" "$<TARGET_FILE:logger_host>" "$<TARGET_FILE:failure_test>")
add_executable(motion_test platforms/host/bsp/motion_test.cpp)
target_link_libraries(motion_test PRIVATE host_logger)
add_test(NAME motion_detector COMMAND motion_test)

configure_file(scripts/session_replay.py "${CMAKE_CURRENT_BINARY_DIR}/session_replay"
    FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE
    @ONLY)
add_custom_target(session_replay ALL)
add_dependencies(session_replay motion_test)
add_test(NAME session_replay_cli COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_replay.py" "${CMAKE_CURRENT_BINARY_DIR}/session_replay")
