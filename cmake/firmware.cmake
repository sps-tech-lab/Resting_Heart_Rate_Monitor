set(COMPONENTS app)
set(EXTRA_COMPONENT_DIRS "${CMAKE_SOURCE_DIR}/app" "${CMAKE_SOURCE_DIR}/src/logger" "${BOARD_DIR}/bsp")
set(SDKCONFIG "${CMAKE_BINARY_DIR}/sdkconfig")
include("$ENV{IDF_PATH}/tools/cmake/project.cmake")
