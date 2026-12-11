# ft_ping

A re-implementation of the `ping` command in C, using the **inetutils-2.0** `ping` as reference.
42 school project, *system & network* branch.

> **Status: work in progress.** Parsing, DNS resolution, socket, packet building, sending and
> receiving one reply are done. Still to do: the send/receive loop, the reply line with the time,
> Ctrl+C statistics, ICMP errors with `-v`.

---

## Build and run

```sh
make            # build ./ft_ping
make clean      # remove object files
make fclean     # remove object files and the binary
make re         # rebuild everything
```

A raw socket needs root:

```sh
sudo ./ft_ping google.com
```

Without root, `ft_ping` falls back to an unprivileged ICMP socket (see [Raw vs datagram socket](#raw-vs-datagram-socket)).
This is only for testing: the evaluation is done as root, with the raw socket.

## Usage

```
ft_ping [OPTION...] HOST
```

| Option | Meaning |
|---|---|
| `-v`, `--verbose` | verbose output: also show ICMP errors in detail |
| `-?`, `--help` | print the help and exit |

`HOST` is an IPv4 address (`8.8.8.8`) or a hostname (`google.com`).

### Exit codes

| Code | When |
|---|---|
| `0` | success, or `-?` |
| `1` | unknown host, or the socket cannot be opened |
| `64` | usage error: invalid option, missing host (`EX_USAGE`) |

---

## How it works

```
main
 ├─ parse_args     read options and host              parse.c
 ├─ resolve_host   hostname -> IPv4 address           resolve.c
 ├─ create_socket  open the ICMP socket               socket.c
 ├─ print "PING google.com (142.250.x.x): 56 data bytes"
 ├─ send_packet    build + send one echo request      send.c, packet.c
 ├─ recv_packet    receive + check the reply          recv.c
 └─ close the socket
```

Everything the program needs is kept in one structure, `t_ping` (see `src/ft_ping.h`), passed as a
pointer to every function.

### Files

| File | Role |
|---|---|
| `src/ft_ping.h` | includes, constants, `t_ping`, prototypes |
| `src/main.c` | the order of the steps |
| `src/parse.c` | command line parsing, help, usage errors |
| `src/resolve.c` | DNS resolution with `getaddrinfo` |
| `src/socket.c` | socket creation (raw, or datagram fallback) |
| `src/packet.c` | echo request building and checksum |
| `src/send.c` | sending with `sendto` |
| `src/recv.c` | receiving with `recvfrom` and checking the reply |

---

## Key concepts (for revision and evaluation)

### ICMP and ping

`ping` sends an **ICMP Echo Request** (type 8) to the host. The host's system answers by itself with
an **ICMP Echo Reply** (type 0). `ping` measures the time between the two: the **round-trip time (RTT)**.

ICMP is neither TCP nor UDP: it is the "service" protocol of IP, used for tests and error messages
(host unreachable, TTL exceeded...).

### The echo request packet: 64 bytes

```
 byte:   0        1        2        3
       +--------+--------+-----------------+
       |  type  |  code  |    checksum     |   type = 8, code = 0
       +--------+--------+-----------------+
       |   identifier    | sequence number |
       +-----------------+-----------------+
       |        data (56 bytes)            |   starts with the send time
       |             ...                   |
```

| Field | Value | Why |
|---|---|---|
| type | `ICMP_ECHO` (8) | "are you there?" |
| code | 0 | always 0 for echo |
| checksum | computed | the host drops the packet if it is wrong |
| identifier | `getpid() & 0xFFFF` | tells **our** replies apart from other pings |
| sequence | 0, 1, 2... | the `icmp_seq=` of each line |
| data | send time (`struct timeval`) | the reply carries it back: `RTT = now - send time` |

8 bytes of header + 56 bytes of data = **64 bytes**, hence `56 data bytes` and `64 bytes from ...`.

We use `struct icmphdr` from `<netinet/ip_icmp.h>`, cast over the start of the buffer, to fill the
fields by name.

### The checksum (RFC 1071)

1. Set the checksum field to 0.
2. Add the whole packet as 16-bit words (an odd last byte is added alone).
3. Fold the overflow: while the sum is bigger than 16 bits, `sum = (sum & 0xFFFF) + (sum >> 16)`.
4. Invert all the bits: `~sum`.

It is computed **last**, because it covers every byte, the send time included.
To check a packet, compute the checksum over the whole packet: a valid packet gives 0.

### Byte order

Numbers bigger than one byte are stored in **network byte order** (big endian) in a packet, while x86
is little endian. Convert them:

- `htons()` (host to network short) before writing a 16-bit field (id, sequence),
- `ntohs()` (network to host short) after reading one.

`type` and `code` are one byte: no conversion. The checksum needs none either, the algorithm works
the same in both orders.

### Raw vs datagram socket

| | `SOCK_RAW` | `SOCK_DGRAM` |
|---|---|---|
| Needs root | yes | no (if `net.ipv4.ping_group_range` allows it) |
| Received data | IP header + ICMP | ICMP only |
| Identifier | ours | replaced by the kernel |
| Used | evaluation (VM, root) | testing without root |

With `SOCK_RAW`, the reply starts with the **IP header**. Its size is in the header itself:
`ihl * 4` bytes (`ihl` counts 4-byte words, usually 5, so 20 bytes). The ICMP header starts right after.
The IP header also holds the **TTL** shown in each reply line.

`t_ping.raw` remembers which socket we got.

### DNS resolution

`getaddrinfo()` turns a hostname or an IP written as text into a binary address (`struct sockaddr_in`).
We ask for IPv4 only (`hints.ai_family = AF_INET`).

- It allocates the result: it must be freed with `freeaddrinfo()`. On failure, nothing is allocated,
  so there is nothing to free.
- We **copy** the address into `t_ping.addr` before freeing.
- `inet_ntop()` turns the binary address back into text, for display.

The subject forbids **reverse** DNS on the replies: the reply lines show the IP, not a name.

### Pointers: `&` or not?

- The variable **is** the thing (`t_ping ping`, `struct timeval now`): pass `&ping`, `&now`.
- The variable is **already a pointer** (`char *packet`, `void *data`): pass it as is.
- A function parameter `char *packet` is a pointer even if the caller has an array:
  `sizeof(packet)` gives 8 there, not 64. Hence the `PACKET_SIZE` constant.

### `static` functions

A function used only in its own file is `static` (`checksum`, `print_help`, `usage_error`,
`is_long_option`). Functions called from other files have their prototype in `ft_ping.h`.

---

## Testing

```sh
./ft_ping                   # missing host operand, exit 64
./ft_ping -x 8.8.8.8        # invalid option -- 'x', exit 64
./ft_ping --foo 8.8.8.8     # unrecognized option '--foo', exit 64
./ft_ping '-?'              # help, exit 0
./ft_ping nothing.invalid   # unknown host, exit 1
./ft_ping 8.8.8.8
./ft_ping google.com
echo $?                     # exit code of the last command
valgrind --leak-check=full ./ft_ping 8.8.8.8
```

Quote `'-?'`: otherwise the shell may expand `?` as a file pattern.

The reference is the **inetutils** `ping`, not the `iputils` one installed by default on Ubuntu/Debian
(`ping -V` tells which one). Install it in the VM with `apt install inetutils-ping`.

## Likely evaluation questions

- **Why root?** Raw sockets let a program build any packet: the kernel reserves them to root (or `CAP_NET_RAW`).
- **How do you recognize your replies?** Type 0 (echo reply) and our identifier (the PID).
- **How is the time measured?** The send time is in the packet data; the reply echoes it back.
- **Why 64 bytes?** 8-byte ICMP header + 56 bytes of data.
- **Why skip `ihl * 4` bytes?** With a raw socket, the IP header comes first and its size can vary.
- **What does `htons` do?** Converts a 16-bit number to network byte order (big endian).
- **What is the TTL?** A counter decremented by each router; at 0 the packet is dropped and an ICMP
  *Time Exceeded* is sent back. `--ttl 1` forces this error (useful to test `-v`).
