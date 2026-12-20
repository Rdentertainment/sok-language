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

SokValueType sok_value_type(SokValue value);
bool sok_value_as_bool(SokValue value, bool *out);
bool sok_value_as_number(SokValue value, double *out);
bool sok_value_as_string(SokValue value, const char **bytes, size_t *length);
SokObjectType sok_object_type(SokValue value);

#ifdef __cplusplus
}
#endif

#endif
