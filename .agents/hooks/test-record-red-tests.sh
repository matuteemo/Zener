#!/usr/bin/env bash
set -euo pipefail

hook="$(cd "$(dirname "$0")" && pwd)/record-red-tests.sh"
project="$(mktemp -d)"
trap 'rm -rf "$project"' EXIT
git -C "$project" init -q -b feature/one
log_dir="$project/build/headless/Testing/Temporary"
mkdir -p "$log_dir"
failures=0

entry() {
    printf '%s/4 Testing: %s\n%s/4 Test: %s\nOutput:\n----------\n%s\n<end of output>\n----------\n%s\n"%s" end time: now\n----------\n\n' \
        "$1" "$2" "$1" "$2" "$3" "$4" "$2"
}

write_log() {
    {
        printf 'Start testing: now\n----------\n'
        entry 1 Suite.AssertionFails '[ RUN      ] Suite.AssertionFails
x.cpp:9: Failure
[  FAILED  ] Suite.AssertionFails (0 ms)' 'Test Failed.'
        entry 2 Suite.Crashes '[ RUN      ] Suite.Crashes' 'Test Failed.'
        entry 3 Suite.Passes '[       OK ] Suite.Passes (0 ms)' 'Test Passed.'
        entry 4 Suite.Missing '' 'Test Passed.'
        printf 'End testing: now\n'
    } >"$log_dir/LastTest.log"
}

after_command() {
    jq -n --arg command "$1" --arg cwd "$2" --arg root "$project" \
        '{hookEventName: "PostToolUse", toolCall: {name: "run_command", args: {CommandLine: $command}}, error: "", cwd: $cwd, workspacePaths: [$root]}' |
        bash "$hook"
}

recorded() {
    local file="$project/.git/zener-tdd/feature/one.txt"
    if [[ -f "$file" ]]; then
        cat "$file"
    fi
}

expect_recorded() {
    local name="$1" expected="$2" output="$3" actual
    actual="$(recorded)"
    if [[ "$actual" != "$expected" ]]; then
        printf 'FAIL: %s\n  expected: %q\n  actual:   %q\n' "$name" "$expected" "$actual"
        failures=$((failures + 1))
    fi
    if [[ "$output" != "{}" ]]; then
        printf 'FAIL: %s\n  the hook must print {} but printed %q\n' "$name" "$output"
        failures=$((failures + 1))
    fi
    rm -rf "$project/.git/zener-tdd"
    write_log
}

write_log

expect_recorded "a preset run records only assertion failures" "Suite.AssertionFails" \
    "$(after_command "ctest --preset headless" "$project")"

expect_recorded "a test directory relative to the working directory is read" "Suite.AssertionFails" \
    "$(after_command "ctest --test-dir headless -R Suite" "$project/build")"

expect_recorded "ctest inside a compound command is read" "Suite.AssertionFails" \
    "$(after_command "cd $project && ctest --preset headless | tail -3" "$project/modules")"

after_command "ctest --preset headless" "$project" >/dev/null
expect_recorded "runs accumulate without duplicates" "Suite.AssertionFails" \
    "$(after_command "ctest --preset headless" "$project")"

entry 5 'Bytes/Param.Reads/4-byte object <01-00 00-00>' '[  FAILED  ] Bytes/Param.Reads/0' 'Test Failed.' >"$log_dir/LastTest.log"
expect_recorded "a name with spaces is recorded whole" "Bytes/Param.Reads/4-byte object <01-00 00-00>" \
    "$(after_command "ctest --preset headless" "$project")"

touch -d '-10 minutes' "$log_dir/LastTest.log"
expect_recorded "a stale log records nothing" "" \
    "$(after_command "ctest --preset headless" "$project")"

expect_recorded "commands without ctest are ignored" "" \
    "$(after_command "cat build/headless/Testing/Temporary/LastTest.log" "$project")"

expect_recorded "a missing log records nothing" "" \
    "$(after_command "ctest --preset release" "$project")"

for payload in "" "not json" "{}"; do
    output="$(printf '%s' "$payload" | bash "$hook" 2>&1)" || {
        printf 'FAIL: input %q must exit 0\n' "$payload"
        failures=$((failures + 1))
    }
    expect_recorded "unusable input $(printf '%q' "$payload") records nothing" "" "$output"
done

if ((failures > 0)); then
    echo "$failures check(s) failed"
    exit 1
fi
echo "OK"
