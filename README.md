<p align="center">
  <a href="https://tedin7.github.io/sigillo/">
    <img src="site/headline.png" alt="sigillo — Safe, idiomatic Blood bindings for Linux Landlock LSM (ABI v1–v6), enabling zero-privilege filesystem and TCP port self-sandboxing with an injectable Fake backend." width="838">
  </a>
</p>

<p align="center">
  <a href="https://tedin7.github.io/sigillo/"><strong>Live Site &amp; Interactive Demo</strong></a> &middot;
  <a href="https://github.com/tedin7/sigillo/actions/workflows/ci.yml">CI</a> &middot;
  <a href="docs/ROADMAP.md">Roadmap</a> &middot;
  <a href="CONTRIBUTING.md">Contributing</a> &middot;
  <a href="SECURITY.md">Security</a> &middot;
  <a href="llms.txt">llms.txt</a>
</p>

<p align="center">
  <a href="https://tedin7.github.io/sigillo/">
    <picture>
      <source srcset="site/demo.webp" type="image/webp">
      <img src="site/headline.png" width="800" alt="sigillo live demo preview">
    </picture>
  </a>
</p>

Safe, idiomatic Blood bindings for Linux Landlock LSM (ABI v1–v6), enabling zero-privilege filesystem and TCP port self-sandboxing with an injectable Fake backend.

## Install

```sh
blood pkg add github:tedin7/sigillo@v0.1.0 --name sigillo --allow-ffi
```

## You Need | You Write

| You need | You write |
| --- | --- |
| Query kernel Landlock ABI version | `sigillo.abi_version()` |
| Strict FS + TCP self-seal | `sigillo.Ruleset.strict().allow_read("/etc").allow_tcp_connect(443).seal()?` |
| Best-effort clamp on older kernels | `sigillo.Ruleset.best_effort().allow_rw("/tmp/work").seal()?` |
| Unit test policies cross-platform | `provide { sigillo.Fake } { sigillo.FakeControl.set_abi(3); ... }` |
| Single-file allow_read (no EINVAL) | `sigillo.Ruleset.strict().allow_read("/etc/hosts").seal()?` |

## Agent Skill

```sh
npx skills add tedin7/sigillo
```

## Help Build It

