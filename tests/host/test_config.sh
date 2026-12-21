#!/bin/sh
# host test: values come from config/conn_config.h or the defaults; mistakes stop the build
set -e
cd "$(dirname "$0")"
T=/tmp/conn_values_test; rm -rf $T && mkdir -p $T/none $T/set $T/bad $T/tpl
SRC=../../src
cat > $T/m.c <<'C'
#include <stdio.h>
#include "conn_config_load.h"
int main(void) { printf("%d %d %d %d %d %d %d %d\n", CONN_HUNT_SECONDS, CONN_HUNT_ADV_MIN_MS, CONN_HUNT_ADV_MAX_MS,
	CONN_PROFILE_0_DEVICE, CONN_PROFILE_1_DEVICE, CONN_PROFILE_2_DEVICE, CONN_PROFILE_3_DEVICE, CONN_PROFILE_4_DEVICE); return 0; }
C
CC="cc -std=gnu11 -Wall -Wextra -Werror -I$SRC"
$CC -I$T/none -o $T/a $T/m.c && [ "$($T/a)" = "60 30 60 0 0 0 0 0" ] || { echo "FAIL: defaults"; exit 1; }
printf '#define CONN_HUNT_SECONDS 20\n#define CONN_HUNT_ADV_MIN_MS 25\n#define CONN_HUNT_ADV_MAX_MS 40\n#define CONN_PROFILE_4_DEVICE CONN_DEV_CALIPER\n#define CONN_PROFILE_3_DEVICE CONN_DEV_NUMPAD\n' > $T/set/conn_config.h
$CC -I$T/set -o $T/b $T/m.c && [ "$($T/b)" = "20 25 40 0 0 0 2 1" ] || { echo "FAIL: config values"; exit 1; }
cp ../../conn_config.h $T/tpl/ && $CC -I$T/tpl -o $T/c $T/m.c && [ "$($T/c)" = "60 30 60 0 0 1 0 0" ] || { echo "FAIL: template values"; exit 1; }
for v in "CONN_HUNT_SECONDS 4000" "CONN_HUNT_SECONDS -1" "CONN_HUNT_ADV_MIN_MS 10" "CONN_HUNT_ADV_MAX_MS 20" "CONN_PROFILE_1_DEVICE 5"; do
	echo "#define $v" > $T/bad/conn_config.h
	if $CC -I$T/bad -o /dev/null $T/m.c 2>$T/e; then echo "FAIL: $v accepted"; exit 1; fi
	grep -q "must be" $T/e || { echo "FAIL: no clear message for $v"; exit 1; }
done
echo "conn values: ok"
