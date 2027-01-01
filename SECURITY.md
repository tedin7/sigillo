# Security Policy — `sigillo`

## Scope & Guarantees

- Library declares zero host capabilities (`caps: []`). Raw syscalls live in `c/sigillo_shim.c` (~150 lines, `-std=c11 -Wall -Wextra`).
- Zero `std.Unsafe` in Blood code; ruleset FDs are always closed via `defer`.
- Single-file safety: `sigillo_add_path_rule` inspects the opened `O_PATH` descriptor with `fstat` and masks out directory-only rights on non-directories.
- Live kernel enforcement tests run inside a forked child (`c/sigillo_test_probe.c`) so the test runner remains unsealed.

## Reporting a Vulnerability

Please **do not** open a public GitHub issue for security vulnerabilities.

Instead, report vulnerabilities privately via **GitHub Security Advisories** on this repository:
`https://github.com/tedin7/sigillo/security/advisories/new`

Include:
- Affected version / commit SHA
- Minimal reproduction steps or test case
- Expected vs. actual behavior and impact assessment

We aim to acknowledge reports within 72 hours and coordinate a fix before public disclosure.

## Supported Versions

Only the latest release tag (`v0.1.0`) and `main` branch receive security fixes.
