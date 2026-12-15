# level03 — virek (heap: tcache poisoning, glibc 2.39)

`virek` is a node manager, SUID **flag03**, Full RELRO / canary / PIE.

## What we're handed
- A **`win()`** = `system("/bin/sh")` exists, and `main` prints its address
  (`core @ %p`) → defeats PIE.  `win` is at file offset **0x12e9**.
- `node_sync()` calls the global function pointer **`g_admin.action`** at `0x4058`
  (`&g_admin == 0x4040`, 16-aligned).

## Bugs
- `node_del()` frees but does **not** clear the pointer → UAF.
- `node_edit()` does `read(nodes[i], n)` with attacker-controlled `n`.

## Exploit — tcache poisoning (safe-linking)
1. Parse `win` leak → `pie = win - 0x12e9`, `target = pie + 0x4040`.
2. `new(0); new(1)`.
3. `del(0)`; `view(0)` → first 8 bytes are the mangled fd = `pos>>12` (the
   safe-linking key, since next == NULL).
4. `del(1)` → tcache count = 2, head = c1.
5. `edit(1, p64(key ^ target))` → poison c1.fd to point at `&g_admin`.
6. `new()` → returns c1; `new()` → returns `&g_admin` (passes the 16-align check).
7. `edit(that slot, "A"*24 + p64(win))` → sets `g_admin.action = win`.
8. Menu **5 (sync)** → `g_admin.action()` == `win()` → shell as flag03.

Key insight: with safe-linking we never need the full heap base — the single-free
`view` leaks `pos>>12` directly, which is exactly the key to forge the fd.

## Result
```
uid=1015(flag03) ...
flag03 .pass -> level04 password  (see ./flag)
```
