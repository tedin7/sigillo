---
name: sigillo
description: Use when self-sandboxing Linux processes with Landlock LSM (ABI v1–v6) filesystem and TCP port rules in Blood using sigillo (tedin7/sigillo), including offline unit testing with sigillo.Fake.
---

# sigillo

Safe, idiomatic Blood bindings for Linux Landlock LSM (ABI v1–v6), enabling zero-privilege filesystem and TCP port self-sandboxing with an injectable Fake backend.

## Install

```sh
blood pkg add github:tedin7/sigillo@v0.1.0 --name sigillo --allow-ffi
```

- **Repository:** https://github.com/tedin7/sigillo
- **Live demo & docs:** https://tedin7.github.io/sigillo/
- **Package name:** `sigillo`
- **Capabilities:** caps: [] (test_caps: [.Fs, .Env]; isolated C11 shim under ffi.linux; zero std.Unsafe)

## Quick API Map

| You need | You write |
| --- | --- |
| Query kernel Landlock ABI version | `sigillo.abi_version()` |
| Strict FS + TCP self-seal | `sigillo.Ruleset.strict().allow_read("/etc").allow_tcp_connect(443).seal()?` |
| Best-effort clamp on older kernels | `sigillo.Ruleset.best_effort().allow_rw("/tmp/work").seal()?` |
| Unit test policies cross-platform | `provide { sigillo.Fake } { sigillo.FakeControl.set_abi(3); ... }` |
| Single-file allow_read (no EINVAL) | `sigillo.Ruleset.strict().allow_read("/etc/hosts").seal()?` |

## Key Exports

- `sigillo.blood`: `FsAccess`, `NetAccess`, `Mode`, `Error`, `Ruleset`, `SealReport`, `Backend`, `Shim`, `Linux`, `Fake`, `FakeControl`, `abi_version`

## Inspect Signatures & Verify

```sh
blood map --sig
blood check --all-errors
blood lint
BLOOD_NO_VERDICT_CACHE=1 blood test
```

## Docs

- `README.md` — full overview, examples, and limits
- `docs/ROADMAP.md` — current features and open expansion areas
- `SECURITY.md` — scope disclaimers and vulnerability reporting
- `llms.txt` — compact machine-readable index
