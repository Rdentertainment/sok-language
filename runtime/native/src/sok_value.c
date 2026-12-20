#include "sok_value.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct SokObject {
    SokObjectType type;
    bool marked;
    struct SokObject *next;
};

typedef struct {
    SokObject base;
    size_t length;
    char bytes[];
} SokStringObject;

struct SokRuntime {
    SokObject *objects;
    size_t object_count;
    SokValue *roots;
    size_t root_count;
    size_t root_capacity;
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
    free(runtime->roots);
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
    if (length > SIZE_MAX - sizeof(SokStringObject) - 1U ||
        runtime->object_count == SIZE_MAX) {
        return sok_null();
    }

    SokStringObject *string =
        (SokStringObject *)malloc(sizeof(SokStringObject) + length + 1U);
    if (string == NULL) {
        return sok_null();
    }

    string->base.type = SOK_OBJECT_STRING;
    string->base.marked = false;
    string->base.next = runtime->objects;
    string->length = length;
    if (length != 0U) {
        memcpy(string->bytes, bytes, length);
    }
    string->bytes[length] = '\0';
    runtime->objects = &string->base;
    runtime->object_count += 1U;

    SokValue value = value_with_type(SOK_VALUE_OBJECT);
    value.as.object = &string->base;
    return value;
}

bool sok_root_push(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL) {
        return false;
    }
    if (runtime->root_count == runtime->root_capacity) {
        size_t new_capacity = runtime->root_capacity == 0U
                                  ? 8U
                                  : runtime->root_capacity * 2U;
        if (new_capacity < runtime->root_capacity ||
            new_capacity > SIZE_MAX / sizeof(SokValue)) {
            return false;
        }
        SokValue *new_roots =
            (SokValue *)realloc(runtime->roots, new_capacity * sizeof(SokValue));
        if (new_roots == NULL) {
            return false;
        }
        runtime->roots = new_roots;
        runtime->root_capacity = new_capacity;
    }
    runtime->roots[runtime->root_count] = value;
    runtime->root_count += 1U;
    return true;
}

bool sok_root_pop(SokRuntime *runtime, size_t count) {
    if (runtime == NULL || count > runtime->root_count) {
        return false;
    }
    runtime->root_count -= count;
    return true;
}

static SokObject *find_object(SokRuntime *runtime, const SokObject *candidate) {
    SokObject *object = runtime->objects;
    while (object != NULL) {
        if (object == candidate) {
            return object;
        }
        object = object->next;
    }
    return NULL;
}

static void mark_value(SokRuntime *runtime, SokValue value) {
    if (value.type != SOK_VALUE_OBJECT || value.as.object == NULL) {
        return;
    }

    SokObject *object = find_object(runtime, value.as.object);
    if (object != NULL) {
        object->marked = true;
    }
}

size_t sok_gc_collect(SokRuntime *runtime) {
    if (runtime == NULL) {
        return 0U;
    }

    for (size_t index = 0U; index < runtime->root_count; index += 1U) {
        mark_value(runtime, runtime->roots[index]);
    }

    size_t reclaimed = 0U;
    SokObject **link = &runtime->objects;
    while (*link != NULL) {
        SokObject *object = *link;
        if (!object->marked) {
            *link = object->next;
            free(object);
            runtime->object_count -= 1U;
            reclaimed += 1U;
        } else {
            object->marked = false;
            link = &object->next;
        }
    }
    return reclaimed;
}

size_t sok_runtime_object_count(const SokRuntime *runtime) {
    return runtime == NULL ? 0U : runtime->object_count;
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
