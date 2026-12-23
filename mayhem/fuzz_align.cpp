// Fuzzes edlibAlign (all modes, tasks, k limits, additional equalities, full byte alphabet).
#include "edlib_input.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    EdlibInput in;
    if (!decodeInput(data, size, false, &in)) return -1;
    EdlibAlignResult r = edlibAlign(in.query, in.queryLength, in.target, in.targetLength, in.config);
    edlibFreeAlignResult(r);
    return 0;
}
