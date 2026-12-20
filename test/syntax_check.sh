#!/bin/sh
# CCS'ye özel satırları (#fuses, #use, #int_..., #device) atıp kalan C kodunu gcc ile
# söz dizimi açısından kontrol eder. Gerçek derleme için CCS C kullanılmalıdır.
# CCS'deki printf(lcd_putc, ...) yazımı standart C'de yok, bu yüzden kontrol dışında tutulur.
set -e
cd "$(dirname "$0")/../src"
TMP=$(mktemp -d)
for f in *.c *.h; do
  sed -e '/^#fuses/d' -e '/^#use/d' -e '/^#device/d' -e '/^#int_/d' \
      -e '/^#include <16F877.h>/d' -e '/^#include <lcd.c>/d' -e '/^#include <stdlib.h>/d' \
      -e 's/printf(lcd_putc, */lcdprintf(/g' "$f" > "$TMP/$f"
done
cat > "$TMP/onek.h" <<'H'
#include "ccs_stub.h"
#include <stdarg.h>
static void lcdprintf(const char *f, ...){ (void)f; }
H
gcc -fsyntax-only -Wall -Wno-unused-function -Wno-main -Wno-char-subscripts -Wno-format -funsigned-char \
    -I"$(dirname "$0")/../test" -I"$TMP" -include "$TMP/onek.h" "$TMP/main.c"
rm -rf "$TMP"
echo "Soz dizimi kontrolu: OK"
