# ft_ping

A re-implementation of the `ping` command in C, using the **inetutils-2.0** `ping` as reference.
42 school project, *system & network* branch.

> **Status: work in progress.** Done: parsing, DNS resolution, socket, one echo request per
> second, reply lines with the round-trip time, Ctrl+C and statistics.
> ICMP errors (TTL exceeded, unreachable) are reported, not yet tested as root.
> Still to do: the `-v` dump of ICMP errors, then the comparison
> with inetutils in the VM (help text, messages, exit codes).

Example:

```
$ sudo ./ft_ping google.com
PING google.com (142.250.201.14): 56 data bytes
64 bytes from 142.250.201.14: icmp_seq=0 ttl=117 time=14.092 ms
64 bytes from 142.250.201.14: icmp_seq=1 ttl=117 time=13.938 ms
64 bytes from 142.250.201.14: icmp_seq=2 ttl=117 time=14.018 ms
^C--- google.com ping statistics ---
3 packets transmitted, 3 packets received, 0% packet loss
round-trip min/avg/max/stddev = 13.938/14.016/14.092/0.063 ms
```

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
| `-v`, `--verbose` | verbose output: the header line also shows our identifier (`id 0x1234 = 4660`); ICMP errors in detail (to do) |
| `-?`, `--help` | print the help and exit |

`HOST` is an IPv4 address (`8.8.8.8`) or a hostname (`google.com`).

### Exit codes

| Code | When |
|---|---|
| `0` | at least one reply received, or `-?` |
| `1` | no reply at all, unknown host, or the socket cannot be opened |
| `64` | usage error: invalid option, missing host (`EX_USAGE`) |

---

## How it works

```
main
 ├─ parse_args        read options and host                      parse.c
 ├─ resolve_host      hostname -> IPv4 address                   resolve.c
 ├─ create_socket     open the ICMP socket                       socket.c
 ├─ print "PING google.com (142.250.x.x): 56 data bytes"
 ├─ signal(SIGINT)    Ctrl+C only sets a flag                    main.c
 ├─ loop until Ctrl+C
 │   ├─ send_packet   build + send one echo request              send.c, packet.c
 │   ├─ wait_replies  listen until 1 s has passed since sending  main.c
 │   │   └─ recv_packet  receive, check, print, update stats     recv.c
 │   │       └─ is_our_error  an ICMP error about our packet?    recv.c
 │   └─ seq++
 ├─ print_stats       loss, min/avg/max/stddev                   stats.c
 └─ close the socket
```

Everything the program needs is kept in one structure, `t_ping` (see `src/ft_ping.h`), passed as a
pointer to every function.

### Files

| File | Role |
|---|---|
| `src/ft_ping.h` | includes, constants, `t_ping`, prototypes |
| `src/main.c` | the order of the steps, the main loop, Ctrl+C, `wait_replies` |
| `src/parse.c` | command line parsing, help, usage errors |
| `src/resolve.c` | DNS resolution with `getaddrinfo` |
| `src/socket.c` | socket creation (raw, or datagram fallback) |
| `src/packet.c` | echo request building and checksum |
| `src/send.c` | sending with `sendto` |
| `src/recv.c` | receiving with `recvfrom`, checking the reply, printing the line, updating the stats, ICMP errors |
| `src/stats.c` | the statistics printed at the end |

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

### Round-trip time

`build_packet` copies the send time (`gettimeofday`) at the start of the data. The host sends the
data back unchanged, so `recv_packet` reads it at `(char *)icmp + 8` and computes:

```c
rtt = (now.tv_sec - sent.tv_sec) * 1000.0 + (now.tv_usec - sent.tv_usec) / 1000.0;  // in ms
```

- The `(char *)` cast matters: `icmp + 8` would move 8 whole `struct icmphdr` (64 bytes), not 8 bytes.
- `1000.0` (not `1000`) forces a floating point division, to keep the decimals (`%.3f`).
- Nothing has to be remembered per packet, and a late reply still gets its right time.

### One request per second: `wait_replies`

After each request, `wait_replies` listens for replies until 1 second has passed since it was sent,
then the loop sends the next one: a request leaves every second, whether the host answers or not.

`recvfrom` would wait forever for a host that never answers, so before each call the receive
timeout (`SO_RCVTIMEO`, set with `setsockopt`) is set to the time **left** in that second.
On timeout `recvfrom` returns -1 with `errno == EAGAIN`: not an error, just no reply.

