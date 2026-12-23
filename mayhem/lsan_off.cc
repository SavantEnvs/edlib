// Leak detection is off by default for every fuzz target (leaks are not the bug class we fuzz for).
extern "C" int __lsan_is_turned_off() { return 1; }
