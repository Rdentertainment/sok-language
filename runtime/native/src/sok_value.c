#include "sok_value.h"
#include "sok_byte_buffer.h"
#include "sok_bytecode.h"
#include <stdint.h>
#include <stdlib.h>
#include <float.h>
#include <string.h>

_Static_assert(sizeof(double) == sizeof(uint64_t),
               "native numeric dictionary keys require 64-bit double");
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024,
               "native numeric dictionary keys require IEEE-754 binary64");

struct SokObject { SokObjectType type; bool marked; struct SokObject *next; struct SokObject *gray_next; };
typedef struct { SokObject base; size_t length; char bytes[]; } SokStringObject;
typedef struct { SokObject base; size_t length; size_t capacity; SokValue *items; } SokListObject;
typedef struct { SokObject base; SokByteBuffer *buffer; } SokByteBufferObject;
typedef struct { bool occupied; uint64_t hash; SokValue key; SokValue value; } SokDictionaryEntry;
typedef struct { SokObject base; size_t length; size_t capacity; SokDictionaryEntry *entries; size_t order_capacity; SokValue *order_keys; } SokDictionaryObject;
typedef struct { SokObject base; SokValue parent; SokValue bindings; } SokEnvironmentObject;
typedef struct { SokObject base; size_t function_id; SokValue environment; SokBytecodeImage *image; } SokClosureObject;
typedef struct { SokObject base; SokBytecodeImage *image; } SokProgramObject;
typedef struct { SokObject base; SokValue value; bool mutable; } SokBindingObject;
struct SokRuntime {
    SokObject *objects;
    size_t object_count;
    SokObject **object_index;
    size_t object_index_capacity;
    size_t object_index_count;
    size_t object_index_tombstones;
    SokValue *roots;
    size_t root_count;
    size_t root_capacity;
};

#define SOK_OBJECT_INDEX_TOMBSTONE ((SokObject *)(uintptr_t)1U)

static size_t object_pointer_hash(const SokObject *object) {
    uintptr_t value = (uintptr_t)object;
    value >>= 3U;
    value ^= value >> 16U;
    value *= (uintptr_t)UINT32_C(0x9e3779b1);
    value ^= value >> 13U;
    return (size_t)value;
}

static bool object_index_resize(SokRuntime *runtime, size_t capacity) {
    if (capacity < 64U || (capacity & (capacity - 1U)) != 0U ||
        capacity > SIZE_MAX / sizeof(*runtime->object_index)) return false;
    SokObject **slots = (SokObject **)calloc(capacity, sizeof(*slots));
    if (slots == NULL) return false;
    for (size_t i = 0U; i < runtime->object_index_capacity; i++) {
        SokObject *object = runtime->object_index[i];
        if (object == NULL || object == SOK_OBJECT_INDEX_TOMBSTONE) continue;
        size_t slot = object_pointer_hash(object) & (capacity - 1U);
        while (slots[slot] != NULL) slot = (slot + 1U) & (capacity - 1U);
        slots[slot] = object;
    }
    free(runtime->object_index);
    runtime->object_index = slots;
    runtime->object_index_capacity = capacity;
    runtime->object_index_tombstones = 0U;
    return true;
}

static SokObject *find_object(SokRuntime *runtime, const SokObject *candidate) {
    if (runtime == NULL || candidate == NULL || runtime->object_index_capacity == 0U)
        return NULL;
    size_t slot = object_pointer_hash(candidate) & (runtime->object_index_capacity - 1U);
    for (size_t probes = 0U; probes < runtime->object_index_capacity; probes++) {
        SokObject *object = runtime->object_index[slot];
        if (object == NULL) return NULL;
        if (object != SOK_OBJECT_INDEX_TOMBSTONE && object == candidate) return object;
        slot = (slot + 1U) & (runtime->object_index_capacity - 1U);
    }
    return NULL;
}

static bool object_index_insert(SokRuntime *runtime, SokObject *object) {
    if (runtime->object_index_capacity == 0U) {
        if (!object_index_resize(runtime, 64U)) return false;
    } else if (runtime->object_index_count + runtime->object_index_tombstones + 1U >=
               runtime->object_index_capacity - runtime->object_index_capacity / 4U) {
        if (runtime->object_index_capacity > SIZE_MAX / 2U ||
            !object_index_resize(runtime, runtime->object_index_capacity * 2U))
            return false;
    }
    size_t slot = object_pointer_hash(object) & (runtime->object_index_capacity - 1U);
    size_t tombstone = SIZE_MAX;
    for (;;) {
        SokObject *entry = runtime->object_index[slot];
        if (entry == NULL) {
            if (tombstone != SIZE_MAX) {
                slot = tombstone;
                runtime->object_index_tombstones--;
            }
            runtime->object_index[slot] = object;
            runtime->object_index_count++;
            return true;
        }
        if (entry == SOK_OBJECT_INDEX_TOMBSTONE && tombstone == SIZE_MAX)
            tombstone = slot;
        slot = (slot + 1U) & (runtime->object_index_capacity - 1U);
    }
}

