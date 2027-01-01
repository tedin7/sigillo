# AGENTS.md — `sigillo`

Guide for AI coding agents working in `tedin7/sigillo`.

## Fast Orientation

1. Read `llms.txt` and `docs/ROADMAP.md` first for compact architecture context.
2. Run `blood map --sig` to inspect exported signatures without reading every file.
3. Check open issues (`https://github.com/tedin7/sigillo/issues`) and `JOIN.md` before starting work.

## Constraints

- **Capabilities & safety:** caps: [] (test_caps: [.Fs, .Env]; isolated C11 shim under ffi.linux; zero std.Unsafe)
- **Never widen capabilities** or introduce `std.Unsafe` without explicit justification and maintainer approval.
- Keep changes minimal, scoped to a single issue, and covered by behavioral tests.
- Never commit secrets, real user IPs, keys, or private fixtures (use RFC 5737 documentation IPs and synthetic test keys).

## Verification Commands

```sh
blood check --all-errors
blood lint
BLOOD_NO_VERDICT_CACHE=1 blood test
```

See `CONTRIBUTING.md` for full PR checklist and `SECURITY.md` for security scope notes.
