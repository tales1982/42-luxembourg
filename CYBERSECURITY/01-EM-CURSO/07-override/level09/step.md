# level09 — 3jane (UAF + tcache poisoning, NO win leak)

`3jane`, SUID **flag09**, Full RELRO / canary / PIE. Hardest of the mandatory set
because **`win`'s address is not printed** — we leak PIE ourselves.
```
obj_t { void (*finalize)(obj_t*); unsigned long id; char data[32]; }  // 0x40 chunk
```
`obj_commit()` calls the global `g_final()` (at offset 0x4040).

## Bugs
- `obj_release` frees but does **not** null `heap[i]` (UAF).
- `obj_edit` does `read(heap[i], n)` from the struct **base** (n<=48).
- `obj_view` dumps the whole struct → leaks `finalize` and freed-chunk fd.

## Exploit
1. `new(0); new(1)`; `view(0)` → `finalize == default_finalize` → `pie = leak - 0x12e9`,
   `win = pie + 0x13ce`, `g_final = pie + 0x4040`.
2. `release(0)`; `view(0)` → mangled fd `== pos>>12` = safe-linking key.
3. `release(1)` → tcache count 2, head = c1.
4. `edit(1, p64(key ^ &g_final))` → poison c1.fd to point at `&g_final`.
5. `new()` → c1; `new(slot 2)` → `&g_final` (0x4040 is 16-aligned; slot 2's
   `heap[]` entry survives obj_new's `memset`).
6. `edit(2, p64(win))` → `g_final = win`.
7. `commit` → `g_final()` == `win()` → shell as flag09.

## Result
```
uid=1021(flag09) ...
flag09 .pass -> level10 password  (see ./flag)
```
