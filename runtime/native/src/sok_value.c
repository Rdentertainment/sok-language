#include "sok_value.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct SokObject {
    SokObjectType type;
    struct SokObject *next;
};

typedef struct {
    SokObject base;
    size_t length;
    char bytes[];
} SokStringObject;

struct SokRuntime {
    SokObject *objects;
};

static SokValue value_with_type(SokValueType type) {
    SokValue value = {0};
    value.type = type;
    return value;
}

SokRuntime *sok_runtime_new(void) {
    return (SokRuntime *)calloc(1, sizeof(SokRuntime));
}

void sok_runtime_destroy(SokRuntime *runtime) {
    if (runtime == NULL) {
        return;
    }

    SokObject *object = runtime->objects;
    while (object != NULL) {
        SokObject *next = object->next;
        free(object);
        object = next;
    }
    free(runtime);
}

SokValue sok_null(void) {
    return value_with_type(SOK_VALUE_NULL);
}

SokValue sok_bool(bool boolean) {
    SokValue value = value_with_type(SOK_VALUE_BOOL);
    value.as.boolean = boolean;
    return value;
}

SokValue sok_number(double number) {
    SokValue value = value_with_type(SOK_VALUE_NUMBER);
    value.as.number = number;
    return value;
}

SokValue sok_string(SokRuntime *runtime, const char *bytes, size_t length) {
    if (runtime == NULL || (bytes == NULL && length != 0U)) {
        return sok_null();
    }
    if (length > SIZE_MAX - sizeof(SokStringObject) - 1U) {
        return sok_null();
    }

    SokStringObject *string =
        (SokStringObject *)malloc(sizeof(SokStringObject) + length + 1U);
    if (string == NULL) {
        return sok_null();
    }

    string->base.type = SOK_OBJECT_STRING;
    string->base.next = runtime->objects;
    string->length = length;
    if (length != 0U) {
        memcpy(string->bytes, bytes, length);
    }
    string->bytes[length] = '\0';
    runtime->objects = &string->base;

    SokValue value = value_with_type(SOK_VALUE_OBJECT);
    value.as.object = &string->base;
    return value;
}

SokValueType sok_value_type(SokValue value) {
    return value.type;
}

bool sok_value_as_bool(SokValue value, bool *out) {
    if (value.type != SOK_VALUE_BOOL || out == NULL) {
        return false;
    }
    *out = value.as.boolean;
    return true;
}

bool sok_value_as_number(SokValue value, double *out) {
    if (value.type != SOK_VALUE_NUMBER || out == NULL) {
        return false;
    }
    *out = value.as.number;
    return true;
}

bool sok_value_as_string(SokValue value, const char **bytes, size_t *length) {
    if (value.type != SOK_VALUE_OBJECT || value.as.object == NULL ||
        value.as.object->type != SOK_OBJECT_STRING ||
        bytes == NULL || length == NULL) {
        return false;
    }

    const SokStringObject *string = (const SokStringObject *)value.as.object;
    *bytes = string->bytes;
    *length = string->length;
    return true;
}

SokObjectType sok_object_type(SokValue value) {
    if (value.type != SOK_VALUE_OBJECT || value.as.object == NULL) {
        return (SokObjectType)0;
    }
    return value.as.object->type;
}
