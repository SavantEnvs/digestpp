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

# Upstream's own suites, built by mayhem/build.sh (normal flags) into build/tests/:
#  - test_vectors: known-answer tests; prints "<name>: <ok>/<total> OK" (or a mismatch) per algorithm
#  - digestpp_test: API self-test; prints "Example-test completed with N errors." and the same for
#    the self-test
T="$SRC/mayhem/build/tests"
for b in test_vectors digestpp_test ct_mix; do
  [ -x "$T/$b" ] || { echo "missing $T/$b — mayhem/build.sh should have built it" >&2; emit_ctrf digestpp 0 1 0; exit 1; }
done

passed=0; failed=0

out=$(cd "$SRC/test" && "$T/test_vectors" 2>&1); rc=$?
echo "$out" | tail -n 15
while read -r name ok rest; do
  # lines look like: "sha256: 12/12 OK"
  [[ "$ok" =~ ^([0-9]+)/([0-9]+)$ ]] || continue
  if [ "${BASH_REMATCH[1]}" = "${BASH_REMATCH[2]}" ] && [ "$rest" = "OK" ] && [ "${BASH_REMATCH[2]}" -gt 0 ]; then
    passed=$((passed+1))
  else
    failed=$((failed+1)); echo "FAIL vectors: $name $ok $rest" >&2
  fi
done <<< "$out"
# the vector file runner must have produced results and exited cleanly
if [ "$rc" -ne 0 ] || [ "$passed" -lt 50 ]; then failed=$((failed+1)); echo "FAIL test_vectors rc=$rc passed=$passed" >&2; fi

out=$("$T/digestpp_test" 2>&1); rc=$?
echo "$out" | tail -n 5
for what in "Example-test" "Self-test"; do
  if echo "$out" | grep -q "^$what completed with 0 errors\.$"; then passed=$((passed+1)); else failed=$((failed+1)); echo "FAIL $what" >&2; fi
done
[ "$rc" -eq 0 ] || { failed=$((failed+1)); echo "FAIL digestpp_test rc=$rc" >&2; }

# ct_mix: upstream's ctest test; rc==0 is one pass
out=$("$T/ct_mix" 2>&1); rc=$?
echo "$out" | tail -n 5
if [ "$rc" -eq 0 ]; then passed=$((passed+1)); else failed=$((failed+1)); echo "FAIL ct_mix rc=$rc" >&2; fi

emit_ctrf "digestpp-test-vectors" "$passed" "$failed" 0
