#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
extern char slot[] __asm__("_GLOBAL_OFFSET_TABLE_");
int main(void) {
    void **got = (void **)slot;
    /* slots 0-2 are reserved, function slots start at 3 */
    void *before = got[3];
    puts("one");
    void *after = got[3];
    puts("two");
    printf("before first call: %p\nafter first call:  %p\nafter second call: %p\n", before, after, got[3]);
    exit(0);
}
