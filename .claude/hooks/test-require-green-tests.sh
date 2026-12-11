#!/usr/bin/env bash
set -euo pipefail

hooks="$(cd "$(dirname "$0")" && pwd)"
gate="$hooks/require-green-tests.py"
recorder="$hooks/record-red-tests.sh"
project="$(mktemp -d)"
trap 'rm -rf "$project"' EXIT
failures=0

passing_suite="touch '$project/.green-ran'"
failing_suite="touch '$project/.green-ran'; printf ' 1/1 Test  #1: AddTests.NewBehaviour ....***Failed    0.00 sec\n'; exit 8"

git_in() {
    git -C "$project" "$@"
}

create_repository() {
    git_in init -q -b feature/one
    git_in config user.email tests@example.invalid
    git_in config user.name tests
    git_in config commit.gpgsign false
    mkdir -p "$project/modules/calc/src" "$project/modules/calc/tests" "$project/docs"
    printf 'int add(int a, int b) { return a + b; }\n' >"$project/modules/calc/src/Add.cpp"
    printf '#include <gtest/gtest.h>\n\nTEST(AddTests, OldBehaviour)\n{\n}\n' >"$project/modules/calc/tests/AddTests.cpp"
    printf 'docs\n' >"$project/docs/readme.md"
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

add_test() {
    printf '\n%s(%s, %s)\n{\n}\n' "$1" "$2" "$3" >>"$project/modules/calc/tests/AddTests.cpp"
}

record_red() {
    jq -n --arg output " 1/1 Test  #1: $1 ....***Failed    0.00 sec" \
        '{hook_event_name: "PostToolUseFailure", tool_name: "Bash", tool_input: {command: "ctest --preset headless"}, error: $output}' |
        CLAUDE_PROJECT_DIR="$project" bash "$recorder"
}

run_gate() {
    jq -n --arg command "$1" '{hook_event_name: "PreToolUse", tool_name: "Bash", tool_input: {command: $command}}' |
        CLAUDE_PROJECT_DIR="$project" ZENER_GREEN_COMMAND="$2" python3 "$gate"
}

fail() {
    printf 'FAIL: %s\n  %s\n' "$1" "$2"
    failures=$((failures + 1))
}

expect() {
    local name="$1" expected="$2" suite_ran="$3" fragment="$4" output="$5" decision reason
    decision="$(jq -r '.hookSpecificOutput.permissionDecision // empty' <<<"$output" 2>/dev/null || true)"
    reason="$(jq -r '.hookSpecificOutput.permissionDecisionReason // empty' <<<"$output" 2>/dev/null || true)"
    [[ -n "$decision" ]] || decision="allow"
    [[ "$decision" == "$expected" ]] || fail "$name" "expected $expected, got $decision: $reason"
    [[ -z "$fragment" || "$reason" == *"$fragment"* ]] || fail "$name" "reason lacks '$fragment': $reason"
    local ran="no"
    [[ -f "$project/.green-ran" ]] && ran="yes"
    [[ "$ran" == "$suite_ran" ]] || fail "$name" "suite ran: expected $suite_ran, got $ran"
    reset_repository
}

create_repository

expect "a command other than git commit is allowed without running the suite" allow no "" \
    "$(run_gate "git status" "$passing_suite")"

printf 'more docs\n' >>"$project/docs/readme.md"
git_in add docs/readme.md
change_production
expect "a commit without code is allowed without running the suite, even with unstaged code" allow no "" \
    "$(run_gate 'git commit -m "Update docs"' "$passing_suite")"

change_production
git_in add -A
expect "production code without tests is denied as not atomic" deny no "atomic" \
    "$(run_gate 'git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
printf 'int later();\n' >>"$project/modules/calc/src/Add.cpp"
expect "an unstaged change to staged code is denied" deny no "unstaged" \
    "$(run_gate 'git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
printf 'int mul(int, int);\n' >"$project/modules/calc/src/Mul.cpp"
expect "an untracked code file is denied" deny no "Mul.cpp" \
    "$(run_gate 'git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
record_red AddTests.NewBehaviour
expect "a failing suite is denied and names the failing test" deny yes "AddTests.NewBehaviour" \
    "$(run_gate 'git commit -m "Add sub"' "$failing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
expect "a new test never seen red is denied before running the suite" deny no "AddTests.NewBehaviour" \
    "$(run_gate 'git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST_F AddTests NewBehaviour
git_in add -A
record_red AddTests.NewBehaviour
expect "a new test seen red with a green suite is allowed" allow yes "" \
    "$(run_gate 'git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST_P AddParamTests Sums
git_in add -A
record_red Calc/AddParamTests.Sums/Big
expect "a parameterized test matches its recorded instances" allow yes "" \
    "$(run_gate 'git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
record_red AddTests.NewBehaviour
expect "commit -a takes the tracked changes it will commit" allow yes "" \
    "$(run_gate 'git commit -am "Add sub"' "$passing_suite")"

change_production
expect "commit -a with production code only is denied as not atomic" deny no "atomic" \
    "$(run_gate 'git commit -a -m "Add sub"' "$passing_suite")"

change_production
expect "a commit naming paths is checked against those paths" deny no "atomic" \
    "$(run_gate 'git commit -m "Add sub with spaces" modules/calc/src/Add.cpp' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
record_red AddTests.NewBehaviour
expect "a commit chained after another command is denied" deny no "separate" \
    "$(run_gate 'git add -A && git commit -m "Add sub"' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
record_red AddTests.NewBehaviour
expect "a commit after cd is checked normally" allow yes "" \
    "$(run_gate "cd '$project' && git commit -m 'Add sub'" "$passing_suite")"

heredoc_file_commit=$'git commit -q -F - <<\'EOF\'\nAdd sub\n\nBody with "double quotes", it\'s an apostrophe and a $dollar.\nEOF'
heredoc_substitution_commit=$'git commit -m "$(cat <<\'EOF\'\nAdd sub\n\nMatches the "Test Failed. line, it\'s an apostrophe.\nEOF\n)"'

change_production
git_in add -A
expect "a heredoc commit message is parsed, so production code without tests is denied as not atomic" deny no "atomic" \
    "$(run_gate "$heredoc_file_commit" "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
record_red AddTests.NewBehaviour
expect "a commit message from a heredoc on stdin is checked normally" allow yes "" \
    "$(run_gate "$heredoc_file_commit" "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
record_red AddTests.NewBehaviour
expect "a command substitution heredoc message with double quotes is checked normally" allow yes "" \
    "$(run_gate "$heredoc_substitution_commit" "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
expect "a heredoc commit message does not skip the never-red check" deny no "AddTests.NewBehaviour" \
    "$(run_gate "$heredoc_file_commit" "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
record_red AddTests.NewBehaviour
expect "a heredoc commit chained after another command is denied as chained, not as unparsable" deny no "separate" \
    "$(run_gate "git add -A && $heredoc_file_commit" "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
record_red AddTests.NewBehaviour
expect "a tab-indented heredoc with a dash and an unquoted delimiter is stripped too" allow yes "" \
    "$(run_gate $'git commit -F - <<-END\n\tAdd sub\n\tit\'s "quoted"\n\tEND' "$passing_suite")"

change_production
add_test TEST AddTests NewBehaviour
git_in add -A
expect "text inside a heredoc body that looks like git commit is not a commit" allow no "" \
    "$(run_gate $'cat <<\'EOF\' > notes.txt\ngit commit -m "never run"\nEOF' "$passing_suite")"

for payload in "" "not json" "{}"; do
    output="$(printf '%s' "$payload" | CLAUDE_PROJECT_DIR="$project" python3 "$gate" 2>&1)" ||
        fail "input '$payload' must exit 0" "$output"
done

if ((failures > 0)); then
    echo "$failures check(s) failed"
    exit 1
fi
echo "OK"
