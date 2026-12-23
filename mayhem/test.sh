#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

B="$SRC/mayhem/test-bin"
[ -x "$B/runTests" ] && [ -x "$B/edlib-aligner" ] || { echo "test binaries missing: build.sh must produce them" >&2; exit 2; }

passed=0; failed=0
check() {  # check <name> <expected> <actual>
  if [ "$2" == "$3" ]; then passed=$((passed+1)); echo "ok   $1"; else failed=$((failed+1)); echo "FAIL $1: expected '$2' got '$3'"; fi
}

# upstream's own suite: randomized vs. a naive DP, plus specific tests. Count its OK/FAIL lines.
out=$("$B/runTests" 20 2>&1); rc=$?
oks=$(printf '%s' "$out" | grep -c $'\x1B\\[32mOK')
fails=$(printf '%s' "$out" | grep -c $'\x1B\\[31mFAIL')
check "runTests exit code" 0 "$rc"
check "runTests specific tests passed" "yes" "$(printf '%s' "$out" | grep -q 'All specific tests passed!' && echo yes || echo no)"
check "runTests reports no FAIL" 0 "$fails"
[ "$oks" -ge 8 ] && check "runTests reports >=8 OK lines" ok ok || check "runTests reports >=8 OK lines" ok "only $oks"

# known-answer: the shipped aligner app on its shipped FASTA files (scores + extended CIGARs).
cd "$SRC/apps/aligner/test_data"
aln() { "$B/edlib-aligner" -m "$1" -p -f "$2" query.fasta target.fasta 2>&1 | grep -A1 -E 'score|Cigar' | tr '\n' ' '; }
check "NW score+CIGAR" "Query #0 (110 residues): score = 17 Cigar: 7=1X1=3D10=1I28=1X12=3I2=1I10=2D9=1I6=1I1=1D11=1I3=1D " "$(aln NW CIG_EXT)"
check "HW score+CIGAR" "Query #0 (110 residues): score = 16 Cigar: 7=1X1=3D10=1I28=1X12=3I2=1I10=2D9=1I6=1I1=1D11=1I3= " "$(aln HW CIG_EXT)"
check "SHW standard CIGAR" "Query #0 (110 residues): score = 16 Cigar: 9M3D10M1I41M3I2M1I10M2D9M1I6M1I1M1D11M1I3M " "$(aln SHW CIG_STD)"
cd "$SRC"
emit_ctrf "edlib-runTests" "$passed" "$failed" 0
