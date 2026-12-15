# level04 — marly (heap: adjacent-object overflow)

`marly` is a gallery of `piece_t { void (*render)(piece_t*); char title[40]; }`,
SUID **flag04**, Full RELRO / canary / PIE.

## What we're handed
- `win()` = `system("/bin/sh")`, address leaked by `main` (`curator @ %p`).
- `display()` calls `gallery[i]->render(gallery[i])` — a function pointer that is
  the **first member** of every piece.

## Bug
`annotate()` does `read(gallery[i]->title, n)` with attacker-controlled `n` →
the write runs past the 40-byte `title` into the **next heap chunk**.

## Exploit
Each `piece_t` lands in a 0x40 chunk. For two pieces allocated back-to-back,
`title` of piece 0 is at `chunk+0x18` and piece 1's `render` is at `chunk+0x50`,
i.e. **56 bytes** away.

1. Parse `win` from the `curator @` leak.
2. `acquire(0)`, `acquire(1)` → two adjacent chunks.
3. `annotate(0, "A"*56 + p64(win))` → overwrites `gallery[1]->render = win`.
4. `display(1)` → `render()` == `win()` → shell as flag04.

No leak math needed beyond `win`; it's a plain linear overflow into the next
object's vtable-style pointer.

## Result
```
uid=1016(flag04) ...
flag04 .pass -> level05 password  (see ./flag)
```
