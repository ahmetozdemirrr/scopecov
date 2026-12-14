/* Stands in for a target without a file system: it runs one case of both()
 * per "boot" and sends its counters back through target/scopecov_target.c,
 * as text on the console or, given a file name, as a binary stream there.
 * Compiled without --coverage; both.c with --coverage -fprofile-info-section. */
#include "scopecov_target.h"

#include <stdio.h>
#include <string.h>

int both(int a, int b);

static void put_char(char c, void *context) { fputc(c, (FILE *)context); }

static void write_bytes(const void *data, unsigned size, void *context) {
    fwrite(data, 1, size, (FILE *)context);
}

int main(int argc, char **argv) {
    const char *name = argc > 1 ? argv[1] : "";
    /* Start-up code that the case must not be credited with. */
    both(1, 1);
    scopecov_reset();

    if (strcmp(name, "true true") == 0) {
        both(1, 1);
    } else if (strcmp(name, "false true") == 0) {
        both(0, 1);
    } else if (strcmp(name, "true false") == 0) {
        both(1, 0);
    }

    if (argc > 2) {
        FILE *file = fopen(argv[2], "wb");
        if (!file) {
            return 2;
        }
        scopecov_dump(write_bytes, file);
        fclose(file);
    } else {
        printf("console noise before the dump\n");
        scopecov_dump_text(put_char, stdout);
    }
    return 0;
}
