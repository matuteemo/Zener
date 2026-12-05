#!/usr/bin/env bash
set -euo pipefail

max_lines=500
payload="$(cat)"
if [[ -z "${payload//[[:space:]]/}" ]] || ! jq -e . >/dev/null 2>&1 <<<"$payload"; then
    printf '{}\n'
    exit 0
fi

tool_error="$(jq -r '.error // empty' <<<"$payload")"
if [[ -n "$tool_error" ]]; then
    printf '{}\n'
    exit 0
fi

default_root="$(cd "$(dirname "$0")/../.." && pwd)"
raw_root="$(jq -r '.workspacePaths[0] // .cwd // empty' <<<"$payload")"
project_dir="$(realpath -m "${raw_root:-$default_root}")"

file="$(jq -r '.toolCall.args.Path // .toolCall.args.TargetFile // empty' <<<"$payload")"
if [[ -z "$file" ]]; then
    printf '{}\n'
    exit 0
fi

[[ "$file" == /* ]] || file="$project_dir/$file"
file="$(realpath -m "$file")"

if [[ "$file" != "$project_dir"/*.md || ! -f "$file" ]]; then
    printf '{}\n'
    exit 0
fi

rel_file="${file#"$project_dir"/}"
case "/$rel_file" in
    */.git/*|*/build/*|*/vcpkg_installed/*|*/node_modules/*)
        printf '{}\n'
        exit 0
        ;;
esac

lines="$(awk 'END { print NR }' "$file")"
if ((lines <= max_lines)); then
    printf '{}\n'
    exit 0
fi

jq -n --arg reason "ERROR [check-doc-length]: $rel_file has $lines lines; no document may exceed $max_lines (AGENTS.md section 6). Split it now into new documents inside docs/ or openspec/, each at most $max_lines lines, and link them by reference. New files in docs/ follow the naming and frontmatter rules in AGENTS.md section 6; files in openspec/ keep the layout and file names OpenSpec expects." \
    '{overwriteResult: $reason}'
