# level10 — wintermute (BOSS, remote :4245, UAF + tcache poisoning)

Silent remote forking service, runs as **flag10**. PIE, stripped, no address
printed up front — but `probe` is a read primitive, so we leak everything
ourselves. Structurally the same bug family as level09 (3jane).

## Primitives
- `probe(i)` dumps a node (48 bytes) → leaks the default `fn` (PIE) and, after a
  free, the mangled tcache fd (safe-linking key).
- `sever(i)` frees without clearing `nodes[i]` → UAF.
- `inscribe(i)` writes from the node **base** (n ≤ 0x30) → edit a freed chunk's fd.
- `merge()` calls the global pointer at `0x4040`.

## Exploit
1. `spawn(0); spawn(1)`; `probe(0)` → `fn == 0x1389` → `pie = leak - 0x1389`,
   `win = pie + 0x14bd`, `target = pie + 0x4040`.
2. `sever(0)`; `probe(0)` → mangled fd `== pos>>12` = safe-linking key.
3. `sever(1)` → tcache count 2, head = node1.
4. `inscribe(1, p64(key ^ target))` → poison node1.fd → `0x4040`.
5. `spawn()` → node1; `spawn(slot 2)` → `0x4040` (16-aligned; slot 2's array
   entry survives spawn's data-zeroing).
6. `inscribe(2, p64(win))` → `g_merge = win`.
7. `merge()` → `win()` → shell as flag10.

Fully blind/leak-driven and boot-independent. No source was provided; the struct
and offsets were recovered by hand (see `resources/notes.md`).

## Result
```
uid=1022(flag10) ...
flag10 .pass = 0oqu3auabps2ya6e7kzocnj4q8p7igi9   (final token / bonus complete)
```
