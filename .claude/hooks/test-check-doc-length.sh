#!/usr/bin/env bash
set -euo pipefail

hook="$(cd "$(dirname "$0")" && pwd)/check-doc-length.sh"
project="$(mktemp -d)"
outside="$(mktemp -d)"
trap 'rm -rf "$project" "$outside"' EXIT
mkdir -p "$project/docs/arch" "$project/openspec/specs/sim"

run() {
    jq -n --arg path "$1" '{tool_input: {file_path: $path}}' |
        CLAUDE_PROJECT_DIR="$project" bash "$hook"
}

expect_block() {
    [[ "$(run "$1" | jq -r .decision)" == "block" ]] || { echo "FAIL: expected block for $1"; exit 1; }
}

expect_pass() {
    [[ -z "$(run "$1")" ]] || { echo "FAIL: expected pass for $1"; exit 1; }
}

seq 500 >"$project/docs/arch/limit.md"
seq 501 >"$project/docs/arch/long.md"
{ seq 500; printf 'last'; } >"$project/openspec/specs/sim/spec.md"
seq 501 >"$project/main.cpp"
seq 501 >"$outside/memory.md"

expect_pass "$project/docs/arch/limit.md"
expect_block "$project/docs/arch/long.md"
expect_block "$project/openspec/specs/sim/spec.md"
expect_pass "$project/main.cpp"
expect_pass "$outside/memory.md"
expect_pass "$project/docs/arch/missing.md"

echo "OK"
