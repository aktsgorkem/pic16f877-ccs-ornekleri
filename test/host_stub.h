// Bilgisayarda (gcc) test için CCS tiplerinin karşılıkları.
// int16 burada işaretli short; testlerdeki değerler bu aralıkta kalıyor.
#include <stdio.h>
#define int1  _Bool
#define int8  char          /* -funsigned-char ile derlenir -> CCS gibi işaretsiz */
#define int16 short
#define int32 long
#define TRUE  1
#define FALSE 0
