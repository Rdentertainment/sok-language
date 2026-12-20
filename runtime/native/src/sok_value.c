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

typedef struct {
    SokObject base;
    size_t length;
    size_t capacity;
    SokValue *items;
} SokListObject;

struct SokRuntime {
    SokObject *objects;
    size_t object_count;
    SokValue *roots;
    size_t root_count;
    size_t root_capacity;
};

static SokValue make_value(SokValueType type) {
    SokValue value = {0};
    value.type = type;
    return value;
}

static SokObject *find_object(SokRuntime *runtime, const SokObject *candidate) {
    if (runtime == NULL || candidate == NULL) {
        return NULL;
    }
    for (SokObject *object = runtime->objects; object != NULL;
         object = object->next) {
        if (object == candidate) {
            return object;
        }
    }
    return NULL;
}

static void free_object(SokObject *object) {
    if (object->type == SOK_OBJECT_LIST) {
        free(((SokListObject *)object)->items);
    }
    free(object);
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
        free_object(object);
        object = next;
    }
    free(runtime->roots);
    free(runtime);
}

SokValue sok_null(void) {
    return make_value(SOK_VALUE_NULL);
}

SokValue sok_bool(bool boolean) {
    SokValue value = make_value(SOK_VALUE_BOOL);
    value.as.boolean = boolean;
    return value;
}

SokValue sok_number(double number) {
    SokValue value = make_value(SOK_VALUE_NUMBER);
    value.as.number = number;
    return value;
}

static bool link_object(SokRuntime *runtime, SokObject *object) {
    if (runtime == NULL || object == NULL || runtime->object_count == SIZE_MAX) {
        return false;
    }
    object->next = runtime->objects;
    runtime->objects = object;
    runtime->object_count += 1U;
    return true;
}

SokValue sok_string(SokRuntime *runtime, const char *bytes, size_t length) {
    if (runtime == NULL || (bytes == NULL && length != 0U) ||
        length > SIZE_MAX - sizeof(SokStringObject) - 1U) {
        return sok_null();
    }

    SokStringObject *string =
        (SokStringObject *)malloc(sizeof(SokStringObject) + length + 1U);
    if (string == NULL) {
        return sok_null();
    }
    string->base.type = SOK_OBJECT_STRING;
    string->base.marked = false;
    string->length = length;
    if (length != 0U) {
        memcpy(string->bytes, bytes, length);
    }
    string->bytes[length] = '\0';

    if (!link_object(runtime, &string->base)) {
        free(string);
        return sok_null();
    }

    SokValue value = make_value(SOK_VALUE_OBJECT);
    value.as.object = &string->base;
    return value;
}

SokValue sok_list_new(SokRuntime *runtime) {
    if (runtime == NULL || runtime->object_count == SIZE_MAX) {
        return sok_null();
    }
    SokListObject *list = (SokListObject *)calloc(1, sizeof(SokListObject));
    if (list == NULL) {
        return sok_null();
    }
    list->base.type = SOK_OBJECT_LIST;
    list->base.marked = false;
    if (!link_object(runtime, &list->base)) {
        free(list);
        return sok_null();
    }

    SokValue value = make_value(SOK_VALUE_OBJECT);
    value.as.object = &list->base;
    return value;
}

static SokListObject *owned_list(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT ||
        value.as.object == NULL) {
        return NULL;
    }
    SokObject *object = find_object(runtime, value.as.object);
    if (object == NULL || object->type != SOK_OBJECT_LIST) {
        return NULL;
    }
    return (SokListObject *)object;
}

bool sok_list_append(SokRuntime *runtime, SokValue value, SokValue item) {
    SokListObject *list = owned_list(runtime, value);
    if (list == NULL) {
        return false;
    }
    if (list->length == list->capacity) {
        size_t capacity = list->capacity == 0U ? 8U : list->capacity * 2U;
        if (capacity < list->capacity ||
            capacity > SIZE_MAX / sizeof(SokValue)) {
            return false;
        }
        SokValue *items =
            (SokValue *)realloc(list->items, capacity * sizeof(SokValue));
        if (items == NULL) {
            return false;
        }
        list->items = items;
        list->capacity = capacity;
    }
    list->items[list->length] = item;
    list->length += 1U;
    return true;
}

bool sok_list_get(SokRuntime *runtime, SokValue value, size_t index,
                  SokValue *out) {
    SokListObject *list = owned_list(runtime, value);
    if (list == NULL || out == NULL || index >= list->length) {
        return false;
    }
    *out = list->items[index];
    return true;
}

size_t sok_list_length(SokRuntime *runtime, SokValue value) {
    SokListObject *list = owned_list(runtime, value);
    return list == NULL ? 0U : list->length;
}

bool sok_root_push(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL) {
        return false;
    }
    if (runtime->root_count == runtime->root_capacity) {
        size_t capacity =
            runtime->root_capacity == 0U ? 8U : runtime->root_capacity * 2U;
        if (capacity < runtime->root_capacity ||
            capacity > SIZE_MAX / sizeof(SokValue)) {
            return false;
        }
        SokValue *roots =
            (SokValue *)realloc(runtime->roots, capacity * sizeof(SokValue));
        if (roots == NULL) {
            return false;
        }
        runtime->roots = roots;
        runtime->root_capacity = capacity;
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

static void mark_value(SokRuntime *runtime, SokValue value);

static void mark_object(SokRuntime *runtime, SokObject *object) {
    if (object == NULL || object->marked) {
        return;
    }
    object->marked = true;
    if (object->type == SOK_OBJECT_LIST) {
        SokListObject *list = (SokListObject *)object;
        for (size_t index = 0U; index < list->length; index += 1U) {
            mark_value(runtime, list->items[index]);
        }
    }
}

static void mark_value(SokRuntime *runtime, SokValue value) {
    if (value.type != SOK_VALUE_OBJECT || value.as.object == NULL) {
        return;
    }
    SokObject *object = find_object(runtime, value.as.object);
    if (object != NULL) {
        mark_object(runtime, object);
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
            free_object(object);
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
        bytes == NULL || length == NULL ||
        value.as.object->type != SOK_OBJECT_STRING) {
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
