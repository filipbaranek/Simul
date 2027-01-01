add_executable(simul-tests
    smoketest.cpp
    common/logging/logconfigtest.cpp
    common/logging/logtest.cpp
    protocol/framing/framedecodertest.cpp
    protocol/framing/frameencodertest.cpp
    protocol/framing/frameheadertest.cpp
    protocol/framing/frametest.cpp
    protocol/identifiers/lobbycodetest.cpp
    protocol/identifiers/typestest.cpp
    protocol/messages/boundedstringtest.cpp
    protocol/messages/connectiontest.cpp
    protocol/messages/handshaketest.cpp
    protocol/messages/messagecodectest.cpp
    protocol/serialization/binaryreadertest.cpp
    protocol/serialization/binarywritertest.cpp)

# Linking the libraries proves that a test binary can use them.
target_link_libraries(simul-tests PRIVATE Catch2::Catch2WithMain simul::common simul::protocol)
# Test helpers are included by their path below tests/, e.g. "protocol/messages/samples.hpp".
target_include_directories(simul-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
simul_set_warnings(simul-tests)

# Registers every TEST_CASE as its own CTest test; PRE_TEST runs the discovery when ctest starts
# instead of during the build.
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(simul-tests DISCOVERY_MODE PRE_TEST)
