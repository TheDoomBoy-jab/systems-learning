#include <stdio.h>

static void real_puts(const char *s) { printf("%s\n", s); }

static void find_puts(const char *s);          /* the slow helper */
static void (*got_puts)(const char *) = find_puts;  /* one GOT slot */

static void find_puts(const char *s) {
    printf("[looking up puts...]\n");
    got_puts = real_puts;                      /* fill in the slot */
    got_puts(s);                               /* finish the call */
}

static void plt_puts(const char *s) { got_puts(s); }  /* the PLT stub */

int main(void) {
    plt_puts("one");
    plt_puts("two");
}
