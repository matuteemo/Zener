#!/usr/bin/env bash
set -euo pipefail

hook="$(cd "$(dirname "$0")" && pwd)/review-test-rules.sh"
project="$(mktemp -d)"
outside="$(mktemp -d)"
trap 'rm -rf "$project" "$outside"' EXIT
git -C "$project" init -q
mkdir -p "$project/modules/calc/tests" "$project/modules/calc/src" "$project/tests/smoke" "$project/docs"
calls="$project/reviewer-calls.txt"
reviewer="$outside/reviewer.sh"
failures=0

cat >"$reviewer" <<'EOF'
#!/usr/bin/env bash
printf 'guard=%s cwd=%s prompt=%s\n' "${ZENER_HOOK_REVIEW:-unset}" "$PWD" "$1" >>"$REVIEWER_CALLS"
printf '%s' "$REVIEWER_OUTPUT"
EOF
chmod +x "$reviewer"

verdict() {
    jq -cn --argjson ok "$1" --arg reason "$2" '{status: "SUCCESS", structured_output: {ok: $ok, reason: $reason}}'
}

after_write() {
    local path="$1" key="${3:-Path}"
    jq -n --arg path "$path" --arg key "$key" --arg root "$project" \
        '{hookEventName: "PostToolUse", toolCall: {name: "write_file", args: {($key): $path}}, error: "", cwd: $root, workspacePaths: [$root]}' |
        REVIEWER_CALLS="$calls" REVIEWER_OUTPUT="$2" ZENER_REVIEW_COMMAND="$reviewer" bash "$hook"
}

fail() {
    printf 'FAIL: %s\n  %s\n' "$1" "$2"
    failures=$((failures + 1))
}

expect() {
    local name="$1" called="$2" fragment="$3" output="$4" actual_called="no"
    [[ -s "$calls" ]] && actual_called="yes"
    [[ "$actual_called" == "$called" ]] || fail "$name" "reviewer called: expected $called, got $actual_called"
    if [[ -z "$fragment" ]]; then
        [[ "$output" == "{}" ]] || fail "$name" "expected {}, got $output"
    else
        local result
        result="$(jq -r '.overwriteResult // empty' <<<"$output" 2>/dev/null || true)"
        [[ "$(jq -c 'keys' <<<"$output" 2>/dev/null)" == '["overwriteResult"]' ]] || fail "$name" "expected only overwriteResult, got $output"
        [[ "$result" == *"$fragment"* ]] || fail "$name" "overwriteResult lacks '$fragment': $result"
    fi
    rm -f "$calls"
}

test_file="$project/modules/calc/tests/AddTests.cpp"

expect "a source file outside tests is not reviewed" no "" \
    "$(after_write "$project/modules/calc/src/Add.cpp" "$(verdict false bad)")"

expect "a document is not reviewed" no "" \
    "$(after_write "$project/docs/readme.md" "$(verdict false bad)")"

expect "a test file outside the project is not reviewed" no "" \
    "$(after_write "$outside/tests/AddTests.cpp" "$(verdict false bad)")"

expect "a test that follows the rules passes" yes "" \
    "$(after_write "$test_file" "$(verdict true fine)")"

expect "violations replace the tool result" yes "Suite_Name breaks section 2" \
    "$(after_write "$test_file" "$(verdict false "Suite_Name breaks section 2")")"

expect "the result names the hook and says the file was written" yes "[review-test-rules]" \
    "$(after_write "$project/tests/smoke/SmokeTests.cpp" "$(verdict false "bad")")"

expect "the TargetFile argument is reviewed too" yes "bad" \
    "$(after_write "$test_file" "$(verdict false bad)" TargetFile)"

after_write "$test_file" "$(verdict true fine)" >/dev/null
call="$(cat "$calls" 2>/dev/null || true)"
[[ "$call" == *"guard=1 "* ]] || fail "the reviewer runs with the recursion guard set" "$call"
[[ "$call" == *"cwd=$project "* ]] || fail "the reviewer runs at the project root" "$call"
[[ "$call" == *".claude/hooks/review-test-rules.md"* ]] || fail "the reviewer follows the shared instructions" "$call"
[[ "$call" == *"$test_file"* ]] || fail "the reviewer receives the written path" "$call"
rm -f "$calls"

expect "a broken reviewer fails open" yes "" \
    "$(after_write "$test_file" "not json")"

expect "a nested review does not review again" no "" \
    "$(ZENER_HOOK_REVIEW=1 after_write "$test_file" "$(verdict false bad)")"

for payload in "" "not json" "{}"; do
    output="$(printf '%s' "$payload" | ZENER_REVIEW_COMMAND="$reviewer" REVIEWER_CALLS="$calls" bash "$hook" 2>&1)" ||
        fail "input '$payload' must exit 0" "$output"
    expect "unusable input '$payload' prints {}" no "" "$output"
done

if ((failures > 0)); then
    echo "$failures check(s) failed"
    exit 1
fi
echo "OK"
