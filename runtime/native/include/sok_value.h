#ifndef SOK_VALUE_H
#define SOK_VALUE_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SokRuntime SokRuntime;
typedef struct SokObject SokObject;

typedef enum {
    SOK_VALUE_NULL = 0,
    SOK_VALUE_BOOL,
    SOK_VALUE_NUMBER,
    SOK_VALUE_OBJECT
} SokValueType;

typedef enum {
    SOK_OBJECT_STRING = 1
} SokObjectType;

typedef struct {
    SokValueType type;
    union {
        bool boolean;
        double number;
        SokObject *object;
    } as;
} SokValue;

/* Runtime owns every heap object created through this API. */
SokRuntime *sok_runtime_new(void);
void sok_runtime_destroy(SokRuntime *runtime);

SokValue sok_null(void);
SokValue sok_bool(bool value);
SokValue sok_number(double value);

/* Copies length bytes. Embedded NUL bytes are supported. Returns null on failure. */
SokValue sok_string(SokRuntime *runtime, const char *bytes, size_t length);

/*
 * Explicit root stack for values held by native C code across allocations.
 * Push each managed value before an operation that may collect, then pop the
 * same number of roots when those values are no longer needed. Pop fails if
 * count exceeds the current root depth. Root operations do not allocate
 * managed objects and are safe to use between GC cycles.
 */
bool sok_root_push(SokRuntime *runtime, SokValue value);
bool sok_root_pop(SokRuntime *runtime, size_t count);

/* Performs a full mark-and-sweep cycle and returns the number of objects freed. */
size_t sok_gc_collect(SokRuntime *runtime);
size_t sok_runtime_object_count(const SokRuntime *runtime);

SokValueType sok_value_type(SokValue value);
bool sok_value_as_bool(SokValue value, bool *out);
bool sok_value_as_number(SokValue value, double *out);
bool sok_value_as_string(SokValue value, const char **bytes, size_t *length);
SokObjectType sok_object_type(SokValue value);

#ifdef __cplusplus
}
#endif

#endif
