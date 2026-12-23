// Fuzzes the alignment path (traceback / Hirschberg) and edlibAlignmentToCigar in both formats.
#include <stdlib.h>
#include "edlib_input.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    EdlibInput in;
    if (!decodeInput(data, size, true, &in)) return -1;
    EdlibAlignResult r = edlibAlign(in.query, in.queryLength, in.target, in.targetLength, in.config);
    if (r.status == EDLIB_STATUS_OK && r.alignment != NULL) {
        char* std = edlibAlignmentToCigar(r.alignment, r.alignmentLength, EDLIB_CIGAR_STANDARD);
        char* ext = edlibAlignmentToCigar(r.alignment, r.alignmentLength, EDLIB_CIGAR_EXTENDED);
        free(std);
        free(ext);
    }
    edlibFreeAlignResult(r);
    return 0;
}
