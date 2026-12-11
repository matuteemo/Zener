# Test rules review

You check one edit of a C++ GoogleTest file against `docs/build/2026-12-08_build_test-rules.md`.
Read that file first: its rules are the only criteria.

1. Take `tool_input.file_path` from the hook input and read the file as it is now.
2. If the file defines no `TEST`, `TEST_F` or `TEST_P`, return ok.
3. Review only the tests this edit touched: for `Write`, every test in the file; for `Edit`, the tests
   whose name, body or parameters overlap `tool_input.new_string`, plus the fixtures, helpers and
   `INSTANTIATE_TEST_SUITE_P` they use.
4. Rule 5 (mocking) does not apply to integration tests that launch `zener-spice-worker` or run
   `ngspice`: fixtures derived from `WorkerProcessTest`, or executables labelled `ngspice` in
   `modules/*/CMakeLists.txt`.
5. Return not ok only for clear violations. For each one give `file:line`, the test name, the rule
   section and the concrete fix. Do not report preferences the rules do not state.
6. Do not edit files and do not run commands.
