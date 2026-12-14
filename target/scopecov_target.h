/* scopecov target helper: get gcov data out of a target without a file
 * system (a board, an emulator), as a stream that scopecov turns back into
 * .gcda files. See target/README.md.
 *
 * Requirements: GCC >= 12; the code under test compiled with
 * --coverage -fprofile-info-section; the link given gcov_info.ld (ELF) or
 * gcov_info_pe.ld (PE/COFF); this file compiled WITHOUT --coverage. */
#ifndef SCOPECOV_TARGET_H
#define SCOPECOV_TARGET_H

#ifdef __cplusplus
extern "C" {
#endif

/* Receives the stream in pieces, in order. */
typedef void (*scopecov_write_fn)(const void *data, unsigned size, void *context);

/* Writes the counters of every instrumented object as one binary stream:
 * store it in a file under scopecov's {out} directory. */
void scopecov_dump(scopecov_write_fn write, void *context);

/* Writes the same stream as text for a console or serial line:
 * "scopecov-stream-begin", lines of hex, "scopecov-stream-end", each line
 * ending in '\n'. scopecov finds it in a test's output, or in a fetched log. */
void scopecov_dump_text(void (*put_char)(char c, void *context), void *context);

/* Sets every counter to zero, e.g. between two tests that share one boot. */
void scopecov_reset(void);

#ifdef __cplusplus
}
#endif

#endif
