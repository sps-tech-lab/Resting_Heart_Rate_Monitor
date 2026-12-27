idf_component_register(SRCS "logger.cpp" INCLUDE_DIRS ".")
target_compile_definitions(${COMPONENT_LIB} PRIVATE LOGGER_VERSION="${PROJECT_VER}")
