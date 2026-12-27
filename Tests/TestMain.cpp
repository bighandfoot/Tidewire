#include <cstring>
#include "Checks.h"
int failures = 0;
int main (int argc, char** argv) // optional group: osc | fx | engine | output
{
    auto want = [&] (const char* g) { return argc < 2 || std::strcmp (argv[1], g) == 0; };
    if (want ("osc")) checkOscillators();
    if (want ("fx")) checkEffects();
    if (want ("engine")) checkEngine();
    if (want ("output")) checkOutput();
    std::printf ("%d failed\n", failures);
    return failures == 0 ? 0 : 1;
}
