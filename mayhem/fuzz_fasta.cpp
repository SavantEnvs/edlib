// Fuzzes the aligner app's FASTA reader (the real readFastaSequences from apps/aligner/aligner.cpp,
// compiled into this TU with its main renamed), then aligns the parsed sequences with edlibAlign.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <string>
#define main aligner_main
#include "../apps/aligner/aligner.cpp"
#undef main

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    const char* dir = getenv("TMPDIR");
    std::string path = std::string(dir && *dir ? dir : "/tmp") + "/fuzz_fasta.XXXXXX";
    int fd = mkstemp(&path[0]);
    if (fd < 0) abort();
    size_t off = 0;
    while (off < size) {
        ssize_t w = write(fd, data + off, size - off);
        if (w <= 0) abort();
        off += static_cast<size_t>(w);
    }
    close(fd);
    vector< vector<char> > seqs;
    int rc = readFastaSequences(path.c_str(), &seqs);
    unlink(path.c_str());
    if (rc != 0) abort();  // the file was just created; failing to open it is an environment bug
    if (seqs.size() >= 2 && seqs[0].size() < 512 && seqs[1].size() < 512) {
        EdlibAlignResult r = edlibAlign(seqs[0].data(), static_cast<int>(seqs[0].size()),
                                        seqs[1].data(), static_cast<int>(seqs[1].size()),
                                        edlibNewAlignConfig(-1, EDLIB_MODE_HW, EDLIB_TASK_PATH, NULL, 0));
        edlibFreeAlignResult(r);
    }
    return 0;
}
