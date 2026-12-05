#include <simul/common/logging/log.hpp>
#include <simul/common/logging/logconfig.hpp>

#include <asio/co_spawn.hpp>
#include <asio/detached.hpp>
#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <asio/signal_set.hpp>
#include <asio/use_awaitable.hpp>

#include <csignal>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <system_error>

// Placeholder until the real server exists: accepts connections and closes them right away, so the
// container and deploy checks have something to connect to.
namespace
{

constexpr asio::ip::port_type LISTEN_PORT{7777};

asio::awaitable<void> acceptConnections(asio::ip::tcp::acceptor& acceptor)
{
    for (;;) {
        const asio::ip::tcp::socket socket{co_await acceptor.async_accept(asio::use_awaitable)};
        std::error_code             error{};
        const auto                  peer{socket.remote_endpoint(error)};
        if (!error) {
            SIMUL_LOG_DEBUG << "accepted connection from " << peer;
        }
    }
}

void run()
{
    asio::io_context        io{};
    asio::ip::tcp::acceptor acceptor{io, {asio::ip::tcp::v4(), LISTEN_PORT}};
    asio::signal_set        signals{io, SIGINT, SIGTERM};

    signals.async_wait([&io](const std::error_code&, int signal) {
        SIMUL_LOG_INFO << "received " << (signal == SIGTERM ? "SIGTERM" : "SIGINT") << ", stopping";
        io.stop();
    });

    asio::co_spawn(io, acceptConnections(acceptor), asio::detached);

    SIMUL_LOG_INFO << "simul-server " << SIMUL_VERSION << " (" << SIMUL_BUILD_SHA
                   << ") listening on port " << LISTEN_PORT;
    io.run();
    SIMUL_LOG_INFO << "simul-server stopped";
}

} // namespace

int main(int argc, char* argv[])
{
    using simul::common::Log;
    using simul::common::LogConfig;

    if (argc > 1 && std::string_view{argv[1]} == "--version") {
        std::cout << "simul-server " << SIMUL_VERSION << " (" << SIMUL_BUILD_SHA << ")\n";
        return 0;
    }

    LogConfig config{};
    try {
        config = LogConfig::fromEnv();
    } catch (const std::invalid_argument& e) {
        std::cerr << "simul-server: invalid SIMUL_LOG_LEVEL: " << e.what() << '\n';
        return 1;
    }

    Log::init(config);
    int exitCode{};
    
    try {
        run();
    } catch (const std::exception& e) {
        SIMUL_LOG_CRITICAL << e.what();
        exitCode = 1;
    }

    Log::shutdown();
    return exitCode;
}
