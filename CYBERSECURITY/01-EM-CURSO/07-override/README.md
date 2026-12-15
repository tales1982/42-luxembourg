# Override

42 binary-exploitation project. Escalate from `level00` to `flag09` by exploiting
a SUID binary (or a remote service) at each step and reading the next password
from `/home/flagNN/.pass`. Successor to RainFall; all targets are 64-bit glibc
2.39 with modern mitigations.

## Environment

The VM runs under VirtualBox (group **42-Luxembourg**), NAT with these forwards
bound to `127.0.0.1`:

| Port | Use                         |
|------|-----------------------------|
| 4242 | SSH                         |
| 4243 | level00 service (`bobby`)   |
| 4244 | level07 service (`fsop`)    |
| 4245 | level10 service (`wintermute`, boss) |

```sh
VBoxManage startvm Override --type headless
ssh level00@127.0.0.1 -p 4242        # password: level00
```

The VM image (`Override_v2.ova`) is intentionally **not** committed (see
`.gitignore`).

## Reproducing an exploit

Every `levelNN/` holds a self-contained `exploit.py` (pwntools). Copy it onto the
VM as that level's user and run it; it leaks what it needs, pops a shell as the
next `flagNN`, and prints that flag's `.pass`:

```sh
scp -P 4242 levelNN/exploit.py levelNN@127.0.0.1:/tmp/
ssh -p 4242 levelNN@127.0.0.1 'cd /tmp && python3 exploit.py'
```

For the remote services (level07, boss) the script connects to `127.0.0.1:PORT`
directly — no SSH needed.

## Levels

| Lvl | Target   | Class            | Technique |
|-----|----------|------------------|-----------|
| 00  | bobby    | remote stack     | blind canary leak + `ret` to `system("/bin/sh")` |
| 01  | turner   | local stack      | `gets()` overflow, free libc/PIE leaks → ret2libc |
| 02  | finn     | local stack      | `gets()` overflow, 2-stage ret2libc (puts leak) |
| 03  | virek    | heap             | UAF + tcache poisoning onto `g_admin.action` |
| 04  | marly    | heap             | overflow into adjacent object's `render` pointer |
| 05  | angie    | heap             | write into struct base clobbers `process` pointer |
| 06  | legba    | heap             | arbitrary `free` → tcache poisoning onto a global |
| 07  | fsop     | remote heap      | uncapped read overflows next stream's vtable |
| 08  | husk     | heap             | use-after-free reclaim of a dangling global |
| 09  | 3jane    | heap             | self-leaked PIE + UAF tcache poison onto `g_final` |
| 10  | wintermute | remote heap (boss) | bonus — self-leaked PIE + UAF tcache poison (no source) |

Each `levelNN/` also has `step.md` (walkthrough for the defense), `flag` (the
recovered password), and `resources/` (the original source and recon scripts).

## Notes for the defense

- No brute force and no automated tooling (subject rule; −42 penalty).
- Every exploit is blind/leak-driven and boot-independent (addresses are derived
  at runtime), so each one reproduces live against a freshly restarted target.