static void object_index_remove(SokRuntime *runtime, SokObject *object) {
    if (runtime == NULL || runtime->object_index_capacity == 0U) return;
    size_t slot = object_pointer_hash(object) & (runtime->object_index_capacity - 1U);
    for (size_t probes = 0U; probes < runtime->object_index_capacity; probes++) {
        SokObject *entry = runtime->object_index[slot];
        if (entry == NULL) return;
        if (entry == object) {
            runtime->object_index[slot] = SOK_OBJECT_INDEX_TOMBSTONE;
            runtime->object_index_count--;
            runtime->object_index_tombstones++;
            return;
        }
        slot = (slot + 1U) & (runtime->object_index_capacity - 1U);
    }
}

static SokValue make_value(SokValueType type) { SokValue value = {0}; value.type = type; return value; }
static void free_object(SokObject *object) {
    if (object->type == SOK_OBJECT_LIST) free(((SokListObject *)object)->items);
    if (object->type == SOK_OBJECT_BYTE_BUFFER)
        sok_byte_buffer_release(((SokByteBufferObject *)object)->buffer);
    if (object->type == SOK_OBJECT_DICTIONARY) { free(((SokDictionaryObject *)object)->entries); free(((SokDictionaryObject *)object)->order_keys); }
    if (object->type == SOK_OBJECT_CLOSURE)
        sok_bytecode_image_release(((SokClosureObject *)object)->image);
    if (object->type == SOK_OBJECT_PROGRAM)
        sok_bytecode_image_release(((SokProgramObject *)object)->image);
    free(object);
}
SokRuntime *sok_runtime_new(void) { return (SokRuntime *)calloc(1, sizeof(SokRuntime)); }
void sok_runtime_destroy(SokRuntime *runtime) {
    if (runtime == NULL) return;
    SokObject *object = runtime->objects;
    while (object != NULL) { SokObject *next = object->next; free_object(object); object = next; }
    free(runtime->object_index); free(runtime->roots); free(runtime);
}
SokValue sok_null(void) { return make_value(SOK_VALUE_NULL); }
SokValue sok_bool(bool boolean) { SokValue value = make_value(SOK_VALUE_BOOL); value.as.boolean = boolean; return value; }
SokValue sok_number(double number) { return sok_float(number); }
SokValue sok_integer(double number) { SokValue value = make_value(SOK_VALUE_NUMBER); value.number_is_float = false; value.as.number = number; return value; }
SokValue sok_float(double number) { SokValue value = make_value(SOK_VALUE_NUMBER); value.number_is_float = true; value.as.number = number; return value; }
bool sok_value_is_integer(SokValue value) { return value.type == SOK_VALUE_NUMBER && !value.number_is_float; }
static bool link_object(SokRuntime *runtime, SokObject *object) {
    if (runtime == NULL || object == NULL || runtime->object_count == SIZE_MAX ||
        !object_index_insert(runtime, object)) return false;
    object->next = runtime->objects;
    runtime->objects = object;
    runtime->object_count++;
    return true;
}
SokValue sok_string(SokRuntime *runtime, const char *bytes, size_t length) {
    if (runtime == NULL || (bytes == NULL && length != 0U) || length > SIZE_MAX - sizeof(SokStringObject) - 1U) return sok_null();
    SokStringObject *string = (SokStringObject *)malloc(sizeof(*string) + length + 1U);
    if (string == NULL) return sok_null();
    string->base.type = SOK_OBJECT_STRING; string->base.marked = false; string->length = length;
    if (length != 0U) memcpy(string->bytes, bytes, length);
    string->bytes[length] = '\0';
    if (!link_object(runtime, &string->base)) { free(string); return sok_null(); }
    SokValue value = make_value(SOK_VALUE_OBJECT); value.as.object = &string->base; return value;
}
static SokValue byte_buffer_value_adopt(SokRuntime *runtime, SokByteBuffer *buffer) {
    if (runtime == NULL || buffer == NULL || runtime->object_count == SIZE_MAX) {
        sok_byte_buffer_release(buffer);
        return sok_null();
    }
    SokByteBufferObject *object = (SokByteBufferObject *)calloc(1U, sizeof(*object));
    if (object == NULL) {
        sok_byte_buffer_release(buffer);
        return sok_null();
    }
    object->base.type = SOK_OBJECT_BYTE_BUFFER;
    object->buffer = buffer;
    if (!link_object(runtime, &object->base)) {
        sok_byte_buffer_release(buffer);
        free(object);
        return sok_null();
    }
    SokValue value = make_value(SOK_VALUE_OBJECT);
    value.as.object = &object->base;
    return value;
}
SokValue sok_byte_buffer_value_adopt_native(SokRuntime *runtime, SokByteBuffer *buffer) {
    return byte_buffer_value_adopt(runtime, buffer);
}
static SokByteBufferObject *owned_byte_buffer(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_BYTE_BUFFER
        ? (SokByteBufferObject *)object : NULL;
}
SokByteBuffer *sok_byte_buffer_value_borrow_native(SokRuntime *runtime, SokValue value) {
    SokByteBufferObject *object = owned_byte_buffer(runtime, value);
    return object != NULL ? object->buffer : NULL;
}
SokValue sok_byte_buffer_value_new(SokRuntime *runtime) {
    SokByteBuffer *buffer = NULL;
    if (runtime == NULL ||
        sok_byte_buffer_new(&buffer) != SOK_BYTE_BUFFER_OK) return sok_null();
    return byte_buffer_value_adopt(runtime, buffer);
}
bool sok_byte_buffer_value_length(SokRuntime *runtime, SokValue value, size_t *out) {
    SokByteBufferObject *object = owned_byte_buffer(runtime, value);
    return object != NULL &&
        sok_byte_buffer_length(object->buffer, out) == SOK_BYTE_BUFFER_OK;
}
bool sok_byte_buffer_value_get(SokRuntime *runtime, SokValue value,
                               size_t index, uint8_t *out) {
    SokByteBufferObject *object = owned_byte_buffer(runtime, value);
    return object != NULL &&
        sok_byte_buffer_get(object->buffer, index, out) == SOK_BYTE_BUFFER_OK;
}
bool sok_byte_buffer_value_append(SokRuntime *runtime, SokValue value,
                                  uint32_t byte) {
    SokByteBufferObject *object = owned_byte_buffer(runtime, value);
    return object != NULL &&
        sok_byte_buffer_append(object->buffer, byte) == SOK_BYTE_BUFFER_OK;
}
SokValue sok_byte_buffer_value_clone(SokRuntime *runtime, SokValue value) {
    SokByteBufferObject *object = owned_byte_buffer(runtime, value);
    SokByteBuffer *copy = NULL;
    if (object == NULL ||
        sok_byte_buffer_clone(object->buffer, &copy) != SOK_BYTE_BUFFER_OK)
        return sok_null();
    return byte_buffer_value_adopt(runtime, copy);
}
SokValue sok_list_new(SokRuntime *runtime) {
    if (runtime == NULL || runtime->object_count == SIZE_MAX) return sok_null();
    SokListObject *list = (SokListObject *)calloc(1, sizeof(*list));
    if (list == NULL) return sok_null();
    list->base.type = SOK_OBJECT_LIST;
    if (!link_object(runtime, &list->base)) { free(list); return sok_null(); }
    SokValue value = make_value(SOK_VALUE_OBJECT); value.as.object = &list->base; return value;
}
static SokListObject *owned_list(SokRuntime *runtime, SokValue value) {
    if (value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_LIST ? (SokListObject *)object : NULL;
}
bool sok_list_append(SokRuntime *runtime, SokValue value, SokValue item) {
    SokListObject *list = owned_list(runtime, value); if (list == NULL) return false;
    if (list->length == list->capacity) {
        size_t capacity = list->capacity == 0U ? 8U : list->capacity * 2U;
        if (capacity < list->capacity || capacity > SIZE_MAX / sizeof(SokValue)) return false;
        SokValue *items = (SokValue *)realloc(list->items, capacity * sizeof(SokValue));
        if (items == NULL) return false;
        list->items = items; list->capacity = capacity;
    }
    list->items[list->length++] = item; return true;
}
bool sok_list_get(SokRuntime *runtime, SokValue value, size_t index, SokValue *out) {
    SokListObject *list = owned_list(runtime, value);
    if (list == NULL || out == NULL || index >= list->length) return false;
    *out = list->items[index]; return true;
}
bool sok_list_set(SokRuntime *runtime, SokValue value, size_t index, SokValue item) {
    SokListObject *list = owned_list(runtime, value);
    if (list == NULL || index >= list->length) return false;
    list->items[index] = item;
    return true;
}
bool sok_list_remove_at(SokRuntime *runtime, SokValue value, size_t index, SokValue *out) {
    SokListObject *list = owned_list(runtime, value);
    if (list == NULL || out == NULL || index >= list->length) return false;
    *out = list->items[index];
    if (index + 1U < list->length)
        memmove(&list->items[index], &list->items[index + 1U],
                (list->length - index - 1U) * sizeof(SokValue));
    list->length--;
    return true;
}
size_t sok_list_length(SokRuntime *runtime, SokValue value) {
    SokListObject *list = owned_list(runtime, value); return list == NULL ? 0U : list->length;
}
static bool owned_string(SokRuntime *runtime, SokValue value, SokStringObject **out) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT || out == NULL) return false;
    SokObject *object = find_object(runtime, value.as.object);
    if (object == NULL || object->type != SOK_OBJECT_STRING) return false;
    *out = (SokStringObject *)object; return true;
}
static uint64_t hash_bytes(const unsigned char *bytes, size_t length,
                            uint64_t hash) {
    for (size_t i = 0U; i < length; i++) {
        hash ^= bytes[i];
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}
static bool dictionary_key_hash(SokRuntime *runtime, SokValue key,
                                uint64_t *out) {
    const uint64_t seed = UINT64_C(14695981039346656037);
    if (out == NULL) return false;
    if (key.type == SOK_VALUE_OBJECT) {
        SokStringObject *string = NULL;
        if (!owned_string(runtime, key, &string)) return false;
        *out = hash_bytes((const unsigned char *)string->bytes, string->length,
                          seed ^ UINT64_C(0x53));
        return true;
    }
    double number;
    if (key.type == SOK_VALUE_BOOL) number = key.as.boolean ? 1.0 : 0.0;
    else if (key.type == SOK_VALUE_NUMBER) number = key.as.number;
    else return false;
    if (number == 0.0) number = 0.0;
    uint64_t bits = 0U;
    memcpy(&bits, &number, sizeof(bits));
    *out = hash_bytes((const unsigned char *)&bits, sizeof(bits),
                      seed ^ UINT64_C(0x4e));
    return true;
}
static bool dictionary_keys_equal(SokRuntime *runtime, SokValue left,
                                  SokValue right) {
    if (left.type == SOK_VALUE_OBJECT && right.type == SOK_VALUE_OBJECT) {
        SokStringObject *a = NULL, *b = NULL;
        if (!owned_string(runtime, left, &a) || !owned_string(runtime, right, &b))
            return false;
        return a->length == b->length &&
               (a->length == 0U || memcmp(a->bytes, b->bytes, a->length) == 0);
    }
    double a, b;
    if (left.type == SOK_VALUE_BOOL) a = left.as.boolean ? 1.0 : 0.0;
    else if (left.type == SOK_VALUE_NUMBER) a = left.as.number;
    else return false;
    if (right.type == SOK_VALUE_BOOL) b = right.as.boolean ? 1.0 : 0.0;
    else if (right.type == SOK_VALUE_NUMBER) b = right.as.number;
    else return false;
    return a == b;
}
static bool key_matches(SokRuntime *runtime, SokDictionaryEntry *entry,
                        uint64_t hash, SokValue key) {
    return entry->hash == hash &&
           dictionary_keys_equal(runtime, entry->key, key);
}
static bool dictionary_resize(SokDictionaryObject *dict, size_t capacity) {
    if (capacity < 8U || capacity > SIZE_MAX / sizeof(SokDictionaryEntry)) return false;
    SokDictionaryEntry *entries = (SokDictionaryEntry *)calloc(capacity, sizeof(*entries));
    if (entries == NULL) return false;
    for (size_t i = 0U; i < dict->capacity; i++) {
        SokDictionaryEntry old = dict->entries[i];
        if (!old.occupied) continue;
        size_t slot = (size_t)(old.hash & (uint64_t)(capacity - 1U));
        while (entries[slot].occupied) slot = (slot + 1U) & (capacity - 1U);
        entries[slot] = old;
    }
    free(dict->entries); dict->entries = entries; dict->capacity = capacity; return true;
}
SokValue sok_dictionary_new(SokRuntime *runtime) {
    if (runtime == NULL || runtime->object_count == SIZE_MAX) return sok_null();
    SokDictionaryObject *dict = (SokDictionaryObject *)calloc(1, sizeof(*dict));
    if (dict == NULL) return sok_null();
    dict->base.type = SOK_OBJECT_DICTIONARY;
    if (!link_object(runtime, &dict->base)) { free(dict); return sok_null(); }
    SokValue value = make_value(SOK_VALUE_OBJECT); value.as.object = &dict->base; return value;
}
static SokDictionaryObject *owned_dictionary(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_DICTIONARY ? (SokDictionaryObject *)object : NULL;
}
static bool dictionary_reserve_order(SokDictionaryObject *dict) {
    if (dict->length < dict->order_capacity) return true;
    size_t capacity = dict->order_capacity == 0U ? 8U : dict->order_capacity * 2U;
    if (capacity < dict->order_capacity || capacity > SIZE_MAX / sizeof(SokValue))
        return false;
    SokValue *keys = (SokValue *)realloc(dict->order_keys, capacity * sizeof(SokValue));
    if (keys == NULL) return false;
    dict->order_keys = keys;
    dict->order_capacity = capacity;
    return true;
}

bool sok_dictionary_set(SokRuntime *runtime, SokValue value, SokValue key, SokValue item) {
    SokDictionaryObject *dict = owned_dictionary(runtime, value);
    uint64_t hash = 0U;
    if (dict == NULL || !dictionary_key_hash(runtime, key, &hash)) return false;
    if (dict->capacity != 0U) {
        size_t slot = (size_t)(hash & (uint64_t)(dict->capacity - 1U));
        size_t probes = 0U;
        while (dict->entries[slot].occupied && probes < dict->capacity) {
            if (key_matches(runtime, &dict->entries[slot], hash, key)) {
                dict->entries[slot].value = item;
                return true;
            }
            slot = (slot + 1U) & (dict->capacity - 1U);
            probes++;
        }
    }
    if (!dictionary_reserve_order(dict)) return false;
    if (dict->capacity == 0U || dict->length + 1U > dict->capacity - dict->capacity / 4U) {
        size_t capacity = dict->capacity == 0U ? 8U : dict->capacity * 2U;
        if (capacity < dict->capacity || !dictionary_resize(dict, capacity)) return false;
    }
    size_t slot = (size_t)(hash & (uint64_t)(dict->capacity - 1U));
    while (dict->entries[slot].occupied)
        slot = (slot + 1U) & (dict->capacity - 1U);
    dict->entries[slot].occupied = true;
    dict->entries[slot].hash = hash;
    dict->entries[slot].key = key;
    dict->entries[slot].value = item;
    dict->order_keys[dict->length] = key;
    dict->length++;
    return true;
}
bool sok_dictionary_get(SokRuntime *runtime, SokValue value, SokValue key, SokValue *out) {
    SokDictionaryObject *dict = owned_dictionary(runtime, value);
    uint64_t hash = 0U;
    if (dict == NULL || out == NULL || dict->capacity == 0U ||
        !dictionary_key_hash(runtime, key, &hash)) return false;
    size_t slot = (size_t)(hash & (uint64_t)(dict->capacity - 1U));
    size_t probes = 0U;
    while (dict->entries[slot].occupied && probes < dict->capacity) {
        if (key_matches(runtime, &dict->entries[slot], hash, key)) { *out = dict->entries[slot].value; return true; }
        slot = (slot + 1U) & (dict->capacity - 1U); probes++;
    }
    return false;
}
bool sok_dictionary_key_at(SokRuntime *runtime, SokValue value, size_t index, SokValue *out) {
    SokDictionaryObject *dict = owned_dictionary(runtime, value);
    if (dict == NULL || out == NULL || index >= dict->length) return false;
    *out = dict->order_keys[index];
    return true;
}
bool sok_dictionary_value_at(SokRuntime *runtime, SokValue value, size_t index, SokValue *out) {
    SokDictionaryObject *dict = owned_dictionary(runtime, value);
    if (dict == NULL || out == NULL || index >= dict->length) return false;
    return sok_dictionary_get(runtime, value, dict->order_keys[index], out);
}
size_t sok_dictionary_length(SokRuntime *runtime, SokValue value) {
    SokDictionaryObject *dict = owned_dictionary(runtime, value); return dict == NULL ? 0U : dict->length;
}

static SokEnvironmentObject *owned_environment(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_ENVIRONMENT
        ? (SokEnvironmentObject *)object : NULL;
}
SokValue sok_environment_new(SokRuntime *runtime, SokValue parent) {
    if (runtime == NULL) return sok_null();
    if (parent.type != SOK_VALUE_NULL && owned_environment(runtime, parent) == NULL)
        return sok_null();
    SokValue bindings = sok_dictionary_new(runtime);
    if (bindings.type != SOK_VALUE_OBJECT) return sok_null();
    SokEnvironmentObject *environment =
        (SokEnvironmentObject *)calloc(1, sizeof(*environment));
    if (environment == NULL) return sok_null();
    environment->base.type = SOK_OBJECT_ENVIRONMENT;
    environment->parent = parent;
    environment->bindings = bindings;
    if (!link_object(runtime, &environment->base)) {
        free(environment);
        return sok_null();
    }
    SokValue value = make_value(SOK_VALUE_OBJECT);
    value.as.object = &environment->base;
    return value;
}
static SokBindingObject *owned_binding(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_BINDING
        ? (SokBindingObject *)object : NULL;
}

bool sok_environment_define_binding(SokRuntime *runtime, SokValue value,
                                    SokValue name, SokValue item, bool is_mutable) {
    SokEnvironmentObject *environment = owned_environment(runtime, value);
    if (environment == NULL) return false;
    SokBindingObject *binding = (SokBindingObject *)calloc(1, sizeof(*binding));
    if (binding == NULL) return false;
    binding->base.type = SOK_OBJECT_BINDING;
    binding->value = item;
    binding->mutable = is_mutable;
    if (!link_object(runtime, &binding->base)) {
        free(binding);
        return false;
    }
    SokValue binding_value = make_value(SOK_VALUE_OBJECT);
    binding_value.as.object = &binding->base;
    return sok_dictionary_set(runtime, environment->bindings, name, binding_value);
}

bool sok_environment_define(SokRuntime *runtime, SokValue value,
                            SokValue name, SokValue item) {
    return sok_environment_define_binding(runtime, value, name, item, true);
}
bool sok_environment_get(SokRuntime *runtime, SokValue value,
                         SokValue name, SokValue *out) {
    if (out == NULL) return false;
    SokEnvironmentObject *environment = owned_environment(runtime, value);
    while (environment != NULL) {
        SokValue stored = sok_null();
        if (sok_dictionary_get(runtime, environment->bindings, name, &stored)) {
            SokBindingObject *binding = owned_binding(runtime, stored);
            if (binding == NULL) return false;
            *out = binding->value;
            return true;
        }
        if (environment->parent.type == SOK_VALUE_NULL) return false;
        environment = owned_environment(runtime, environment->parent);
    }
    return false;
}
bool sok_environment_has_local(SokRuntime *runtime, SokValue value,
                                  SokValue name) {
    SokEnvironmentObject *environment = owned_environment(runtime, value);
    SokValue ignored = sok_null();
    return environment != NULL &&
           sok_dictionary_get(runtime, environment->bindings, name, &ignored);
}
static bool environment_import_name_excluded(
    SokValue key, const char *excluded_name, size_t excluded_name_length) {
    const char *key_bytes = NULL;
    size_t key_length = 0U;
    return excluded_name != NULL &&
           sok_value_as_string(key, &key_bytes, &key_length) &&
           key_length == excluded_name_length &&
           memcmp(key_bytes, excluded_name, key_length) == 0;
}

static SokEnvironmentImportResult environment_import_bindings_internal(
    SokRuntime *runtime, SokValue destination, SokValue source,
    const char *excluded_name, size_t excluded_name_length) {
    SokEnvironmentObject *target = owned_environment(runtime, destination);
    SokEnvironmentObject *origin = owned_environment(runtime, source);
    if (target == NULL || origin == NULL)
        return SOK_ENVIRONMENT_IMPORT_INVALID_ARGUMENT;

    SokDictionaryObject *target_bindings = owned_dictionary(runtime, target->bindings);
    SokDictionaryObject *source_bindings = owned_dictionary(runtime, origin->bindings);
    if (target_bindings == NULL || source_bindings == NULL)
        return SOK_ENVIRONMENT_IMPORT_INVALID_ARGUMENT;

    size_t additions = 0U;
    for (size_t i = 0U; i < source_bindings->capacity; i++) {
        SokDictionaryEntry *entry = &source_bindings->entries[i];
        if (!entry->occupied ||
            environment_import_name_excluded(entry->key, excluded_name,
                                             excluded_name_length)) continue;
        SokValue existing = sok_null();
        if (sok_dictionary_get(runtime, target->bindings, entry->key, &existing)) {
            if (existing.type != SOK_VALUE_OBJECT ||
                entry->value.type != SOK_VALUE_OBJECT ||
                existing.as.object != entry->value.as.object)
                return SOK_ENVIRONMENT_IMPORT_CONFLICT;
        } else {
            additions++;
        }
    }

    if (additions > SIZE_MAX - target_bindings->length)
        return SOK_ENVIRONMENT_IMPORT_OUT_OF_MEMORY;
    size_t required = target_bindings->length + additions;
    size_t capacity = target_bindings->capacity;
    if (required != 0U && (capacity == 0U || required > capacity - capacity / 4U)) {
        capacity = capacity == 0U ? 8U : capacity;
        while (required > capacity - capacity / 4U) {
            if (capacity > SIZE_MAX / 2U) return SOK_ENVIRONMENT_IMPORT_OUT_OF_MEMORY;
            capacity *= 2U;
        }
        if (!dictionary_resize(target_bindings, capacity))
            return SOK_ENVIRONMENT_IMPORT_OUT_OF_MEMORY;
    }

    for (size_t i = 0U; i < source_bindings->capacity; i++) {
        SokDictionaryEntry *entry = &source_bindings->entries[i];
        if (!entry->occupied ||
            environment_import_name_excluded(entry->key, excluded_name,
                                             excluded_name_length)) continue;
        SokValue existing = sok_null();
        if (sok_dictionary_get(runtime, target->bindings, entry->key, &existing))
            continue;
        if (!sok_dictionary_set(runtime, target->bindings, entry->key, entry->value))
            return SOK_ENVIRONMENT_IMPORT_OUT_OF_MEMORY;
    }
    return SOK_ENVIRONMENT_IMPORT_OK;
}

SokEnvironmentImportResult sok_environment_import_bindings(
    SokRuntime *runtime, SokValue destination, SokValue source) {
    return environment_import_bindings_internal(runtime, destination, source,
                                                NULL, 0U);
}

SokEnvironmentImportResult sok_environment_import_bindings_excluding_name(
    SokRuntime *runtime, SokValue destination, SokValue source,
    const char *excluded_name, size_t excluded_name_length) {
    if (excluded_name == NULL || excluded_name_length == 0U)
        return SOK_ENVIRONMENT_IMPORT_INVALID_ARGUMENT;
    return environment_import_bindings_internal(runtime, destination, source,
                                                excluded_name, excluded_name_length);
}

bool sok_environment_parent(SokRuntime *runtime, SokValue value, SokValue *out) {
    SokEnvironmentObject *environment = owned_environment(runtime, value);
    if (environment == NULL || out == NULL) return false;
    *out = environment->parent;
    return true;
}
bool sok_environment_assign(SokRuntime *runtime, SokValue value,
                            SokValue name, SokValue item) {
    SokEnvironmentObject *environment = owned_environment(runtime, value);
    while (environment != NULL) {
        SokValue existing = sok_null();
        if (sok_dictionary_get(runtime, environment->bindings, name, &existing)) {
            SokBindingObject *binding = owned_binding(runtime, existing);
            if (binding == NULL || !binding->mutable) return false;
            binding->value = item;
            return true;
        }
        if (environment->parent.type == SOK_VALUE_NULL) return false;
        environment = owned_environment(runtime, environment->parent);
    }
    return false;
}
static SokClosureObject *owned_closure(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_CLOSURE
        ? (SokClosureObject *)object : NULL;
}
static SokValue closure_new_internal(SokRuntime *runtime, size_t function_id,
                                        SokValue environment_value,
                                        SokBytecodeImage *image) {
    if (runtime == NULL ||
        owned_environment(runtime, environment_value) == NULL ||
        (image != NULL && sok_bytecode_image_program(image) == NULL))
        return sok_null();
    SokClosureObject *closure =
        (SokClosureObject *)calloc(1, sizeof(*closure));
    if (closure == NULL) return sok_null();
    closure->base.type = SOK_OBJECT_CLOSURE;
    closure->function_id = function_id;
    closure->environment = environment_value;
    closure->image = image == NULL ? NULL : sok_bytecode_image_retain(image);
    if (image != NULL && closure->image == NULL) {
        free(closure);
        return sok_null();
    }
    if (!link_object(runtime, &closure->base)) {
        sok_bytecode_image_release(closure->image);
        free(closure);
        return sok_null();
    }
    SokValue value = make_value(SOK_VALUE_OBJECT);
    value.as.object = &closure->base;
    return value;
}
SokValue sok_closure_new(SokRuntime *runtime, size_t function_id,
                         SokValue environment_value) {
    return closure_new_internal(runtime, function_id, environment_value, NULL);
}
SokValue sok_closure_new_with_image(SokRuntime *runtime, size_t function_id,
                                    SokValue environment_value,
                                    SokBytecodeImage *image) {
    if (image == NULL) return sok_null();
    return closure_new_internal(runtime, function_id, environment_value, image);
}
bool sok_closure_function_id(SokRuntime *runtime, SokValue value,
                             size_t *out) {
    SokClosureObject *closure = owned_closure(runtime, value);
    if (closure == NULL || out == NULL) return false;
    *out = closure->function_id;
    return true;
}
bool sok_closure_environment(SokRuntime *runtime, SokValue value,
                             SokValue *out) {
    SokClosureObject *closure = owned_closure(runtime, value);
    if (closure == NULL || out == NULL) return false;
    *out = closure->environment;
    return true;
}
bool sok_closure_image(SokRuntime *runtime, SokValue value,
                       SokBytecodeImage **out) {
    SokClosureObject *closure = owned_closure(runtime, value);
    if (closure == NULL || out == NULL || closure->image == NULL) return false;
    *out = closure->image;
    return true;
}
static SokProgramObject *owned_program(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL || value.type != SOK_VALUE_OBJECT) return NULL;
    SokObject *object = find_object(runtime, value.as.object);
    return object != NULL && object->type == SOK_OBJECT_PROGRAM
        ? (SokProgramObject *)object : NULL;
}
SokValue sok_program_new_with_image(SokRuntime *runtime,
                                    SokBytecodeImage *image) {
    if (runtime == NULL || image == NULL ||
        sok_bytecode_image_program(image) == NULL) return sok_null();
    SokProgramObject *program =
        (SokProgramObject *)calloc(1U, sizeof(*program));
    if (program == NULL) return sok_null();
    program->base.type = SOK_OBJECT_PROGRAM;
    program->image = sok_bytecode_image_retain(image);
    if (program->image == NULL || !link_object(runtime, &program->base)) {
        sok_bytecode_image_release(program->image);
        free(program);
        return sok_null();
    }
    SokValue value = make_value(SOK_VALUE_OBJECT);
    value.as.object = &program->base;
    return value;
}
bool sok_program_image(SokRuntime *runtime, SokValue value,
                       SokBytecodeImage **out) {
    SokProgramObject *program = owned_program(runtime, value);
    if (program == NULL || out == NULL || program->image == NULL) return false;
    *out = program->image;
    return true;
}
size_t sok_root_depth(const SokRuntime *runtime) {
    return runtime == NULL ? 0U : runtime->root_count;
}
bool sok_root_set(SokRuntime *runtime, size_t index, SokValue value) {
    if (runtime == NULL || index >= runtime->root_count) return false;
    runtime->roots[index] = value;
    return true;
}
bool sok_root_push(SokRuntime *runtime, SokValue value) {
    if (runtime == NULL) return false;
    if (runtime->root_count == runtime->root_capacity) {
        size_t capacity = runtime->root_capacity == 0U ? 8U : runtime->root_capacity * 2U;
        if (capacity < runtime->root_capacity || capacity > SIZE_MAX / sizeof(SokValue)) return false;
        SokValue *roots = (SokValue *)realloc(runtime->roots, capacity * sizeof(SokValue));
        if (roots == NULL) return false;
        runtime->roots = roots; runtime->root_capacity = capacity;
    }
    runtime->roots[runtime->root_count++] = value; return true;
}
bool sok_root_pop(SokRuntime *runtime, size_t count) {
    if (runtime == NULL || count > runtime->root_count) return false;
    runtime->root_count -= count; return true;
}
/*
 * The gray stack is intrusive: each managed object carries a temporary link.
 * This avoids both C recursion and auxiliary allocation during collection.
 */
