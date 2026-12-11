#!/usr/bin/env bash
set -euo pipefail

instructions=".claude/hooks/review-test-rules.md"
verdict_schema='{"type":"object","properties":{"ok":{"type":"boolean"},"reason":{"type":"string"}},"required":["ok","reason"],"additionalProperties":false}'

keep_result() {
    printf '{}\n'
    exit 0
}

[[ -z "${ZENER_HOOK_REVIEW:-}" ]] || keep_result

payload="$(cat)"
jq -e 'type == "object"' >/dev/null 2>&1 <<<"$payload" || keep_result

file="$(jq -r '.toolCall.args.Path // .toolCall.args.TargetFile // empty | strings' <<<"$payload")"
[[ -n "$file" ]] || keep_result

cwd="$(jq -r '.cwd // empty | strings' <<<"$payload")"
workspace="$(jq -r '.workspacePaths[0] // empty | strings' <<<"$payload")"
root="$(git -C "${workspace:-$cwd}" rev-parse --show-toplevel 2>/dev/null)" || keep_result
[[ "$file" == /* ]] || file="${cwd:-$root}/$file"
file="$(realpath -m "$file")"

[[ "$file" == "$root"/* ]] || keep_result
relative="${file#"$root"/}"
[[ "$relative" == *.cpp ]] || keep_result
[[ "$relative" == tests/* || ("$relative" == modules/* && "$relative" == */tests/*) ]] || keep_result

hook_input="$(jq -c --arg file "$file" '
    if .toolCall.name == "edit_file"
    then {tool_name: "Edit", tool_input: {file_path: $file, new_string: (.toolCall.args.Replacement // "")}}
    else {tool_name: "Write", tool_input: {file_path: $file}}
    end' <<<"$payload")"
prompt="Follow $instructions exactly. Hook input: $hook_input"

cd "$root"
if [[ -n "${ZENER_REVIEW_COMMAND:-}" ]]; then
    review="$(ZENER_HOOK_REVIEW=1 "$ZENER_REVIEW_COMMAND" "$prompt" 2>/dev/null)" || keep_result
else
    review="$(ZENER_HOOK_REVIEW=1 agy --sandbox --mode plan --output-format json \
        --json-schema "$verdict_schema" --print-timeout 240s -p "$prompt" 2>/dev/null)" || keep_result
fi

ok="$(jq -r '.structured_output.ok | tostring' <<<"$review" 2>/dev/null)" || keep_result
[[ "$ok" == "false" ]] || keep_result
reason="$(jq -r '.structured_output.reason // empty | strings' <<<"$review")"

jq -n --arg result "ERROR [review-test-rules]: $relative was written, but it breaks docs/build/2026-12-08_build_test-rules.md. Fix it now. $reason" \
    '{overwriteResult: $result}'
