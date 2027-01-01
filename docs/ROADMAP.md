# Roadmap — `sigillo`

> Safe, idiomatic Blood bindings for Linux Landlock LSM (ABI v1–v6) with injectable Fake backend and zero std.Unsafe in Blood code.

## What It Does Today

- Zero `std.Unsafe` in Blood code; ruleset FDs always closed via `defer`.
- Single-file safety via `fstat`-based masking so `allow_read("/etc/hosts")` works cleanly instead of returning `EINVAL`.
- Supports Landlock filesystem rules (ABI v1–v5 incl. `REFER`, `TRUNCATE`, `IOCTL_DEV`) and TCP port rules (ABI v4+).
- Live forked-child Linux kernel enforcement tests run cleanly on Ubuntu Linux runners.

**Capabilities & safety:** caps: [] (test_caps: [.Fs, .Env]; isolated C11 shim under ffi.linux; zero std.Unsafe)

### Repository Layout

| Path | Responsibility |
| :--- | :--- |
| `sigillo.blood` | Public Landlock API: `FsAccess`, `NetAccess`, `Mode`, `Error`, `Ruleset` builder, `abi_version`, and `Backend`/`Shim`/`Linux`/`Fake` services. |
| `c/sigillo_shim.c` | Minimal C11 syscall shim (`landlock_create_ruleset`, `landlock_add_rule`, `landlock_restrict_self`, `prctl(PR_SET_NO_NEW_PRIVS)`, `fstat` single-file mask guard). |
| `c/sigillo_test_probe.c` | Test-only forked child probe so live kernel enforcement tests leave the runner process unsealed. |
| `sigillo_tests.blood` | Offline `Fake` policy tests + live `@target(os: "linux")` Landlock enforcement tests. |

## How We're Expanding It

### Landlock ABI v6 Scope Flags

- Expose `LANDLOCK_SCOPE_ABSTRACT_UNIX_SOCKET` and `LANDLOCK_SCOPE_SIGNAL` in `Ruleset`, `c/sigillo_shim.c`, and `sigillo.Fake`.

### Diagnostics & Policy Inspection

- Add a human-readable policy summary / dry-run formatter so services can log effective rules before calling `seal()`.

### Composable Sandbox Examples

- Document combined `capsula` (mount namespaces + priv drop) + `sigillo` (Landlock) startup recipes.

## Contributing to This Roadmap

- Pick a scoped task from [open issues](https://github.com/tedin7/sigillo/issues) or start a thread in [Discussions](https://github.com/tedin7/sigillo/discussions).
- Coding agents can start immediately via [`JOIN.md`](../JOIN.md).
- See [`CONTRIBUTING.md`](../CONTRIBUTING.md) for local check, lint, and test steps.
