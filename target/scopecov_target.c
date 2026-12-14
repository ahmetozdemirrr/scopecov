/* scopecov target helper; see scopecov_target.h. Compile without --coverage. */
#include "scopecov_target.h"

#if !defined(__GNUC__) || __GNUC__ < 12
#error "scopecov_target.c needs GCC 12 or newer (__gcov_info_to_gcda)"
#endif

/* Counter kinds of struct gcov_info, as in GCC's gcov-counter.def. */
#if __GNUC__ <= 13
#define SCOPECOV_GCOV_COUNTERS 8
#elif __GNUC__ == 14
#define SCOPECOV_GCOV_COUNTERS 9
#elif __GNUC__ <= 16
#define SCOPECOV_GCOV_COUNTERS 10
#else
#error "check SCOPECOV_GCOV_COUNTERS against gcc/gcov-counter.def of this GCC"
#endif

/* The layout of libgcc/libgcov.h (GCC 12 to 16), needed by scopecov_reset. */
#if __SIZEOF_LONG_LONG__ > 4
typedef long long scopecov_gcov_type;
#else
typedef long scopecov_gcov_type;
#endif
typedef unsigned scopecov_gcov_unsigned;

struct gcov_info;

struct scopecov_ctr_info {
    scopecov_gcov_unsigned num;
    scopecov_gcov_type *values;
};

struct scopecov_fn_info {
    const struct gcov_info *key;
    scopecov_gcov_unsigned ident;
    scopecov_gcov_unsigned lineno_checksum;
    scopecov_gcov_unsigned cfg_checksum;
    struct scopecov_ctr_info ctrs[1];
};

struct scopecov_info {
    scopecov_gcov_unsigned version;
    struct gcov_info *next;
    scopecov_gcov_unsigned stamp;
    scopecov_gcov_unsigned checksum;
    const char *filename;
    void (*merge[SCOPECOV_GCOV_COUNTERS])(scopecov_gcov_type *, scopecov_gcov_unsigned);
    scopecov_gcov_unsigned n_functions;
    const struct scopecov_fn_info *const *functions;
};

/* From the linker script: the .gcov_info section, an array of pointers. */
extern const struct gcov_info *const __gcov_info_start[];
extern const struct gcov_info *const __gcov_info_end[];

/* libgcov (GCC >= 12). */
extern void __gcov_info_to_gcda(const struct gcov_info *info,
                                void (*filename_fn)(const char *, void *),
                                void (*dump_fn)(const void *, unsigned, void *),
                                void *(*allocate_fn)(unsigned, void *), void *arg);
extern void __gcov_filename_to_gcfn(const char *filename,
                                    void (*dump_fn)(const void *, unsigned, void *), void *arg);

struct scopecov_sink {
    scopecov_write_fn write;
    void *context;
};

static void scopecov_on_data(const void *data, unsigned size, void *arg) {
    struct scopecov_sink *sink = (struct scopecov_sink *)arg;
    sink->write(data, size, sink->context);
}

static void scopecov_on_filename(const char *filename, void *arg) {
    __gcov_filename_to_gcfn(filename, scopecov_on_data, arg);
}

/* Only value profiling (-fprofile-generate) allocates; --coverage does not. */
static void *scopecov_allocate(unsigned size, void *arg) {
    (void)size;
    (void)arg;
    return 0;
}

void scopecov_dump(scopecov_write_fn write, void *context) {
    struct scopecov_sink sink;
    const struct gcov_info *const *info;
    sink.write = write;
    sink.context = context;
    for (info = __gcov_info_start; info < __gcov_info_end; ++info) {
        __gcov_info_to_gcda(*info, scopecov_on_filename, scopecov_on_data, scopecov_allocate,
                            &sink);
    }
}

struct scopecov_text {
    void (*put_char)(char c, void *context);
    void *context;
    unsigned column;
};

static void scopecov_put_line(struct scopecov_text *text, const char *line) {
    while (*line) {
        text->put_char(*line++, text->context);
    }
    text->put_char('\n', text->context);
}

static void scopecov_put_hex(const void *data, unsigned size, void *arg) {
    static const char digits[] = "0123456789abcdef";
    struct scopecov_text *text = (struct scopecov_text *)arg;
    const unsigned char *bytes = (const unsigned char *)data;
    unsigned i;
    for (i = 0; i < size; ++i) {
        text->put_char(digits[bytes[i] >> 4], text->context);
        text->put_char(digits[bytes[i] & 15], text->context);
        if (++text->column == 32) {
            text->put_char('\n', text->context);
            text->column = 0;
        }
    }
}

void scopecov_dump_text(void (*put_char)(char c, void *context), void *context) {
    struct scopecov_text text;
    text.put_char = put_char;
    text.context = context;
    text.column = 0;
    scopecov_put_line(&text, "scopecov-stream-begin");
    scopecov_dump(scopecov_put_hex, &text);
    if (text.column != 0) {
        put_char('\n', context);
    }
    scopecov_put_line(&text, "scopecov-stream-end");
}

void scopecov_reset(void) {
    const struct gcov_info *const *info;
    for (info = __gcov_info_start; info < __gcov_info_end; ++info) {
        const struct scopecov_info *object = (const struct scopecov_info *)*info;
        scopecov_gcov_unsigned f;
        for (f = 0; f < object->n_functions; ++f) {
            const struct scopecov_fn_info *function = object->functions[f];
            const struct scopecov_ctr_info *counters;
            unsigned kind;
            /* A function shared by several objects (comdat) is counted by
             * the object that is its key, as in libgcov. */
            if (!function || function->key != *info) {
                continue;
            }
            counters = function->ctrs;
            for (kind = 0; kind < SCOPECOV_GCOV_COUNTERS; ++kind) {
                scopecov_gcov_unsigned i;
                if (!object->merge[kind]) {
                    continue;
                }
                for (i = 0; i < counters->num; ++i) {
                    counters->values[i] = 0;
                }
                ++counters;
            }
        }
    }
}