Pick a scoped task from [open issues](https://github.com/tedin7/sigillo/issues) or paste into your coding agent:

```text
Clone https://github.com/tedin7/sigillo, read AGENTS.md and JOIN.md, pick an open issue, and run blood check --all-errors and BLOOD_NO_VERDICT_CACHE=1 blood test before opening a PR.
```

---

## Capabilities and Safety Guarantees

- **Zero host capabilities (`caps: []`):** the library package declares no filesystem, network, env, process, or stdio capabilities. Tests declare `test_caps: [.Fs, .Env]` solely to create temporary directories.
- **FFI isolated in a small C11 shim (`allow_ffi`):** raw `landlock_create_ruleset`, `landlock_add_rule`, `landlock_restrict_self`, and `prctl(PR_SET_NO_NEW_PRIVS)` syscalls live in `c/sigillo_shim.c` (~150 lines, `-std=c11 -Wall -Wextra` clean). A separate test-only helper `c/sigillo_test_probe.c` runs live kernel enforcement checks in a forked child so the test runner stays unsealed.
- **Zero `std.Unsafe`:** Blood code converts paths through `std.ffi.CStr.from_str` inside a scoped `std.mem.Arena` and returns typed `Error` values.
- **Ruleset fd always closed:** `Ruleset.seal` closes the ruleset file descriptor with `defer`, including when adding rules or calling `restrict_self` fails.
- **Injectable backend seam (`sigillo.Backend`):**
  - `sigillo.Linux` (with `sigillo.Shim`) talks to the Linux kernel via `c/sigillo_shim.c`.
  - `sigillo.Fake` (paired with `sigillo.FakeControl`) records every call, handled mask, rule, fd lifecycle, and seal order in memory for offline, cross-platform, unprivileged tests.
- **Single-file safety:** `sigillo_add_path_rule` inspects the opened `O_PATH` descriptor with `fstat` and masks out directory-only rights on non-directories, so `allow_read("/etc/hosts")` works instead of failing with `EINVAL`.

## Install

```sh
blood pkg add github:tedin7/sigillo@v0.1.0 --name sigillo --allow-ffi
blood pkg lock
```

Or add the dependency directly in `package.blood`:

```blood
deps: [
    Dep {
        name: "sigillo"
        source: .Git { url: "https://github.com/tedin7/sigillo.git", tag: "v0.1.0" }
        allow_ffi: true
    }
]
```

Requires Blood `0.0.24` (pinned in `package.blood`) and Clang 16+ on Linux to compile `c/sigillo_shim.c`.

## Quickstart

### Offline unit test with `sigillo.Fake`

```blood
test "seal policy clamps to kernel ABI v3" {
    provide { sigillo.Fake } {
        sigillo.FakeControl.set_abi(3)

        let report = sigillo.Ruleset.best_effort()
            .allow_read("/etc")
            .allow_rw("/tmp/work")
            .allow_tcp_connect(443)
            .seal()?

        assert report.applied
        assert report.abi == 3
        assert report.fs_rules == 2
        assert report.net_rules == 0
    }
}
```

### Real Linux process sealing with `sigillo.Linux`

```blood
pub fn main() -> u8 {
    provide { sigillo.Shim, sigillo.Linux } {
        let report = try {
            sigillo.Ruleset.strict()
                .allow_read("/etc")
                .allow_read("/usr")
                .allow_rw("/tmp/work")
                .allow_tcp_connect(443)
                .seal()?
        } catch {
            e => return 1
        }
        if report.applied { 0 } else { 1 }
    }
}
```

### API overview

- **Access masks:** `FsAccess` (`none`, `from_bits`, `execute`, `write_file`, `read_file`, `read_dir`, `remove_dir`, `remove_file`, `make_char`, `make_dir`, `make_reg`, `make_sock`, `make_fifo`, `make_block`, `make_sym`, `refer`, `truncate`, `ioctl_dev`, `read_only`, `read_write`, `all_for_abi`, `with`, `intersect`, `is_empty`, `contains`) and `NetAccess` (`none`, `from_bits`, `bind_tcp`, `connect_tcp`, `all`, `all_for_abi`, `with`, `intersect`, `is_empty`, `contains`).
- **Modes & errors:** `Mode` (`Strict`, `BestEffort`), `Error` (`Unsupported`, `InvalidPath`, `InvalidPort`, `EmptyRuleset`, `OsError { code: i32, op: str }`).
- **Builder:** `Ruleset.new()`, `strict()`, `best_effort()`, `no_new_privs(bool)`, `handle_fs(FsAccess)`, `handle_net(NetAccess)`, `allow_path(str, FsAccess)`, `allow_read(str)`, `allow_rw(str)`, `allow_tcp_connect(u64)`, `allow_tcp_bind(u64)`, `seal() -> SealReport needs { Backend } fails { Error }`.
- **Probe:** `abi_version() -> u32 needs { Backend } fails { Error }`.
- **Services & layers:** `Backend`, `Shim`, `Linux`, `FakeControl`, `Fake`, `FakeState`, `FakeOpKind`.

## Limits

- **Linux 5.13+ required** for Landlock filesystem restrictions (ABI v1+). TCP port rules (`bind_tcp`, `connect_tcp`) require **Linux 6.7+ (ABI v4+)**. `REFER` requires ABI v2+, `TRUNCATE` requires ABI v3+, and `IOCTL_DEV` requires ABI v5+.
- **Irreversible per-thread/process:** once `restrict_self` succeeds, restrictions cannot be removed and are inherited by child threads and `execve` children. `Ruleset.seal` enables `PR_SET_NO_NEW_PRIVS` by default (required for unprivileged callers).
- **ABI v6 scope flags** (`LANDLOCK_SCOPE_ABSTRACT_UNIX_SOCKET`, `LANDLOCK_SCOPE_SIGNAL`) are not yet exposed in `v0.1.0`.
- **Non-Linux platforms:** `sigillo.Fake` works anywhere for policy unit tests; the C shim is configured under `ffi.linux` only.
- **Pre-existing file descriptors:** Landlock checks path opens and socket bind/connect after sealing; descriptors opened before `seal()` retain their access.

## AI Assistance

Parts of the implementation, C shim, tests, and documentation were developed with AI assistance and verified with `blood check --all-errors`, `blood lint`, `blood test --release`, and live Linux kernel Landlock enforcement tests.

## License

MIT — see [LICENSE](LICENSE).
