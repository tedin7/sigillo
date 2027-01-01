# Contributing to `sigillo`

Thanks for contributing to `sigillo`! Contributions from both humans and coding agents are welcome. For a fast agent-ready prompt, see [`JOIN.md`](JOIN.md).

## Requirements

- [Blood](https://github.com/anomalyco/blood) toolchain `0.0.28` (verified in CI)
- Clang 16+ (to compile the Linux C11 shim)

## Project Layout

| Path | What Lives Here |
| :--- | :--- |
| `sigillo.blood` | Public Landlock API: `FsAccess`, `NetAccess`, `Mode`, `Error`, `Ruleset` builder, `abi_version`, and `Backend`/`Shim`/`Linux`/`Fake` services. |
| `c/sigillo_shim.c` | Minimal C11 syscall shim (`landlock_create_ruleset`, `landlock_add_rule`, `landlock_restrict_self`, `prctl(PR_SET_NO_NEW_PRIVS)`, `fstat` single-file mask guard). |
| `c/sigillo_test_probe.c` | Test-only forked child probe so live kernel enforcement tests leave the runner process unsealed. |
| `sigillo_tests.blood` | Offline `Fake` policy tests + live `@target(os: "linux")` Landlock enforcement tests. |

## Local Checks

Use the fast dev loop while iterating, then run the full CI gate before opening a PR:

```sh
# Fast inner loop
blood check --all-errors
blood test --dev

# Full verification gate (matches CI)
blood check --all-errors
blood lint
BLOOD_NO_VERDICT_CACHE=1 blood test
```

## Guidelines

1. **Preserve capability boundaries:** caps: [] (test_caps: [.Fs, .Env]; isolated C11 shim under ffi.linux; zero std.Unsafe). Do not add unnecessary capabilities, `unsafe`, or third-party dependencies.
2. **One focused change per PR:** Keep diffs minimal and add deterministic unit tests for behavior changes.
3. **Public hygiene:** Use a noreply Git commit email; never commit secrets, tokens, private paths, or personal data.
4. **Honest verification:** List the exact commands you ran in your PR description. If you did not run optional checks (root-only kernel tests, Android device builds, or WASM smoke tests), say so clearly.

## PR Checklist

- [ ] Focused diff addressing a single issue or feature
- [ ] `blood check --all-errors` passes
- [ ] `blood lint` reports 0 findings
- [ ] `BLOOD_NO_VERDICT_CACHE=1 blood test` passes
- [ ] Tests added/updated for new behavior or bug fixes
- [ ] Documentation (`README.md`, `docs/ROADMAP.md`, `llms.txt`) updated if public API or limits changed
- [ ] Contributions are licensed under MIT (see [`LICENSE`](LICENSE))
