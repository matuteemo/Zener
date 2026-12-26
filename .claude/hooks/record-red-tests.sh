#!/usr/bin/env bash
set -euo pipefail

payload="$(cat)"
jq -e 'type == "object"' >/dev/null 2>&1 <<<"$payload" || exit 0

command="$(jq -r '.tool_input.command // empty | strings' <<<"$payload")"
[[ "$command" =~ (^|[^[:alnum:]_.-])ctest([[:space:]]|$) ]] || exit 0

project="${CLAUDE_PROJECT_DIR:-$(jq -r '.cwd // empty' <<<"$payload")}"
branch="$(git -C "$project" symbolic-ref --short HEAD 2>/dev/null)" || exit 0
git_dir="$(git -C "$project" rev-parse --path-format=absolute --git-common-dir)"
record="$git_dir/zener-tdd/$branch.txt"

red="$(jq -r '.. | strings' <<<"$payload" |
    sed -nE -e 's/^.*Test +#[0-9]+: +(.+[^ .]) +[ .]*\*\*\*Failed.*$/\1/p' \
        -e 's/^[[:space:]]*[0-9]+ - (.+) \(Failed\)([[:space:]].*)?$/\1/p')"
[[ -n "$red" ]] || exit 0

mkdir -p "$(dirname "$record")"
{
    if [[ -f "$record" ]]; then
        cat "$record"
    fi
    printf '%s\n' "$red"
} | LC_ALL=C sort -u >"$record.tmp"
mv "$record.tmp" "$record"
