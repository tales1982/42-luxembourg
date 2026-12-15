# level06 — legba (arbitrary free -> tcache poisoning on a global)

`legba` is a "crossroads allocator", SUID **flag06**, Full RELRO / canary / PIE.
```
struct g { char _pad[8]; size_t guard; void (*path)(void); char slack[32]; } aligned(16);
```
`cmd_cross()` calls `g.path()`.

## What we're handed
- Leaks: `win()` (`veve @ %p`) and `&g.path` (`gate @ %p`).
- `cmd_mark`  → `g.guard = <controlled>`  (guard sits at `&g.path - 8`).
- `cmd_open`  → `free(<controlled address>)`  (arbitrary free).
- `cmd_claim` → `claimed = malloc(0x38)`.
- `cmd_write` → `read(claimed, 0x38)`.

## Key idea
`&g.path - 8` is exactly where a chunk whose **user pointer is `&g.path`** keeps
its size field — and that is `g.guard`, which we control. So we forge a fake
0x40 chunk sitting on the global and free it into tcache.

## Exploit
1. `mark(0x41)` → fake chunk size (0x40 | PREV_INUSE) at `&g.path - 8`.
2. `open(&g.path)` → `free(&g.path)`: size read from guard → lands in tcache[0x40].
3. `claim()` → `malloc(0x38)` returns `&g.path`.
4. `write(p64(win))` → `g.path = win`.
5. `cross()` → `g.path()` == `win()` → shell as flag06.

## Result
```
uid=1018(flag06) ...
flag06 .pass -> level07 password  (see ./flag)
```
