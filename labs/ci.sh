#!/bin/sh
# ci.sh — check that every lab is in a sane state: the reference solution passes its tests
# and the untouched starter code does NOT (a starter that passes means the tests check
# nothing). Used by .github/workflows/labs.yml; you can run it locally too.
#
#   labs/ci.sh dsa-c      DSA labs, C version
#   labs/ci.sh dsa-cpp    DSA labs, C++ version (plus ThreadSanitizer for the ring buffer)
#   labs/ci.sh dsa-rust   DSA labs, Rust version (plus clippy on the solutions)
#   labs/ci.sh dsa-python DSA labs, Python version (3.11 or later)
#   labs/ci.sh rtos       RTOS labs on FreeRTOS / bare metal (QEMU mps2-an385)
#   labs/ci.sh zephyr     RTOS labs on Zephyr (needs PYTHON with Zephyr's packages)
#   labs/ci.sh system-design  System design labs (Python 3.11 or later)
#   labs/ci.sh business-analysis  Business analysis SQL lab (Python 3.11 or later)
#   labs/ci.sh ai         AI fundamentals labs (Python 3.11 or later with numpy)
#   labs/ci.sh agents     AI agents in development labs (Python 3.11 or later, standard library)
#   labs/ci.sh concurrency-c     Concurrency labs, C (ThreadSanitizer, plus ASan+UBSan)
#   labs/ci.sh concurrency-cpp   Concurrency labs, C++17 (the same)
#   labs/ci.sh concurrency-rust  Concurrency labs, Rust (plus clippy on the solutions)
#
# Each lab's output goes to a log; it is printed only when the lab is wrong.
set -u
cd "$(dirname "$0")" || exit 1
LOG=${TMPDIR:-/tmp}/labs-ci.$$
fails=0

# Starters that fail to build on purpose. dsa/15-bits-register: tests/test_const.rs evaluates the
# learner's const fns at compile time, so it cannot compile until they work (the page says so).
build_may_fail() {
	case $1 in
	dsa/15-bits-register*) return 0 ;;
	esac
	return 1
}

# check DIR MAKE_ARGS... : SOL=1 must pass, the starter must fail (by failing tests, not by
# failing to build).
check() {
	dir=$1
	shift
	if make -s -C "$dir" "$@" SOL=1 >"$LOG" 2>&1; then
		sol="ok  "
	else
		sol="FAIL"
		fails=$((fails + 1))
		echo "::group::$dir: solution output"
		cat "$LOG"
		echo "::endgroup::"
	fi
	if timeout 120 make -s -C "$dir" "$@" >"$LOG" 2>&1; then
		starter="PASSES (the tests do not catch the unfinished starter)"
		fails=$((fails + 1))
	elif ! build_may_fail "$dir" && grep -Eq '^[^ ]+:[0-9]+:[0-9]+: (fatal )?error:|could not compile' "$LOG"; then
		# A starter must build: the learner starts from failing TESTS, not a compiler error.
		starter="DOES NOT BUILD"
		fails=$((fails + 1))
		echo "::group::$dir: starter build output"
		grep -E 'error' "$LOG" | head -20
		echo "::endgroup::"
	else
		starter="fails, as it should"
	fi
	printf '%-38s solution %s  starter %s\n' "$dir" "$sol" "$starter"
	make -s -C "$dir" clean >/dev/null 2>&1
}

# tsan DIR : the two-thread ring buffer test under ThreadSanitizer, with the solution.
tsan() {
	if make -s -C "$1" tsan SOL=1 >"$LOG" 2>&1; then
		printf '%-38s solution ok  (ThreadSanitizer)\n' "$1"
	else
		fails=$((fails + 1))
		cat "$LOG"
		printf '%-38s solution FAIL (ThreadSanitizer)\n' "$1"
	fi
	make -s -C "$1" clean >/dev/null 2>&1
}

