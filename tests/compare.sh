#!/bin/bash
# Compare ft_ping with the system ping on the cases of the evaluation sheet.
# Run it as root, from the repository: sudo ./tests/compare.sh [path of the reference ping]
# What changes from one run to another is replaced by X before comparing:
# times, identifier, IP id and checksum in the -v dump. The round-trip line is ignored,
# like during the evaluation.

REF=${1:-ping}
FT=./ft_ping
WAIT=1.5	# seconds before Ctrl+C: 2 packets (0 s and ~1.1 s), far from a 3rd one
		# (the VM clock is irregular: a packet every 1.02 to 1.2 s)
OK=0
KO=0

# Replace the program names (with or without a path) and the parts that change at each run
normalize()
{
	sed -E \
		-e 's#^[^ :]*ping: #PROG: #' \
		-e "s#'[^ ']*ping #'PROG #g" \
		-e 's#^Usage: [^ ]*ping #Usage: PROG #' \
		-e 's/time=[0-9.]+ ms/time=X ms/' \
		-e 's/id 0x[0-9a-f]+ = [0-9]+/id X = X/' \
		-e 's/id 0x[0-9a-f]{4}/id X/' \
		-e 's/^ (45[0-9a-f]{2} [0-9a-f]{4}) [0-9a-f]{4} (4000 [0-9a-f]{4}) [0-9a-f]{4}/ \1 X \2 X/' \
		-e 's/^( 4  5  [0-9a-f]{2} [0-9a-f]{4}) [0-9a-f]{4}(   2 0000  [0-9a-f]{2}  01) [0-9a-f]{4}/\1 X\2 X/' \
		-e '/^round-trip/d'
}

# run_case NAME TIMEOUT ARGS...: run both programs, compare output and exit code
run_case()
{
	local name=$1 limit=$2
	shift 2
	if [ "$limit" = 0 ]; then
		"$REF" "$@" > /tmp/cmp_ref 2>&1; echo "exit $?" >> /tmp/cmp_ref
		"$FT" "$@" > /tmp/cmp_ft 2>&1; echo "exit $?" >> /tmp/cmp_ft
	else
		# --preserve-status: the exit code of the program, not 124
		timeout --preserve-status -s INT "$limit" "$REF" "$@" > /tmp/cmp_ref 2>&1
		echo "exit $?" >> /tmp/cmp_ref
		timeout --preserve-status -s INT "$limit" "$FT" "$@" > /tmp/cmp_ft 2>&1
		echo "exit $?" >> /tmp/cmp_ft
	fi
	if diff <(normalize < /tmp/cmp_ref) <(normalize < /tmp/cmp_ft) > /tmp/cmp_diff; then
		echo "OK  $name"
		OK=$((OK + 1))
	else
		echo "KO  $name   (< system ping, > ft_ping)"
		sed 's/^/      /' /tmp/cmp_diff
		KO=$((KO + 1))
	fi
}

if [ "$(id -u)" != 0 ]; then
	echo "Run it as root (the evaluation is done as root)."
	exit 1
fi
make -s || exit 1
echo "Reference: $REF"
echo

echo "== Arguments"
run_case "no argument"            0
run_case "-?"                     0 '-?'
run_case "--help"                 0 --help
run_case "-h"                     0 -h 8.8.8.8
run_case "-x"                     0 -x 8.8.8.8
run_case "--foo"                  0 --foo 8.8.8.8
run_case "-- only"                0 --
run_case "--ttl=0"                0 --ttl=0 8.8.8.8
run_case "--ttl=300"              0 --ttl=300 8.8.8.8
run_case "--ttl=abc"              0 --ttl=abc 8.8.8.8
run_case "--ttl without value"    0 --ttl
run_case "--ve (ambiguous)"       0 --ve 8.8.8.8
run_case "--t (ambiguous)"        0 --t 8.8.8.8
run_case "--i (ambiguous)"        0 --i 8.8.8.8
run_case "--p (ambiguous)"        0 --p 8.8.8.8
run_case "--he (help)"            0 --he
run_case "--verbose=1"            0 --verbose=1 8.8.8.8
run_case "--help=1"               0 --help=1

echo "== Bonus: -w, -T, -r, -s"
for a in "-w" "-w abc" "-w 0" "-w -1" "-w -0" "-w 2147483648" "-w1v" "--timeout" \
	"-T" "-T abc" "-T -1" "-T 256" "--tos" "--ttl=-5" "--ignore-routing=1" \
	"-s" "-s abc" "-s -1" "-s 65400" "--size"; do
	run_case "$a" 0 $a 8.8.8.8
done
# -w stops without waiting for the last reply: on 127.0.0.1, because the
# VirtualBox NAT sometimes delays or mixes up the replies from 8.8.8.8
run_case "-w 2"                   4 -w 2 127.0.0.1
run_case "-vw2"                   4 -vw2 127.0.0.1
run_case "--timeout=2 no answer"  4 --timeout=2 10.255.255.1
run_case "-T 16 -w 1"             4 -T 16 -w 1 127.0.0.1
run_case "-s 0 (no time)"         4 -s 0 -w 1 127.0.0.1
run_case "-s 8 (no time)"         4 -s 8 -w 1 127.0.0.1
run_case "--size=16"              4 --size=16 -w 1 127.0.0.1
run_case "-s 65399"               4 -s 65399 -w 1 127.0.0.1
run_case "-s 100 dump"            4 -s 100 -v --ttl 1 -w 1 8.8.8.8
run_case "--tos=16 dump"          4 --tos=16 -v --ttl 1 -w 1 8.8.8.8
run_case "-r 8.8.8.8 (refused)"   4 -r 8.8.8.8
run_case "-r 10.0.2.2 (local)"    4 -r -w 1 10.0.2.2
run_case "-r 127.0.0.1"           4 -r -w 1 127.0.0.1

echo "== Hostname"
run_case "bad hostname"           0 nexistepas.invalid
run_case "-v bad hostname"        0 -v nexistepas.invalid
run_case "good hostname"          $WAIT google.com
run_case "-v good hostname"       $WAIT -v google.com

echo "== IP"
run_case "good ip"                $WAIT 8.8.8.8
run_case "--verb --tt=64"         $WAIT --verb --tt=64 8.8.8.8
run_case "-v good ip"             $WAIT -v 8.8.8.8
run_case "bad ip (no answer)"     $WAIT 10.255.255.1
run_case "-v bad ip (no answer)"  $WAIT -v 10.255.255.1
run_case "localhost"              $WAIT 127.0.0.1

echo "== ICMP errors"
run_case "--ttl 1"                $WAIT --ttl 1 8.8.8.8
run_case "-v --ttl 1 (dump)"      $WAIT -v --ttl 1 8.8.8.8
run_case "broadcast"              $WAIT 255.255.255.255

echo
echo "$OK OK, $KO KO"
rm -f /tmp/cmp_ref /tmp/cmp_ft /tmp/cmp_diff
