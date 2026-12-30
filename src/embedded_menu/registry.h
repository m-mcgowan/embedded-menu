#pragma once

#include "cmd.h"
#include "handler.h"

#include <array>
#include <string.h>

namespace emenu {

/// The outcome of a registry call. It is [[nodiscard]]: the compiler warns when
/// a call's Result is ignored, so a command that failed to register (the table
/// is full, the name is taken) cannot go missing unnoticed.
enum class [[nodiscard]] Result {
    OK = 0,
    NOT_FOUND,
    TABLE_FULL,
    DUPLICATE,
    INVALID_ARG,
};

/// One row of a command table: a name and its options, as passed to add().
struct CommandDef {
    const char* name;
    RegistrationOptions options;
};

/// Fixed-capacity command registry. No heap allocation.
///
/// Built from a constant command table, the registry takes its size from the
/// table, so it cannot run out of room:
///
///     const emenu::CommandDef commands[] = {
///         {"ping", {ping_handler, "Echo a ping"}},
///         {"led",  {led_handler,  "Control LED", "hw"}},
///     };
///     emenu::Registry registry(commands);   // a Registry<2>
///
/// Commands can also be added one at a time with add().
template <size_t N = 32>
class Registry {
public:
    Registry() = default;

    /// Registers every command in the table. A larger registry, such as
    /// Registry<8> registry(commands), leaves room for add() afterwards.
    /// A duplicate or invalid row is left out and reported by status().
    template <size_t M>
    explicit Registry(const CommandDef (&table)[M]) {
        static_assert(M <= N, "the command table is larger than the registry");
        for (const auto& def : table) {
            (void)add(def.name, def.options);  // a failure is kept in status()
        }
    }

    /// Registers one command. Returns OK, or why it was left out:
    /// INVALID_ARG (no name or handler), DUPLICATE (the name is already a
    /// command's name or alias) or TABLE_FULL. The first failure is also kept in status().
    Result add(const char* name, const RegistrationOptions& opts) {
        Result r = _add(name, opts);
        if (r != Result::OK && _status == Result::OK) _status = r;
        return r;
    }

    /// OK while every registration so far has succeeded, otherwise the first
    /// failure. Check it once after building the registry from a table.
    Result status() const { return _status; }

    Result execute(const char* name, Cmd& cmd) const {
        const auto* entry = find(name);
        if (!entry) return Result::NOT_FOUND;
        cmd.set_command_name(name);
        entry->handler(cmd);
        return Result::OK;
    }

    const CommandEntry* find(const char* name) const {
        if (!name) return nullptr;
        for (size_t i = 0; i < _count; i++) {
            if (_entries[i].matches(name)) return &_entries[i];
        }
        return nullptr;
    }

    size_t count() const { return _count; }
    constexpr size_t capacity() const { return N; }

    const CommandEntry* begin() const { return _entries.data(); }
    const CommandEntry* end() const { return _entries.data() + _count; }

    size_t find_by_group(const char* group, const CommandEntry** out,
                         size_t out_capacity) const {
        size_t n = 0;
        for (size_t i = 0; i < _count && n < out_capacity; i++) {
            if (_entries[i].group && strcmp(_entries[i].group, group) == 0) {
                out[n++] = &_entries[i];
            }
        }
        return n;
    }

private:
    Result _add(const char* name, const RegistrationOptions& opts) {
        if (!name || !opts.handler) return Result::INVALID_ARG;
        if (find(name)) return Result::DUPLICATE;
        if (_count >= N) return Result::TABLE_FULL;

        auto& e = _entries[_count];
        e.name = name;
        e.handler = opts.handler;
        e.help = opts.help;
        e.group = opts.group;
        for (size_t i = 0; i < EMENU_MAX_ALIASES; i++) {
            e.aliases[i] = opts.aliases[i];
        }
        for (size_t i = 0; i < EMENU_MAX_PARAM_DEFS; i++) {
            e.params[i] = opts.params[i];
        }
        e.access = opts.access;
        _count++;
        return Result::OK;
    }

    std::array<CommandEntry, N> _entries{};
    size_t _count = 0;
    Result _status = Result::OK;
};

/// Registry registry(commands) gives a Registry sized to the table.
template <size_t M>
Registry(const CommandDef (&)[M]) -> Registry<M>;

}  // namespace emenu
