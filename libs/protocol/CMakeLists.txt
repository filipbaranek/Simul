# Pure library: messages, serialisation and framing, no sockets.
add_library(simul-protocol STATIC
    src/framing/frame.cpp
    src/framing/framedecoder.cpp
    src/framing/frameencoder.cpp
    src/framing/frameheader.cpp
    src/identifiers/lobbycode.cpp
    src/messages/connection.cpp
    src/messages/handshake.cpp
    src/messages/messagecodec.cpp
    src/serialization/binaryreader.cpp
    src/serialization/binarywriter.cpp)
add_library(simul::protocol ALIAS simul-protocol)

simul_include_prefix(simul-protocol protocol)
target_compile_features(simul-protocol PUBLIC cxx_std_20)
simul_set_warnings(simul-protocol)
