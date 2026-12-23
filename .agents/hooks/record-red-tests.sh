#!/usr/bin/env bash
set -euo pipefail

freshness_seconds=120

done_recording() {
    printf '{}\n'
    exit 0
}

payload="$(cat)"
jq -e 'type == "object"' >/dev/null 2>&1 <<<"$payload" || done_recording

command="$(jq -r '.toolCall.args.CommandLine // empty | strings' <<<"$payload")"
[[ "$command" =~ (^|[^[:alnum:]_.-])ctest([[:space:]]|$) ]] || done_recording

cwd="$(jq -r '.cwd // empty | strings' <<<"$payload")"
workspace="$(jq -r '.workspacePaths[0] // empty | strings' <<<"$payload")"
root="$(git -C "${workspace:-$cwd}" rev-parse --show-toplevel 2>/dev/null)" || done_recording
cwd="${cwd:-$root}"

if [[ "$command" =~ --test-dir[[:space:]=]+([^[:space:]\;\|\&]+) ]]; then
    test_dir="${BASH_REMATCH[1]}"
    [[ "$test_dir" == /* ]] || test_dir="$cwd/$test_dir"
elif [[ "$command" =~ --preset[[:space:]=]+([^[:space:]\;\|\&]+) ]]; then
    test_dir="$root/build/${BASH_REMATCH[1]}"
else
    test_dir="$cwd"
fi

log="$test_dir/Testing/Temporary/LastTest.log"
[[ -f "$log" ]] || done_recording
(($(date +%s) - $(stat -c %Y "$log") <= freshness_seconds)) || done_recording

red="$(awk '
    /^[0-9]+\/[0-9]+ Test: / { name = $0; sub(/^[0-9]+\/[0-9]+ Test: /, "", name); failed = 0; assertion = 0; next }
    /\[  FAILED  \]/ { assertion = 1 }
    /^Test Failed\./ { failed = 1 }
    / end time: / { if (name != "" && failed && assertion) print name; name = "" }
' "$log")"
[[ -n "$red" ]] || done_recording

branch="$(git -C "$root" symbolic-ref --short HEAD 2>/dev/null)" || done_recording
git_dir="$(git -C "$root" rev-parse --path-format=absolute --git-common-dir)"
record="$git_dir/zener-tdd/$branch.txt"
mkdir -p "$(dirname "$record")"
{
    if [[ -f "$record" ]]; then
        cat "$record"
    fi
    printf '%s\n' "$red"
} | LC_ALL=C sort -u >"$record.tmp"
mv "$record.tmp" "$record"
done_recording