`struct timeval` must keep `tv_usec` below 1 000 000: one full second is `{1, 0}`, not `{0, 1000000}`
(`setsockopt` refuses it, and the socket would then have no timeout at all).

### Ctrl+C

Ctrl+C sends the `SIGINT` signal, which kills a program by default. `signal(SIGINT, handle_sigint)`
replaces that: the handler only sets a flag, and the main loop stops, prints the statistics and closes
the socket.

- The flag is a global: the system calls the handler with the signal number only, it can't get `t_ping`.
- `volatile`: the compiler must re-read it every time, it changes "behind its back".
- `sig_atomic_t`: written in one go, even if the signal arrives in the middle.
- If the signal interrupts `recvfrom`, it returns -1 with `errno == EINTR`: not an error either.

### ICMP errors

When our packet can't reach the host, a **router** on the way answers with an ICMP error instead:

| Type | Name | When |
|---|---|---|
| 11 `ICMP_TIME_EXCEEDED` | Time Exceeded | the TTL reached 0 on the way |
| 3 `ICMP_DEST_UNREACH` | Destination Unreachable | the router can't reach the destination (the `code` says why) |

Like a letter "returned to sender" with a photocopy of the envelope, the error **carries a copy of
the start of our packet**: our IP header + the first 8 bytes of our ICMP (type, code, checksum, id,
sequence). That copy tells which ping it is about. With a raw socket, `buf` holds:

```
 0 - 19   IP header of the router's message
20 - 27   ICMP error: type 11, code 0, checksum, 4 unused bytes   <- icmp
28 - 47   copy of OUR IP header                                    <- (char *)icmp + 8
48 - 55   copy of OUR ICMP: type 8, code, checksum, id, seq        <- + inner ihl * 4
```

`is_our_error` goes down to that copy and checks: echo request (type 8) and our identifier.
It checks the length first (`8 + 20 + 8`, then again with the real size of the copied IP header):
a short or broken message must never make us read past what was received.

The line shows the **router** (`from`), not the target, and the text of the error:

```
36 bytes from 192.168.1.1: Time to live exceeded
```

An error is not a reply: no time, and it is not counted as received.
Errors only reach a raw socket: with the datagram fallback, the kernel keeps them.

### Statistics

During the loop we only keep counters and running sums, never the list of all the times:

| Kept | Gives |
|---|---|
| `transmitted`, `received` | `loss = (transmitted - received) * 100 / transmitted` (integer %, like inetutils) |
| `min`, `max` | updated at each reply; the first reply is always the min |
| `sum` | `avg = sum / received` |
| `sumsq` (sum of `rtt * rtt`) | `stddev = sqrt(sumsq / received - avg * avg)` |

- The standard deviation tells how regular the times are (close to 0: all nearly the same).
- Floating point rounding can make the variance a tiny negative number, and `sqrt` of it gives
  `-nan`: it is set back to 0.
- With no reply, there is no `round-trip` line (and no division by 0).
- `sqrt` needs `<math.h>` and `-lm` when linking.

---

## Testing

```sh
./ft_ping                   # missing host operand, exit 64
./ft_ping -x 8.8.8.8        # invalid option -- 'x', exit 64
./ft_ping --foo 8.8.8.8     # unrecognized option '--foo', exit 64
./ft_ping '-?'              # help, exit 0
./ft_ping nothing.invalid   # unknown host, exit 1
./ft_ping 8.8.8.8            # Ctrl+C after a few lines: statistics
./ft_ping -v google.com     # header line with ", id 0x... = ..."
./ft_ping 10.255.255.1      # host that never answers: 100% packet loss, still 1 request/second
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
- **What happens on Ctrl+C?** The `SIGINT` handler sets a flag; the loop ends, statistics, `close`.
- **Why `volatile sig_atomic_t`?** Changed by the handler at any time: read again each time, written in one go.
- **What if the host never answers?** `recvfrom` has a timeout (the time left in the current second),
  so one request still leaves every second and Ctrl+C is never blocked.
- **How is the standard deviation computed?** `sqrt(mean of the squares - square of the mean)`.
- **How do you know an ICMP error is about your ping?** It carries a copy of our IP header + the first
  8 bytes of our ICMP: we check that copy is an echo request with our identifier.
- **Why check the length before reading the copy?** A short message would make us read past the data received.
- **What is the TTL?** A counter decremented by each router; at 0 the packet is dropped and an ICMP
  *Time Exceeded* is sent back. `--ttl 1` forces this error (useful to test `-v`).
