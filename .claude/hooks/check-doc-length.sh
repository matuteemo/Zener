#!/usr/bin/env bash
set -euo pipefail

max_lines=500
file="$(jq -r '.tool_input.file_path // empty')"

[[ "$file" == "$CLAUDE_PROJECT_DIR"/*.md && -f "$file" ]] || exit 0

lines="$(awk 'END { print NR }' "$file")"
((lines > max_lines)) || exit 0

jq -n --arg reason "$file has $lines lines; no document may exceed $max_lines. Split it now into new documents inside docs/ or openspec/, each at most $max_lines lines, and link them by reference. New files in docs/ follow the naming and frontmatter rules in AGENTS.md section 6; files in openspec/ keep the layout and file names OpenSpec expects." \
    '{decision: "block", reason: $reason}'
