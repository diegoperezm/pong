#!/bin/sh
set -eu

CC=${CC:-cc}
CFLAGS="-std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror"

"$CC" $CFLAGS -Itests/stubs/include -Itests/include -I. \
    -fsyntax-only app.c render.c simulation.c events.c rng.c

echo "replacement source syntax checks passed"
