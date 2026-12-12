# Simul

Simul is a C++20 client-server framework for real-time collaborative editing. A dedicated,
authoritative server hosts lobbies, orders operations, and manages object locks and versions, while
clients apply the changes to their own data model. The server is application-agnostic: it never
interprets the edited data, only opaque payloads.

## Status

Work in progress. Simul is being developed as part of the diploma thesis *Podpora pre kolaboratívnu
simultánnu editáciu 3D modelov v reálnom čase* (Support for collaborative simultaneous real-time
editing of 3D models). Its first integration target is the 3D modelling application
[SurfaceEditor](https://github.com/iomko/SurfaceEditor).

## How Simul works with SurfaceEditor

Simul does not depend on SurfaceEditor. The integration lives on the SurfaceEditor side, in a
**CollaborationPlugin** that links the Simul client library.

### Code and build

```mermaid
flowchart LR
    subgraph simul["Simul repository (this repo)"]
        libs["libraries<br/>common · protocol · net · server-core · client"]
        server["simul-server<br/>executable"]
    end

    subgraph se["SurfaceEditor repository"]
        copy["copy of Simul<br/>(source code only)"]
        plugin["CollaborationPlugin<br/>(.so)"]
        app["SurfaceEditor<br/>application"]
    end

    image[("Docker image<br/>ghcr.io/filipbaranek/simul-server")]

    simul -->|"copied by CI on every<br/>push to main"| copy
    copy -->|"add_subdirectory,<br/>links simul::client"| plugin
    app -->|"loads at runtime<br/>(dlopen)"| plugin
    server -->|"built by CI"| image
```

- After every push to `main` that passes CI, the pipeline copies Simul's source code into the
  SurfaceEditor repository as a single commit that references the Simul commit it came from. Simul's
  own commit history is not copied.
- The plugin builds that copy with `add_subdirectory` and links only `simul::client`. The server is
  never part of SurfaceEditor; it runs as a Docker container on a remote host.

### At runtime

```mermaid
flowchart LR
    subgraph wsA["Workstation of user A"]
        seA["SurfaceEditor"] <-->|"own edits /<br/>others' changes"| plA["CollaborationPlugin<br/>(simul::client)"]
    end

    subgraph wsB["Workstation of user B"]
        seB["SurfaceEditor"] <-->|"own edits /<br/>others' changes"| plB["CollaborationPlugin<br/>(simul::client)"]
    end

    srv["simul-server<br/>lobbies · locks · ordered change log"]

    plA <-->|"TCP 7777<br/>locks, changes, cursors"| srv
    plB <-->|"TCP 7777<br/>locks, changes, cursors"| srv
```

| Part | Responsibility |
|---|---|
| SurfaceEditor | Scene, meshes, tools, rendering. Knows nothing about networking. |
| CollaborationPlugin | Translates SurfaceEditor edits into Simul operations and back: serialises a change into a payload, applies incoming changes on the main (OpenGL) thread, rolls back rejected ones, shows other users' cursors and locks. |
| `simul::client` | Connection, login, lobbies, locks, ordering of incoming changes. Runs its own network thread and hands events to the host application. |
| `simul-server` | Hosts lobbies, assigns every change a global order number, checks locks and object versions. Treats payloads as opaque bytes and never sees geometry. |

## Requirements

- Linux
- GCC 14+ or Clang 18+
- CMake 3.25+
- Git

Third-party libraries (Asio, spdlog, Catch2) are downloaded automatically during the CMake configure
step.

## Build and test

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Available presets: `debug`, `release`, `asan` (AddressSanitizer + UndefinedBehaviorSanitizer).

## Formatting

C++ code is formatted by clang-format (`.clang-format`), version pinned in
`.pre-commit-config.yaml`. Install [pre-commit](https://pre-commit.com) and enable the hook once
per clone:

```sh
pre-commit install
```

A commit with unformatted C++ is then rejected and the files are fixed in place; add them again
and commit. `pre-commit run --all-files` formats the whole repository. CI runs the same check.
`// clang-format off` / `// clang-format on` keep hand-made layouts, e.g. byte lists grouped per
field in tests.

## Repository layout

```
libs/       libraries (common, protocol, net, server-core, client)
apps/       executables (simul-server, simul-bot)
tests/      unit tests (simul-tests)
cmake/      CMake helper modules (dependencies, compiler warnings)
deploy/     deployment configuration (Docker Compose)
```

C++ code lives only in these places:

| Code | Location | Included as |
|---|---|---|
| Library header | `libs/<lib>/include/<feature>/<name>.hpp` | `<simul/<lib>/<feature>/<name>.hpp>` |
| Library source | `libs/<lib>/src/<feature>/<name>.cpp` | |
| Executable | `apps/<app>/src/<name>.cpp` | |
| Unit test | `tests/<lib>/<feature>/<name>test.cpp` | |

The `simul/<lib>/` prefix exists only in the build tree (see `cmake/include-prefix.cmake`), so Simul's
headers cannot clash with a host project's headers of the same name.

### Logging modules

Every library and executable logs to its own module, with its own level in `SIMUL_LOG_LEVEL`
(e.g. `info,net=debug`). The `SIMUL_LOG_*` macros take the module from the path of the file they are
used in:

| Path | Module |
|---|---|
| `libs/common/`, `tests/common/` | `common` |
| `libs/protocol/`, `tests/protocol/` | `protocol` |
| `libs/net/`, `tests/net/` | `net` |
| `libs/server-core/`, `apps/simul-server/`, `tests/server-core/` | `server` |
| `libs/client/`, `tests/client/` | `client` |
| `apps/simul-bot/` | `bot` |

```cpp
SIMUL_LOG_INFO << "accepted connection from " << endpoint;     // module from the file's path
SIMUL_LOG_WARN_TO(Module::Client) << "reconnecting";           // explicit module
```

Logging from a file outside these folders does not compile. A new library or executable needs a
`Module` value and a row in `MODULE_PATHS` (`libs/common/include/logging/log.hpp`), and its name in
`MODULE_NAMES` (`libs/common/src/logging/logconfig.cpp`). Code outside Simul, such as a host
application's plugin, uses the explicit `_TO` macros.
