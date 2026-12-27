add_executable(logger_host app/host.cpp src/logger/logger.cpp platforms/host/bsp/bsp.cpp)
target_include_directories(logger_host PRIVATE src/logger platforms/host/bsp)
target_compile_features(logger_host PRIVATE cxx_std_17)
target_compile_options(logger_host PRIVATE -Wall -Wextra)
enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME synthetic_sessions COMMAND "${Python3_EXECUTABLE}"
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/test_sessions.py" "$<TARGET_FILE:logger_host>")
