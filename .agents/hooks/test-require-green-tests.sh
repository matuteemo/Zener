#!/usr/bin/env bash
set -euo pipefail

hooks="$(cd "$(dirname "$0")" && pwd)"
gate="$hooks/../../.claude/hooks/require-green-tests.py"
project="$(mktemp -d)"
trap 'rm -rf "$project"' EXIT
failures=0

passing_suite="touch '$project/.green-ran'"

git_in() {
    git -C "$project" "$@"
}

create_repository() {
    git_in init -q -b feature/one
    git_in config user.email tests@example.invalid
    git_in config user.name tests
    git_in config commit.gpgsign false
    mkdir -p "$project/modules/calc/src" "$project/modules/calc/tests"
    printf 'int add(int a, int b) { return a + b; }\n' >"$project/modules/calc/src/Add.cpp"
    printf '#include <gtest/gtest.h>\n\nTEST(AddTests, OldBehaviour)\n{\n}\n' >"$project/modules/calc/tests/AddTests.cpp"
    git_in add -A
    git_in commit -qm init
}

reset_repository() {
    git_in reset -q --hard
    git_in clean -qfdx
    rm -rf "$project/.git/zener-tdd"
}

change_production() {
    printf 'int sub(int a, int b) { return a - b; }\n' >>"$project/modules/calc/src/Add.cpp"
}

add_new_test() {
    printf '\nTEST(AddTests, NewBehaviour)\n{\n}\n' >>"$project/modules/calc/tests/AddTests.cpp"
}

record_red() {
    mkdir -p "$project/.git/zener-tdd/feature"
    printf '%s\n' "$1" >>"$project/.git/zener-tdd/feature/one.txt"
}

run_gate() {
    jq -n --arg tool "$1" --arg command "$2" --arg cwd "$3" --arg root "$project" \
        '{hookEventName: "PreToolUse", toolCall: {name: $tool, args: {CommandLine: $command}}, cwd: $cwd, workspacePaths: [$root]}' |
        env -u CLAUDE_PROJECT_DIR ZENER_GREEN_COMMAND="$passing_suite" python3 "$gate"
}

fail() {
    printf 'FAIL: %s\n  %s\n' "$1" "$2"
    failures=$((failures + 1))
}

expect_allow() {
    local name="$1" suite_ran="$2" output="$3" ran="no"
    [[ -z "$output" ]] || fail "$name" "an allowed call must print nothing, got $output"
    [[ -f "$project/.green-ran" ]] && ran="yes"
    [[ "$ran" == "$suite_ran" ]] || fail "$name" "suite ran: expected $suite_ran, got $ran"
    reset_repository
}

expect_deny() {
    local name="$1" fragment="$2" output="$3"
    [[ "$(jq -c 'keys' <<<"$output" 2>/dev/null)" == '["decision","reason"]' ]] ||
        fail "$name" "expected exactly decision and reason, got $output"
    [[ "$(jq -r '.decision' <<<"$output" 2>/dev/null)" == "deny" ]] || fail "$name" "expected deny, got $output"
    [[ "$(jq -r '.reason' <<<"$output" 2>/dev/null)" == *"$fragment"* ]] || fail "$name" "reason lacks '$fragment': $output"
    reset_repository
}

create_repository

expect_allow "a command other than git commit prints nothing" no \
    "$(run_gate run_command "git status" "$project")"

change_production
git_in add -A
expect_allow "another tool is ignored" no \
    "$(run_gate write_file 'git commit -m "Add sub"' "$project")"

change_production
git_in add -A
expect_deny "production code without tests is denied in the agy format" "atomic" \
    "$(run_gate run_command 'git commit -m "Add sub"' "$project")"

change_production
add_new_test
git_in add -A
printf 'int mul(int, int);\n' >"$project/modules/calc/src/Mul.cpp"
expect_deny "paths are relative to the repository root when the agent works in a subdirectory" \
    "modules/calc/src/Mul.cpp" \
    "$(run_gate run_command 'git commit -m "Add sub"' "$project/modules/calc")"

change_production
add_new_test
git_in add -A
record_red AddTests.NewBehaviour
expect_allow "a new test seen red with a green suite is allowed" yes \
    "$(run_gate run_command 'git commit -m "Add sub"' "$project/modules")"

if ((failures > 0)); then
    echo "$failures check(s) failed"
    exit 1
fi
echo "OK"
