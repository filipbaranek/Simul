add_library(simul-common STATIC
    src/logging/log.cpp
    src/logging/logconfig.cpp)
add_library(simul::common ALIAS simul-common)

simul_include_prefix(simul-common common)
target_compile_features(simul-common PUBLIC cxx_std_20)
target_link_libraries(simul-common PUBLIC spdlog::spdlog)
simul_set_warnings(simul-common)
