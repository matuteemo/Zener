#!/usr/bin/env python3
import json
import os
import re
import shlex
import subprocess
import sys
from pathlib import Path

GREEN_COMMAND = "cmake --build --preset headless && ctest --preset headless"
CODE_PREFIXES = ("modules/", "apps/", "tests/", "cmake/", "tools/", "specs/schemas/")
CODE_FILES = {"CMakeLists.txt", "CMakePresets.json", "vcpkg.json"}
TEST_DEFINITION = re.compile(r"^\s*TEST(?:_F|_P)?\(\s*(\w+)\s*,\s*(\w+)\s*\)", re.MULTILINE)
HEREDOC = re.compile(r"((?<!<)<<-?[ \t]*(['\"]?)(\w+)\2[^\n]*)\n.*?\n[ \t]*\3[ \t]*(?=\n|$)", re.DOTALL)
RED_LINE = re.compile(r"Test +#\d+: +(.+[^ .]) +[ .]*\*\*\*Failed")
GIT_OPTIONS_WITH_VALUE = {"-C", "-c", "--git-dir", "--work-tree", "--namespace"}
COMMIT_OPTIONS_WITH_VALUE = {
    "-m", "--message", "-F", "--file", "-C", "--reuse-message", "-c", "--reedit-message",
    "--author", "--date", "--cleanup", "-t", "--template", "--fixup", "--squash", "--trailer",
    "--pathspec-from-file",
}
SHORT_FLAGS_WITH_VALUE = set("mFCct")


class Denied(Exception):
    pass


def deny(reason):
    raise Denied(f"[require-green-tests] {reason}")


def denial(reason, from_agy):
    if from_agy:
        return {"decision": "deny", "reason": reason}
    decision = {"hookEventName": "PreToolUse", "permissionDecision": "deny", "permissionDecisionReason": reason}
    return {"hookSpecificOutput": decision}


def agy_request(payload, tool_call):
    arguments = tool_call.get("args")
    is_shell = tool_call.get("name") == "run_command" and isinstance(arguments, dict)
    command = arguments.get("CommandLine") if is_shell else None
    workspaces = payload.get("workspacePaths")
    workspace = workspaces[0] if isinstance(workspaces, list) and workspaces else None
    return command, workspace or payload.get("cwd") or os.getcwd()


def claude_request(payload):
    tool_input = payload.get("tool_input")
    command = tool_input.get("command") if isinstance(tool_input, dict) else None
    return command, os.environ.get("CLAUDE_PROJECT_DIR") or payload.get("cwd") or os.getcwd()


def read_request():
    try:
        payload = json.loads(sys.stdin.read())
    except ValueError:
        return None, None, False
    if not isinstance(payload, dict):
        return None, None, False
    tool_call = payload.get("toolCall")
    from_agy = isinstance(tool_call, dict)
    command, project = agy_request(payload, tool_call) if from_agy else claude_request(payload)
    return (command if isinstance(command, str) else None), project, from_agy


def strip_heredoc_bodies(command):
    return HEREDOC.sub(r"\1", command)


def tokenize(command):
    lexer = shlex.shlex(command, posix=True, punctuation_chars=True)
    lexer.whitespace_split = True
    return list(lexer)


def is_redirect(token):
    return bool(token) and set(token) <= set("<>&|") and ("<" in token or ">" in token)


def is_control(token):
    return bool(token) and set(token) <= set("&|;()")


def is_git(token):
    return token == "git" or token.endswith("/git")


def find_commit(tokens):
    for start, token in enumerate(tokens):
        if not is_git(token):
            continue
        position = start + 1
        while position < len(tokens) and tokens[position].startswith("-"):
            position += 2 if tokens[position] in GIT_OPTIONS_WITH_VALUE else 1
        if position < len(tokens) and tokens[position] == "commit":
            return start, tokens[position + 1:]
    return None


def commit_arguments(tokens):
    arguments = []
    skip_next = False
    for token in tokens:
        if skip_next:
            skip_next = False
        elif is_redirect(token):
            skip_next = True
        elif is_control(token):
            break
        else:
            arguments.append(token)
    return arguments


def parse_commit(arguments):
    commit_all = False
    paths = []
    index = 0
    only_paths = False
    while index < len(arguments):
        token = arguments[index]
        index += 1
        if only_paths:
            paths.append(token)
        elif token == "--":
            only_paths = True
        elif token.startswith("--"):
            name = token.split("=", 1)[0]
            commit_all = commit_all or name == "--all"
            if "=" not in token and name in COMMIT_OPTIONS_WITH_VALUE:
                index += 1
        elif token.startswith("-") and len(token) > 1:
            flags = token[1:]
            for position, flag in enumerate(flags):
                commit_all = commit_all or flag == "a"
                if flag in SHORT_FLAGS_WITH_VALUE:
                    index += 1 if position == len(flags) - 1 else 0
                    break
        else:
            paths.append(token)
    return commit_all, paths


