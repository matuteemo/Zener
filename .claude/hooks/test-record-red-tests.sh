#!/usr/bin/env bash
set -euo pipefail

hook="$(cd "$(dirname "$0")" && pwd)/record-red-tests.sh"
project="$(mktemp -d)"
trap 'rm -rf "$project"' EXIT
git -C "$project" init -q -b feature/one
failures=0

ctest_output=' 1/7 Test  #1: Suite.Passes .....................   Passed    0.00 sec
 2/7 Test  #2: Suite.AssertionFails .............***Failed    0.01 sec
 3/7 Test  #3: Prefix/Param.Case/Big ............***Failed    0.01 sec
 4/7 Test  #4: Suite.Crashes ....................***Exception: SegFault  0.01 sec
 5/7 Test  #5: Suite.Hangs ......................***Timeout  1500.00 sec
 6/7 Test  #6: Suite.Missing ....................***Not Run   0.00 sec
 7/7 Test  #7: Suite.Aborts .....................Subprocess aborted***Exception:   0.10 sec'

after_success() {
    jq -n --arg command "$1" --arg output "$2" \
        '{hook_event_name: "PostToolUse", tool_name: "Bash", tool_input: {command: $command}, tool_response: {stdout: $output, stderr: ""}}' |
        CLAUDE_PROJECT_DIR="$project" bash "$hook"
}

after_failure() {
    jq -n --arg command "$1" --arg output "$2" \
        '{hook_event_name: "PostToolUseFailure", tool_name: "Bash", tool_input: {command: $command}, error: $output}' |
        CLAUDE_PROJECT_DIR="$project" bash "$hook"
}

recorded() {
    local file="$project/.git/zener-tdd/$(git -C "$project" symbolic-ref --short HEAD).txt"
    if [[ -f "$file" ]]; then
        cat "$file"
    fi
}

expect_recorded() {
    local name="$1" expected="$2" actual
    actual="$(recorded)"
    if [[ "$actual" != "$expected" ]]; then
        printf 'FAIL: %s\n  expected: %q\n  actual:   %q\n' "$name" "$expected" "$actual"
        failures=$((failures + 1))
    fi
    rm -rf "$project/.git/zener-tdd"
}

after_failure "ctest --preset headless" "$ctest_output"
expect_recorded "only assertion failures are red" $'Prefix/Param.Case/Big\nSuite.AssertionFails'

after_success "ctest --preset headless -R Suite" $' 1/1 Test  #2: Suite.AssertionFails ....***Failed    0.01 sec'
expect_recorded "output of a successful tool call is read" "Suite.AssertionFails"

after_failure "cd build && ctest --preset headless | grep -E 'Failed'" "$ctest_output"
expect_recorded "ctest inside a compound command is read" $'Prefix/Param.Case/Big\nSuite.AssertionFails'

after_failure "ctest --preset headless" "$ctest_output"
after_failure "ctest --preset headless" $' 1/1 Test  #9: Other.Fails ....***Failed    0.01 sec\n'"$ctest_output"
expect_recorded "runs accumulate without duplicates" $'Other.Fails\nPrefix/Param.Case/Big\nSuite.AssertionFails'

summary_only='The following tests FAILED:
	  2 - Suite.AssertionFails (Failed)
	  3 - Prefix/Param.Case/Big (Failed)
	  4 - Suite.Crashes (SEGFAULT)
	  5 - Suite.Hangs (Timeout)
	  6 - Suite.Missing (Not Run)
	  7 - Suite.Aborts (Subprocess aborted)
Errors while running CTest'
after_success "ctest --preset headless 2>&1 | tail -9" "$summary_only"
expect_recorded "a filtered summary records only assertion failures" $'Prefix/Param.Case/Big\nSuite.AssertionFails'

after_failure "ctest --preset headless" $' 8/8 Test  #8: Bytes/Param.Reads/4-byte object <01-00 00-00> ....***Failed    0.01 sec'
expect_recorded "a name with spaces is recorded whole" "Bytes/Param.Reads/4-byte object <01-00 00-00>"

after_success "ctest --preset headless | tail -1" $'\t  8 - Bytes/Param.Reads/4-byte object <01-00 00-00> (Failed)'
expect_recorded "a name with spaces is recorded whole from the summary" "Bytes/Param.Reads/4-byte object <01-00 00-00>"

labeled_summary='The following tests FAILED:
	  1 - Suite.OneLabel (Failed)                           ngspice
	  2 - Prefix/Param.TwoLabels/4-byte object <01-00 00-00> (Failed) ngspice timing
	  3 - Suite.LabeledCrash (SEGFAULT)                     ngspice'
after_success "ctest --preset headless | grep -E ' - '" "$labeled_summary"
expect_recorded "a labeled test is recorded from the summary without its labels" $'Prefix/Param.TwoLabels/4-byte object <01-00 00-00>\nSuite.OneLabel'

after_failure "cat LastTest.log" "$ctest_output"
expect_recorded "commands without ctest are ignored" ""

after_failure "ctest --preset headless" $' 1/1 Test  #1: Suite.Passes ....   Passed    0.00 sec'
expect_recorded "green runs record nothing" ""

after_failure "ctest --preset headless" "$ctest_output"
git -C "$project" symbolic-ref HEAD refs/heads/feature/two
actual_other="$(recorded)"
git -C "$project" symbolic-ref HEAD refs/heads/feature/one
if [[ -n "$actual_other" ]]; then
    printf 'FAIL: records are kept per branch\n  actual: %q\n' "$actual_other"
    failures=$((failures + 1))
fi
rm -rf "$project/.git/zener-tdd"

for payload in "" "not json" "{}"; do
    if ! printf '%s' "$payload" | CLAUDE_PROJECT_DIR="$project" bash "$hook" >/dev/null 2>&1; then
        printf 'FAIL: input %q must exit 0\n' "$payload"
        failures=$((failures + 1))
    fi
done
expect_recorded "unusable input records nothing" ""

if ((failures > 0)); then
    echo "$failures check(s) failed"
    exit 1
fi
echo "OK"
