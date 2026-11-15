#include "ghidra_types.h"
int clampi(int v, int lo, int hi) {
    return v < lo ? lo : v > hi ? hi : v;
}
