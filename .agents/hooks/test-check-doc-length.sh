#!/usr/bin/env bash
set -euo pipefail

agents_dir="$(cd "$(dirname "$0")/.." && pwd)"
project="$(mktemp -d)"
outside="$(mktemp -d)"
trap 'rm -rf "$project" "$outside"' EXIT
mkdir -p "$project/docs/arch" "$project/openspec/specs/sim"

run_hook() {
    local path="$1"
    local tool="${2:-write_file}"
    local err="${3:-}"
    jq -n \
        --arg project "$project" \
        --arg path "$path" \
        --arg tool "$tool" \
        --arg err "$err" \
        '{
            hookEventName: "PostToolUse",
            workspacePaths: [$project],
            cwd: $project,
            toolCall: {id: "t1", name: $tool, args: {Path: $path}}
        } + (if $err != "" then {error: $err} else {} end)' |
        (cd "$agents_dir" && bash ./hooks/check-doc-length.sh)
}

expect_overwrite() {
    local out
    out="$(run_hook "$1" "${2:-write_file}")"
    jq -e . >/dev/null <<<"$out" || { echo "FAIL: invalid JSON for $1: $out"; exit 1; }
    local reason
    reason="$(jq -r '.overwriteResult // empty' <<<"$out")"
    [[ -n "$reason" ]] || { echo "FAIL: expected overwriteResult for $1, got: $out"; exit 1; }
    if [[ -n "${3:-}" ]]; then
        [[ "$reason" == *"$3"* ]] || { echo "FAIL: expected '$3' in reason for $1: $reason"; exit 1; }
    fi
    [[ "$reason" == *"500"* && "$reason" == *"docs/"* && "$reason" == *"openspec/"* && "$reason" == *"reference"* ]] || {
        echo "FAIL: missing split guidance in reason for $1: $reason"
        exit 1
    }
}

expect_pass() {
    local out
    out="$(run_hook "$1" "${2:-write_file}" "${3:-}")"
    jq -e '. == {}' >/dev/null <<<"$out" || { echo "FAIL: expected {} for $1, got: $out"; exit 1; }
}

seq 500 >"$project/docs/arch/limit.md"
seq 501 >"$project/docs/arch/long.md"
{ seq 500; printf 'last'; } >"$project/openspec/specs/sim/spec.md"
seq 501 >"$project/main.cpp"
seq 501 >"$outside/artifact.md"

expect_pass "$project/docs/arch/limit.md"
expect_overwrite "$project/docs/arch/long.md" "write_file" "501"
expect_overwrite "$project/openspec/specs/sim/spec.md" "edit_file" "501"
expect_overwrite "docs/arch/long.md" "write_file" "501"
expect_pass "$project/main.cpp"
expect_pass "$outside/artifact.md"
expect_pass "$project/docs/arch/missing.md"
expect_pass "$project/docs/arch/long.md" "write_file" "write failed"

echo "OK"
