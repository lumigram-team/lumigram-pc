#!/usr/bin/env bash
# Reports the state of the Lumigram Desktop local build without waiting.
#
# Usage:
#   tools/build-status.sh [log-path]
#
# Exit codes:
#   0 - build passed
#   1 - build failed
#   2 - build is still running
#   3 - state is unknown (no log yet)

set -u

log="${1:-/root/lumigram_release_build.log}"
project="${LUMIGRAM_PC_DIR:-/root/lumigram-pc}"

if ps -e -o args= 2>/dev/null | grep -q '[c]make --build out'; then
	echo "RUNNING: build is still in progress"
	echo "log: $log"
	tail -n 1 "$log" 2>/dev/null
	exit 2
fi

if [ ! -f "$log" ]; then
	echo "UNKNOWN: no build log at $log"
	exit 3
fi

if grep -q 'BUILD_EXIT=0' "$log"; then
	echo "PASS: build finished successfully"
	binary="$project/out/Release/Telegram"
	if [ -f "$binary" ]; then
		printf 'binary: %s (%s bytes)\n' "$binary" "$(stat -c %s "$binary")"
	else
		echo "warning: BUILD_EXIT=0 but $binary is missing"
	fi
	tail -n 1 "$log"
	exit 0
fi

if grep -qE 'BUILD_EXIT=[1-9]' "$log"; then
	echo "FAILED: build stopped"
	echo "log: $log"
	echo '--- errors ---'
	grep -nE 'error:|FAILED:' "$log" | tail -n 25
	echo '--- tail ---'
	tail -n 15 "$log"
	exit 1
fi

echo "UNKNOWN: build log has no final status yet"
tail -n 3 "$log"
exit 3
