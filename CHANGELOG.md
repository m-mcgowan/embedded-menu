# Changelog

All notable changes to this project will be documented in this file.
Follows [Keep a Changelog](https://keepachangelog.com/) conventions.

## [Unreleased]

## [0.2.0] - 2026-12-30

### Added
- A registry can be built from a constant table of commands and takes its size
  from the table, so it cannot run out of room:
  `const CommandDef commands[] = {...}; Registry registry(commands);`
  `Registry<N> registry(commands)` registers the table and leaves room for `add()`.
- `Registry::status()` reports the first registration that failed (a duplicate
  name, or a command without a handler), so a table can be checked once at startup.
- `JsonSerial` and `BasicSerial` take their size from the registry:
  `JsonSerial js(registry, output)`.

### Changed
- `Result` is `[[nodiscard]]`: ignoring the result of `Registry::add()` or
  `Registry::execute()` is now a compiler warning, so a command that failed to
  register no longer goes unnoticed. Check the result, or cast it to
  `(void)` and check `status()`.

### Fixed
- A JSON reply of digits beyond an `int`'s range (a 15-digit ID, say) is written
  as the string the handler gave, instead of being clamped or truncated.
- Defining `EMENU_USE_STD_FUNCTION` no longer breaks the build. `<functional>`
  was included inside `namespace emenu`.
- The `pico` PlatformIO example compiles its sources as C++17. The board core
  had been overriding it with C++14.

## [0.1.0] - 2026-10-18

### Added
- Per-command access levels for the JSON transport
- Parameter schema in the command registry, reported by discovery
- Insight Hub example SPA, and a `--spa` option for the serial-to-WebSocket bridge
- Hardware-neutral integration tests that run against a PTY firmware simulator
- Streaming JsonWriter for incremental JSON output
- JSON discovery protocol and TUI suppression mode
- Python client library with protocol, client, and integration tests
- Cross-language integration tests between C++ and Python
- GitHub Actions CI workflow with PlatformIO example builds
- Pluggable framing layer: HDLC (CRC-16), SLIP, and COBS
- Serial-to-WebSocket bridge and browser SPA with plugin system
- Core command registry, JSON serial transport, and basic serial console
- Design proposal document (PROPOSAL.md)

### Changed
- embedded-bridge's C++ library is fetched at a pinned release (v0.2.0)

### Fixed
- JSON replies write NaN and infinite floats as `null`
- Over-long JSON values and lines are rejected instead of truncated
- Each JSON reply line is written in one piece, so other output can't split it
- Bug fixes in JSON handling and expanded test coverage
