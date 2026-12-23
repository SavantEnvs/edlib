// Shared input decoding for the edlib API harnesses.
//
// Layout (every byte string is valid; nothing is repaired or rejected):
//   data[0]  mode  (% 3)           NW / HW / SHW
//   data[1]  task  (% 3)           DISTANCE / LOC / PATH   (fuzz_cigar forces PATH)
//   data[2]  k     (bit 7 set -> -1 = unbounded, else the low 6 bits)
//   data[3]  number of additionalEqualities pairs (% 5), then 2 bytes per pair
//   data[..] one byte: query length = byte % (remaining + 1); the rest is the target
// Sequences use all 256 byte values (edlib's alphabet), including the 256-letter case of upstream
// fix ec2310e. The total size is truncated to kMaxSize bytes so one input stays fast.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <vector>
#include "edlib.h"

struct EdlibInput {
    EdlibAlignConfig config;
    std::vector<EdlibEqualityPair> equalities;
    const char* query;
    int queryLength;
    const char* target;
    int targetLength;
};

static const size_t kMaxSize = 2048;

static bool decodeInput(const uint8_t* data, size_t size, bool forcePath, EdlibInput* in) {
    if (size > kMaxSize) size = kMaxSize;
    if (size < 5) return false;  // not enough bytes for the header (a harness format need, not edlib's)
    EdlibAlignMode mode = static_cast<EdlibAlignMode>(data[0] % 3);
    EdlibAlignTask task = forcePath ? EDLIB_TASK_PATH : static_cast<EdlibAlignTask>(data[1] % 3);
    int k = (data[2] & 0x80) ? -1 : (data[2] & 0x3f);
    size_t numPairs = data[3] % 5;
    size_t pos = 4;
    if (size < pos + 2 * numPairs + 1) return false;
    in->equalities.clear();
    for (size_t i = 0; i < numPairs; i++) {
        EdlibEqualityPair p;
        p.first = static_cast<char>(data[pos]);
        p.second = static_cast<char>(data[pos + 1]);
        in->equalities.push_back(p);
        pos += 2;
    }
    size_t rest = size - pos - 1;
    size_t qlen = data[pos] % (rest + 1);
    pos++;
    in->query = reinterpret_cast<const char*>(data + pos);
    in->queryLength = static_cast<int>(qlen);
    in->target = reinterpret_cast<const char*>(data + pos + qlen);
    in->targetLength = static_cast<int>(rest - qlen);
    in->config = edlibNewAlignConfig(k, mode, task,
                                     in->equalities.empty() ? NULL : in->equalities.data(),
                                     static_cast<int>(in->equalities.size()));
    return true;
}
