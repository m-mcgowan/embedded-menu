// Built by the nodiscard_* tests in test/CMakeLists.txt with -Werror.
// With IGNORE_ADD_RESULT or IGNORE_EXECUTE_RESULT defined, a Result is thrown
// away and the build must fail; with neither, it must succeed.
#include <embedded_menu/registry.h>

static void ping(emenu::Cmd&) {}

int main() {
    emenu::Registry<1> registry;
#ifdef IGNORE_ADD_RESULT
    registry.add("ping", {ping});
#else
    if (registry.add("ping", {ping}) != emenu::Result::OK) return 1;
#endif

    emenu::BufferWriter<64> out;
    emenu::Cmd cmd(out);
#ifdef IGNORE_EXECUTE_RESULT
    registry.execute("ping", cmd);
#else
    if (registry.execute("ping", cmd) != emenu::Result::OK) return 1;
#endif
    return 0;
}
