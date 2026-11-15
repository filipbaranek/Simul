add_library(simul-net STATIC
    src/placeholder.cpp)
add_library(simul::net ALIAS simul-net)

simul_include_prefix(simul-net net)
target_compile_features(simul-net PUBLIC cxx_std_20)
target_link_libraries(simul-net PUBLIC simul::protocol simul::common asio::asio)
simul_set_warnings(simul-net)