static void mark_value(SokRuntime *runtime, SokValue value, SokObject **gray) {
    if (value.type != SOK_VALUE_OBJECT) return;
    SokObject *object = find_object(runtime, value.as.object);
    if (object == NULL || object->marked) return;
    object->marked = true;
    object->gray_next = *gray;
    *gray = object;
}
size_t sok_gc_collect(SokRuntime *runtime) {
    if (runtime == NULL) return 0U;
    SokObject *gray = NULL;
    for (size_t i = 0U; i < runtime->root_count; i++)
        mark_value(runtime, runtime->roots[i], &gray);

    while (gray != NULL) {
        SokObject *object = gray;
        gray = object->gray_next;
        object->gray_next = NULL;

        if (object->type == SOK_OBJECT_LIST) {
            SokListObject *list = (SokListObject *)object;
            for (size_t i = 0U; i < list->length; i++)
                mark_value(runtime, list->items[i], &gray);
        } else if (object->type == SOK_OBJECT_DICTIONARY) {
            SokDictionaryObject *dict = (SokDictionaryObject *)object;
            for (size_t i = 0U; i < dict->capacity; i++) {
                if (!dict->entries[i].occupied) continue;
                mark_value(runtime, dict->entries[i].key, &gray);
                mark_value(runtime, dict->entries[i].value, &gray);
            }
        } else if (object->type == SOK_OBJECT_ENVIRONMENT) {
            SokEnvironmentObject *environment = (SokEnvironmentObject *)object;
            mark_value(runtime, environment->parent, &gray);
            mark_value(runtime, environment->bindings, &gray);
        } else if (object->type == SOK_OBJECT_CLOSURE) {
            SokClosureObject *closure = (SokClosureObject *)object;
            mark_value(runtime, closure->environment, &gray);
        } else if (object->type == SOK_OBJECT_BINDING) {
            SokBindingObject *binding = (SokBindingObject *)object;
            mark_value(runtime, binding->value, &gray);
        }
    }

    size_t reclaimed = 0U; SokObject **link = &runtime->objects;
    while (*link != NULL) {
        SokObject *object = *link;
        if (!object->marked) {
            *link = object->next;
            object_index_remove(runtime, object);
            free_object(object);
            runtime->object_count--;
            reclaimed++;
        }
        else { object->marked = false; link = &object->next; }
    }
    return reclaimed;
}
size_t sok_runtime_object_count(const SokRuntime *runtime) { return runtime == NULL ? 0U : runtime->object_count; }
SokValueType sok_value_type(SokValue value) { return value.type; }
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
    if (value.type != SOK_VALUE_OBJECT || value.as.object == NULL || bytes == NULL || length == NULL || value.as.object->type != SOK_OBJECT_STRING) return false;
    SokStringObject *string = (SokStringObject *)value.as.object; *bytes = string->bytes; *length = string->length; return true;
}
SokObjectType sok_object_type(SokValue value) {
    if (value.type != SOK_VALUE_OBJECT || value.as.object == NULL) return (SokObjectType)0;
    return value.as.object->type;
}
