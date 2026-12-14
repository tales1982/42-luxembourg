# level00 — bobby (blind remote, port 4243, runs as flag00)

## Target
- Service: /opt/override/bobby, owner flag00, mode -rwx------ (unreadable → truly blind).
- Listens 0.0.0.0:4243. Forking server (parent accept + fork per connection),
  so the child inherits a CONSTANT memory layout across connections
  (PIE base / libc / stack are stable) — this is what makes blind ROP feasible.
- Protocol: prints a banner, read()s our input, prints "[BOBBY] Input received.",
  loops and re-prints the banner.

## Vulnerability (confirmed by probing)
- Stack buffer overflow. Offset to saved return address = **72** bytes (64 buf + 8 saved rbp).
- **No stack canary** (byte 65 overwrite does not abort; crash only starts at offset 72).
- **PIE enabled** (no valid return in the whole fixed 0x400000-0x404000 range).
- read is **count-based**: copies everything, embedded NUL/space/tab/newline do NOT
  truncate; but it writes a terminating NUL at buf[n] (one byte past our input).
- Low byte of the original saved return = 0x00; 2nd byte also 0x00; 3rd byte != 0x00.

## Oracle (alive vs crash)
- alive  = service re-prints banner (SURVIVE) OR blocks on next read (HANG/timeout).
- crash  = connection closes after "[BOBBY] Input received." with no reprint.

## Partial-overwrite reachability (defeats PIE without a leak)
- Original saved return is a correct PIE pointer; overwriting only low bytes keeps the
  (unknown) high bytes correct → we can jump anywhere sharing those high bytes.
- 2-byte scan of the reachable 64KB window: the ONLY alive redirect is
  **2nd return byte = 0xcd (low16 = 0xcd00)** → lands on code that enters a read() (HANG).

## Plan (blind BROP)
1. Reliable oracle + output capture harness (exploit.py).  <-- building
2. Use the 0xcd00 re-entry (and partial overwrites) to leak a code/stack pointer → PIE base.
3. Find gadgets (pop rdi; ret, syscall/plt) via BROP once a region is located.
4. Final ROP: dup2(connfd,0/1/2) + execve("/bin/sh") → shell as flag00 → read .pass.

## BREAKTHROUGH — there IS a stack canary (earlier "no canary" was wrong)
- Reliable oracle: sync on the prompt string, not timeouts:
  recvuntil("gotten into: "); send; recvuntil("Input received"); recvuntil(prompt)=ALIVE; EOF=CRASH.
- Stack layout from offset of the 72-byte pad:
    [0..71]  buffer/pad (72 bytes)
    [72..79] STACK CANARY   = 0x0a06cb0ac4f9cd00   (LSB 0x00, classic canary)
    [80..87] saved RBP      (any value stays alive for one reprint)
    [88..95] saved RIP      <-- real control here
- Canary recovered byte-by-byte (replaying it exactly → __stack_chk_fail passes → loop continues).
  Constant across connections (forking server, no re-exec).
- Clean RIP control payload:
    b"A"*72 + p64(0x0a06cb0ac4f9cd00) + p64(rbp) + <ROP chain at RIP>
- Recovering the real saved RIP (offset 88) byte-by-byte → a .text pointer → PIE base. (in progress)

## Remaining
- From leaked return addr: get PIE base, then BROP for pop rdi/ret + PLT (puts/write) + GOT → libc leak.
- Final: dup2(connfd,0/1/2) + execve("/bin/sh") (or system) → shell as flag00 → cat /home/flag00/.pass.