# sanitized DIR TARGET : the solution must also pass another sanitizer build (make TARGET).
sanitized() {
	if make -s -C "$1" "$2" SOL=1 >"$LOG" 2>&1; then
		printf '%-38s solution ok  (make %s)\n' "$1" "$2"
	else
		fails=$((fails + 1))
		cat "$LOG"
		printf '%-38s solution FAIL (make %s)\n' "$1" "$2"
	fi
	make -s -C "$1" clean >/dev/null 2>&1
}

case ${1:-} in
dsa-c)
	for d in dsa/[0-9][0-9]-*/; do check "${d%/}"; done
	tsan dsa/04-ring-buffer
	;;
dsa-cpp)
	for d in dsa/[0-9][0-9]-*/cpp/; do check "${d%/}"; done
	tsan dsa/04-ring-buffer/cpp
	;;
dsa-rust)
	# One Cargo workspace: lint every solution and test first, then check each lab.
	if (cd dsa && cargo clippy --quiet --workspace --all-targets --features sol -- -D warnings) >"$LOG" 2>&1; then
		printf '%-38s ok\n' "dsa (cargo clippy -D warnings)"
	else
		fails=$((fails + 1))
		cat "$LOG"
		printf '%-38s FAIL\n' "dsa (cargo clippy -D warnings)"
	fi
	for d in dsa/[0-9][0-9]-*/rust/; do check "${d%/rust/}" rust; done
	;;
dsa-python)
	for d in dsa/[0-9][0-9]-*/python/; do check "${d%/python/}" python; done
	;;
rtos)
	for d in rtos/[0-9][0-9]-*/; do
		case $d in *zephyr*) continue ;; esac
		check "${d%/}"
	done
	;;
zephyr)
	for d in rtos/[0-9][0-9]-zephyr-*/; do check "${d%/}"; done
	;;
system-design)
	for d in system-design/[0-9][0-9]-*/; do check "${d%/}"; done
	;;
business-analysis)
	for d in business-analysis/[0-9][0-9]-*/; do check "${d%/}"; done
	;;
ai)
	for d in ai/[0-9][0-9]-*/; do check "${d%/}"; done
	;;
agents)
	for d in agents/[0-9][0-9]-*/; do check "${d%/}"; done
	# The worked example has no starter: only check that its story still plays out as told.
	# Same for the recorded runs: the code they wrote must still score as the lesson says.
	for d in agents/worked-example agents/recorded-session; do
		if make -s -C "$d" test >"$LOG" 2>&1; then
			printf '%-38s ok\n' "$d"
		else
			fails=$((fails + 1))
			cat "$LOG"
		fi
	done
	;;
concurrency-c)
	# make (the default) builds with ThreadSanitizer: a data race fails the lab.
	for d in concurrency/[0-9][0-9]-*/; do
		check "${d%/}"
		sanitized "${d%/}" asan
	done
	;;
concurrency-cpp)
	for d in concurrency/[0-9][0-9]-*/cpp/; do
		check "${d%/}"
		sanitized "${d%/}" asan
	done
	;;
concurrency-rust)
	if (cd concurrency && cargo clippy --quiet --workspace --all-targets --features sol -- -D warnings) >"$LOG" 2>&1; then
		printf '%-38s ok\n' "concurrency (cargo clippy -D warnings)"
	else
		fails=$((fails + 1))
		cat "$LOG"
		printf '%-38s FAIL\n' "concurrency (cargo clippy -D warnings)"
	fi
	for d in concurrency/[0-9][0-9]-*/rust/; do check "${d%/rust/}" rust; done
	;;
*)
	echo "usage: $0 dsa-c | dsa-cpp | dsa-rust | dsa-python | rtos | zephyr | system-design | business-analysis | ai | agents | concurrency-c | concurrency-cpp | concurrency-rust" >&2
	exit 2
	;;
esac

rm -f "$LOG"
if [ "$fails" -ne 0 ]; then
	echo "$fails problem(s)"
	exit 1
fi
echo "all labs ok"
