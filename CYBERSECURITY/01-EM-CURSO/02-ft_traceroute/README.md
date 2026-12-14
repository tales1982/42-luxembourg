# ft_traceroute

A re-implementation of `traceroute` in C, using the Linux **traceroute 2.x**
(Dmitry Butskoy, the one shipped by Debian) as reference for output and
error messages.

## How it works

For each TTL (1, 2, 3, ...) the program sends 3 UDP probes (32 bytes of data,
60-byte packets) to the target, starting at port 33434 and incrementing the
port for every probe. The `IP_TTL` socket option makes each router along the
path drop the packet when the TTL reaches 0 and answer with an ICMP
**Time Exceeded** message. When the probe reaches the target, the closed UDP
port makes it answer with ICMP **Port Unreachable**, and the trace stops.

The ICMP answers are read from a raw socket and matched to their probe through
the UDP header embedded in the ICMP message (our fixed source port + the
destination port of the probe). Waiting is done with `select()` only.

- The target can be an IPv4 address or a hostname (resolved once with
  `getaddrinfo`).
- By default hops are **not** reverse-resolved (no DNS lookups in the hop display);
  they are printed as `IP (IP)`, like the real traceroute does when a name
  cannot be found. Reverse DNS is only done with the `-R` bonus flag.
- `*` means no answer within the wait time. `!H`, `!N`, `!P`, `!F`, `!S`, `!X`
  mark ICMP "unreachable" errors (host, network, protocol, fragmentation
  needed, source route failed, administratively prohibited).

## Requirements

- Linux (the evaluation VM: kernel >= 4.0, Debian)
- `cc` and `make`
- **root** (or `sudo`): reading ICMP needs a raw socket

## Build

```bash
make        # builds ./ft_traceroute
make clean  # removes obj/
make fclean # removes obj/ and ./ft_traceroute
make re     # fclean + all
```

Compiles with `-Wall -Wextra -Werror`.

## Run

```bash
sudo ./ft_traceroute 8.8.8.8
sudo ./ft_traceroute google.com
./ft_traceroute --help          # does not need root
```

Example output:

```
traceroute to 10.0.3.2 (10.0.3.2), 30 hops max, 60 byte packets
 1  10.0.1.2 (10.0.1.2)  0.052 ms  0.020 ms  0.015 ms
 2  10.0.2.2 (10.0.2.2)  0.032 ms  0.017 ms  0.011 ms
 3  10.0.3.2 (10.0.3.2)  0.034 ms  0.018 ms  0.012 ms
```

Without root the program exits with
`ft_traceroute: socket: Operation not permitted`.

## Options

### Mandatory

| Option   | Description            |
|----------|------------------------|
| `--help` | Print the help and exit |

### Bonus

| Option | Description |
|---|---|
| `-f N`, `--first=N` | Start from hop N instead of 1 |
| `-m N`, `--max-hops=N` | Maximum number of hops (max TTL), default 30, max 255 |
| `-p N`, `--port=N` | Base UDP destination port, default 33434 (incremented for each probe) |
| `-q N`, `--queries=N` | Probes per hop, default 3, max 10 |
| `-w N`, `--wait=N` | Seconds to wait for an answer (decimals allowed, e.g. `0.5`), default 5 |
| `-n` | Print only the IP of each hop, without the `(IP)` part |
| `-R`, `--resolve` | DNS management: resolve each hop to its name with `gethostbyaddr`, printed as `name (IP)`. If no name exists, the IP is shown. `-n` takes priority |

Values can be given as `-m 10` or `-m10`.

## Evaluation examples

```bash
# Compare side by side with the real traceroute
sudo ./ft_traceroute -n google.com
traceroute -n google.com

# Bonus flags
sudo ./ft_traceroute -f 3 -m 8 -q 1 8.8.8.8
sudo ./ft_traceroute -p 40000 -w 1 1.1.1.1

# DNS bonus: same output as the real traceroute (which resolves by default)
sudo ./ft_traceroute -R google.com
traceroute google.com

# Errors (exit code 2, same messages as traceroute)
./ft_traceroute                       # usage
./ft_traceroute host.that.does.not.exist
./ft_traceroute -q 50 8.8.8.8
./ft_traceroute -z 8.8.8.8
./ft_traceroute 8.8.8.8 extra
```

Note: when running inside a VM with NAT (VirtualBox default), the first hops
may all appear as the VM gateway or as `* * *`; use a bridged network to see
the real path.

## Allowed functions

Only functions from the subject are used (`getaddrinfo`, `freeaddrinfo`,
`gai_strerror`, `socket`, `bind`, `setsockopt`, `sendto`, `recvfrom`, `select`,
`gettimeofday`, `getpid`, `gethostbyaddr`, `inet_ntoa`, `htons`, `ntohs`, `strerror`, `close`,
the printf family), plus basic memory/string helpers of the libft kind
(`memset`, `memcpy`, `strcmp`, `strncmp`, `strlen`, `strchr`).
`fcntl`, `poll` and `ppoll` are not used.

## Files

```
include/ft_traceroute.h   structs and prototypes
src/main.c                resolve target, open sockets, print header
src/args.c                option parsing and --help
src/trace.c               send probes, read ICMP answers, print each hop
```
