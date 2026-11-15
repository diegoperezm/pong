#!/bin/sh
set -eu

CC=${CC:-cc}
CFLAGS="-std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror"

"$CC" $CFLAGS -Itests/include -I. \
    tests/simulation_test.c simulation.c events.c rng.c \
    -o tests/simulation_test

./tests/simulation_test
