#!/bin/sh
# Strips CCS-only lines (#fuses, #use, #int_..., #device) and checks the remaining
# C code with gcc. The real build must still be done with CCS C.
# CCS's printf(lcd_putc, ...) form is not standard C, so it is replaced for the check.
set -e
cd "$(dirname "$0")/../src"
TMP=$(mktemp -d)
for f in *.c *.h; do
  sed -e '/^#fuses/d' -e '/^#use/d' -e '/^#device/d' -e '/^#int_/d' \
      -e '/^#include <16F877.h>/d' -e '/^#include <lcd.c>/d' -e '/^#include <stdlib.h>/d' \
      -e 's/printf(lcd_putc, */lcdprintf(/g' "$f" > "$TMP/$f"
done
cat > "$TMP/prefix.h" <<'H'
#include "ccs_stub.h"
#include <stdarg.h>
static void lcdprintf(const char *f, ...){ (void)f; }
H
gcc -fsyntax-only -Wall -Wno-unused-function -Wno-main -Wno-char-subscripts -Wno-format -funsigned-char \
    -I"$(dirname "$0")/../test" -I"$TMP" -include "$TMP/prefix.h" "$TMP/main.c"
rm -rf "$TMP"
echo "Syntax check: OK"
