# level05 — angie (heap: direct function-pointer overwrite)

`signal_t { void (*process)(signal_t*); char data[40]; }`, SUID **flag05**,
Full RELRO / canary / PIE.

## What we're handed
- `win()` = `system("/bin/sh")`, leaked by `main` (`kernel @ %p`).
- `process_signal()` calls `signals[i]->process(signals[i])`.

## Bug
`write_signal()` caps `n` at `sizeof(signal_t)` (no overflow) **but** does
`read(STDIN, signals[i], n)` — it writes from the **base of the struct**, so the
first 8 bytes overwrite the `process` function pointer directly.

## Exploit
1. Parse `win` from `kernel @`.
2. `capture(0)`.
3. `write(0, p64(win))` → `signals[0]->process = win`.
4. `process(0)` → `win()` → shell as flag05.

## Result
```
uid=1017(flag05) ...
flag05 .pass -> level06 password  (see ./flag)
```
