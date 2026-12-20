// CCS C type equivalents for testing on a PC (gcc).
// int16 is a signed short here; the values used in the tests fit in that range.
#include <stdio.h>
#define int1  _Bool
#define int8  char          /* compiled with -funsigned-char -> unsigned like CCS */
#define int16 short
#define int32 long
#define TRUE  1
#define FALSE 0
