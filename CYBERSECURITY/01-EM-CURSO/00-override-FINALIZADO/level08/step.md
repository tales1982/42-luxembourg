# level08 — husk (use-after-free reclaim)

`husk`, SUID **flag08**, Full RELRO / canary / PIE.
`g_ops` is a global `struct fmt_ops { void (*emit)(const char*); }` on the heap.
`cmd_format()` calls `g_ops->emit("husk")`.

## What we're handed
- `win()` leaked (`codec @ %p`).

## Bug
`cmd_reset()` does `free(g_ops)` but never clears `g_ops` → dangling pointer.
`cmd_new` = `malloc(8)`, `cmd_write` = `read(notes[i], 8)`.

## Exploit
`g_ops` is an 0x20 chunk. Free it, then reclaim the exact same chunk through
`new` (tcache LIFO), and write into it — the write lands on the still-live
`g_ops->emit`.
1. Parse `win` from `codec @`.
2. `reset()` → `free(g_ops)` (g_ops dangles).
3. `new(0)` → `notes[0]` == the old `g_ops` chunk.
4. `write(0, p64(win))` → `g_ops->emit = win`.
5. `format()` → `g_ops->emit()` == `win()` → shell as flag08.

## Result
```
uid=1020(flag08) ...
flag08 .pass -> level09 password  (see ./flag)
```