def starts_after_cd_only(prefix):
    return not prefix or (len(prefix) == 3 and prefix[0] == "cd" and prefix[2] == "&&")


class Repository:
    def __init__(self, root):
        self.root = Path(root)
        self.root = Path(self.git("rev-parse", "--show-toplevel").strip() or root)

    def git(self, *arguments):
        result = subprocess.run(
            ["git", "-c", "core.quotepath=off", "-C", str(self.root), *arguments],
            capture_output=True, text=True, check=False,
        )
        return result.stdout if result.returncode == 0 else ""

    def names(self, *arguments):
        return {line for line in self.git(*arguments).splitlines() if line}

    def committed_text(self, path):
        return self.git("show", f"HEAD:{path}")

    def working_text(self, path):
        file = self.root / path
        return file.read_text(errors="replace") if file.is_file() else ""

    def red_record(self):
        branch = self.git("symbolic-ref", "--short", "HEAD").strip()
        git_dir = self.git("rev-parse", "--path-format=absolute", "--git-common-dir").strip()
        record = Path(git_dir) / "zener-tdd" / f"{branch}.txt"
        if not branch or not git_dir or not record.is_file():
            return set()
        return {line for line in record.read_text().splitlines() if line}


def is_code(path):
    return path.startswith(CODE_PREFIXES) or Path(path).name in CODE_FILES


def is_test(path):
    return path.startswith("tests/") or (path.startswith("modules/") and "/tests/" in path)


def is_production(path):
    return path.startswith(("modules/", "apps/")) and not is_test(path) and Path(path).name != "CMakeLists.txt"


def committed_paths(repository, commit_all, paths):
    staged = repository.names("diff", "--cached", "--name-only")
    unstaged = repository.names("diff", "--name-only")
    covered = set()
    if commit_all:
        covered |= unstaged
    if paths:
        covered |= repository.names("diff", "--name-only", "HEAD", "--", *paths)
    leftover = {path for path in unstaged - covered if is_code(path)}
    leftover |= {path for path in repository.names("ls-files", "--others", "--exclude-standard") if is_code(path)}
    return staged | covered, leftover


def test_names(text):
    return set(TEST_DEFINITION.findall(text))


def new_tests(repository, paths):
    added = set()
    for path in sorted(paths):
        if is_test(path):
            added |= test_names(repository.working_text(path)) - test_names(repository.committed_text(path))
    return added


def seen_red(suite, name, record):
    instance = re.compile(rf"(^|/){re.escape(suite)}\.{re.escape(name)}(/|$)")
    return any(instance.search(entry) for entry in record)


def run_suite(root):
    command = os.environ.get("ZENER_GREEN_COMMAND", GREEN_COMMAND)
    result = subprocess.run(command, shell=True, cwd=root, capture_output=True, text=True, check=False)
    output = result.stdout + result.stderr
    return result.returncode, output


def check_commit(repository, arguments):
    commit_all, paths = parse_commit(arguments)
    committed, leftover = committed_paths(repository, commit_all, paths)
    code = sorted(path for path in committed if is_code(path))
    if not code:
        return
    production = [path for path in code if is_production(path)]
    if production and not any(is_test(path) for path in code):
        deny("Not an atomic commit: it changes production code (" + ", ".join(production) + ") without any test. "
             "Add the tests of this change to the commit. If this is a pure refactor, ask the developer "
             "for approval; the developer commits it.")
    if leftover:
        deny("The suite would not check what is committed: these code changes are unstaged or untracked: "
             + ", ".join(sorted(leftover)) + ". Stage them or stash them, then commit again.")
    record = repository.red_record()
    never_red = sorted(f"{suite}.{name}" for suite, name in new_tests(repository, code)
                       if not seen_red(suite, name, record))
    if never_red:
        deny("These new tests were never seen failing: " + ", ".join(never_red) + ". Test first: run them "
             "against the stubs before implementing, or ask the developer.")
    status, output = run_suite(repository.root)
    if status != 0:
        failing = RED_LINE.findall(output)
        detail = ", ".join(failing) if failing else "\n".join(output.splitlines()[-20:])
        deny("The suite is not green, so the commit is not atomic and green. Failing: " + detail)


def check(command, project):
    command = strip_heredoc_bodies(command)
    if "commit" not in command:
        return
    try:
        tokens = tokenize(command)
    except ValueError:
        deny("Cannot parse this command. Run git commit as a single plain command.")
    found = find_commit(tokens)
    if found is None:
        return
    start, rest = found
    if not starts_after_cd_only(tokens[:start]):
        deny("Run git add and git commit as separate commands, so this hook sees what is committed.")
    check_commit(Repository(project), commit_arguments(rest))


def main():
    command, project, from_agy = read_request()
    if not command:
        return
    try:
        check(command, project)
    except Denied as reason:
        print(json.dumps(denial(str(reason), from_agy)))


if __name__ == "__main__":
    main()
