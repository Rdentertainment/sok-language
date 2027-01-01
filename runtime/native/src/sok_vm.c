#include "sok_vm.h"
#include "sok_byte_buffer.h"

#include <math.h>
#include <float.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exact binary64 bit primitives require an IEEE-754 binary64 double. */
_Static_assert(sizeof(double) == sizeof(uint64_t),
               "SOK binary64 primitive requires 64-bit double");
_Static_assert(FLT_RADIX == 2 && DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024,
               "SOK binary64 primitive requires IEEE-754 binary64");

typedef struct {
    SokValue iterable;
    size_t index;
} SokVMIterator;

struct SokVMTrustedModuleContext {
    unsigned char host_only_marker;
    SokBytecodeImage *trusted_image;
};

SokVMTrustedModuleContext *sok_vm_trusted_module_context_new(void) {
    return (SokVMTrustedModuleContext *)calloc(1U, sizeof(SokVMTrustedModuleContext));
}

void sok_vm_trusted_module_context_destroy(SokVMTrustedModuleContext *context) {
    if (context == NULL) return;
    sok_bytecode_image_release(context->trusted_image);
    context->trusted_image = NULL;
    free(context);
}


typedef struct {
    size_t return_ip;
    size_t stack_base;
    size_t iterator_depth;
    size_t function_end;
    SokValue previous_environment;
    SokBytecodeImage *previous_image;
} SokVMCallFrame;

static bool call_frames_reserve(SokVMCallFrame **frames, size_t *capacity,
                                size_t count) {
    if (count < *capacity) return true;
    if (*capacity >= SOK_VM_DEFAULT_MAX_STACK) return false;
    size_t next = *capacity == 0U ? 8U : *capacity * 2U;
    if (next < *capacity || next > SOK_VM_DEFAULT_MAX_STACK)
        next = SOK_VM_DEFAULT_MAX_STACK;
    if (next > SIZE_MAX / sizeof(SokVMCallFrame)) return false;
    SokVMCallFrame *grown =
        (SokVMCallFrame *)realloc(*frames, next * sizeof(SokVMCallFrame));
    if (grown == NULL) return false;
    *frames = grown;
    *capacity = next;
    return true;
}

typedef struct {
    SokRuntime *runtime;
    SokValue *values;
    size_t count;
    size_t capacity;
    size_t rooted_count;
} SokVMStack;

static SokVMResult vm_result(SokVMExecutionCode code, size_t offset,
                             SokBytecodeValidationCode validation_code) {
    SokVMResult result = { code, offset, validation_code };
    return result;
}

static bool stack_reserve(SokVMStack *stack) {
    if (stack->count < stack->capacity) return true;
    if (stack->capacity >= SOK_VM_DEFAULT_MAX_STACK) return false;
    size_t capacity = stack->capacity == 0U ? 16U : stack->capacity * 2U;
    if (capacity < stack->capacity || capacity > SOK_VM_DEFAULT_MAX_STACK)
        capacity = SOK_VM_DEFAULT_MAX_STACK;
    if (capacity > SIZE_MAX / sizeof(SokValue)) return false;
    SokValue *values = (SokValue *)realloc(stack->values, capacity * sizeof(SokValue));
    if (values == NULL) return false;
    stack->values = values;
    stack->capacity = capacity;
    return true;
}

static bool stack_push(SokVMStack *stack, SokValue value) {
    if (!stack_reserve(stack)) return false;
    if (!sok_root_push(stack->runtime, value)) return false;
    stack->values[stack->count++] = value;
    stack->rooted_count++;
    return true;
}

static bool stack_pop(SokVMStack *stack, SokValue *out) {
    if (stack->count == 0U || out == NULL) return false;
    *out = stack->values[--stack->count];
    if (!sok_root_pop(stack->runtime, 1U)) return false;
    stack->rooted_count--;
    return true;
}

static bool stack_peek(const SokVMStack *stack, SokValue *out) {
    if (stack->count == 0U || out == NULL) return false;
    *out = stack->values[stack->count - 1U];
    return true;
}

static bool value_truthy(SokValue value, bool *out) {
    if (out == NULL) return false;
    switch (value.type) {
    case SOK_VALUE_NULL: *out = false; return true;
    case SOK_VALUE_BOOL: *out = value.as.boolean; return true;
    case SOK_VALUE_NUMBER: *out = value.as.number != 0.0; return true;
    case SOK_VALUE_OBJECT: *out = true; return true;
    default: return false;
    }
}

static bool value_as_sok_number(SokValue value, double *out) {
    if (sok_value_as_number(value, out)) return true;
    if (value.type == SOK_VALUE_BOOL && out != NULL) {
        *out = value.as.boolean ? 1.0 : 0.0;
        return true;
    }
    return false;
}

static bool value_is_integer_like(SokValue value) {
    return value.type == SOK_VALUE_BOOL ||
           (value.type == SOK_VALUE_NUMBER && !value.number_is_float);
}

static bool constant_to_value(SokRuntime *runtime,
                              const SokBytecodeConstant *constant,
                              SokValue *out) {
    if (constant == NULL || out == NULL) return false;
    switch (constant->type) {
    case SOK_BC_NULL: *out = sok_null(); return true;
    case SOK_BC_BOOL: *out = sok_bool(constant->as.boolean); return true;
    case SOK_BC_NUMBER: *out = constant->number_is_float ? sok_float(constant->as.number) : sok_integer(constant->as.number); return true;
    case SOK_BC_STRING:
        *out = sok_string(runtime, constant->as.string.bytes,
                          constant->as.string.length);
        return sok_value_type(*out) == SOK_VALUE_OBJECT;
    default: return false;
    }
}

static bool name_constant(SokRuntime *runtime, const SokBytecodeProgram *program,
                          uint32_t index, SokValue *out) {
    if (index >= program->constant_count ||
        program->constants[index].type != SOK_BC_STRING) return false;
    return constant_to_value(runtime, &program->constants[index], out);
}



static size_t utf8_width(const unsigned char *bytes, size_t remaining);
static bool normalize_index(SokValue index_value, size_t length, size_t *out);

enum {
    SOK_BUILTIN_PANJANG = 1,
    SOK_BUILTIN_ASUPKEUN,
    SOK_BUILTIN_MUTLAK,
    SOK_BUILTIN_BULEUDKEUN,
    SOK_BUILTIN_HANDAP,
    SOK_BUILTIN_LUHUR,
    SOK_BUILTIN_GEDEKEUN,
    SOK_BUILTIN_LEUTIKKEUN,
    SOK_BUILTIN_AYA,
    SOK_BUILTIN_KANA_TEKS,
    SOK_BUILTIN_JINIS,
    SOK_BUILTIN_CABUT,
    SOK_BUILTIN_POTONG,
    SOK_BUILTIN_PANGTINU,
    SOK_BUILTIN_PANGHANDAP,
    SOK_BUILTIN_RAPIHKEUN,
    SOK_BUILTIN_GANTI,
    SOK_BUILTIN_KANA_ANGKA,
    SOK_BUILTIN_KONCI,
    SOK_BUILTIN_NILAI,
    SOK_BUILTIN_JIEUN_BYTE,
    SOK_BUILTIN_BACA_BYTE,
    SOK_BUILTIN_TAMBAH_BYTE,
    SOK_BUILTIN_SALIN_BYTE,
    SOK_BUILTIN_BACA_FILE_BYTE,
    SOK_BUILTIN_TULIS_FILE_BYTE,
    SOK_BUILTIN_TAMBAH_F64_BYTE,
    SOK_BUILTIN_BACA_F64_BYTE,
    SOK_BUILTIN_PANJANG_BYTE,
    SOK_BUILTIN_BACA_BYTE_TEKS,
    SOK_BUILTIN_TRUSTED_VM_PROBE = 63
};
#define SOK_BUILTIN_FUNCTION_BASE (SIZE_MAX - 64U)

static const char *const BUILTIN_NAMES[SOK_BUILTIN_BACA_BYTE_TEKS + 1U] = {
    [SOK_BUILTIN_PANJANG] = "panjang",
    [SOK_BUILTIN_ASUPKEUN] = "asupkeun",
    [SOK_BUILTIN_MUTLAK] = "mutlak",
    [SOK_BUILTIN_BULEUDKEUN] = "buleudkeun",
    [SOK_BUILTIN_HANDAP] = "handap",
    [SOK_BUILTIN_LUHUR] = "luhur",
    [SOK_BUILTIN_GEDEKEUN] = "gedekeun",
    [SOK_BUILTIN_LEUTIKKEUN] = "leutikkeun",
    [SOK_BUILTIN_AYA] = "aya",
    [SOK_BUILTIN_KANA_TEKS] = "kana_teks",
    [SOK_BUILTIN_JINIS] = "jinis",
    [SOK_BUILTIN_CABUT] = "cabut",
    [SOK_BUILTIN_POTONG] = "potong",
    [SOK_BUILTIN_PANGTINU] = "pangluhurna",
    [SOK_BUILTIN_PANGHANDAP] = "panghandapna",
    [SOK_BUILTIN_RAPIHKEUN] = "rapihkeun",
    [SOK_BUILTIN_GANTI] = "ganti",
    [SOK_BUILTIN_KANA_ANGKA] = "kana_angka",
    [SOK_BUILTIN_KONCI] = "konci",
    [SOK_BUILTIN_NILAI] = "nilai",
    [SOK_BUILTIN_JIEUN_BYTE] = "jieun_byte",
    [SOK_BUILTIN_BACA_BYTE] = "baca_byte",
    [SOK_BUILTIN_TAMBAH_BYTE] = "tambah_byte",
    [SOK_BUILTIN_SALIN_BYTE] = "salin_byte",
    [SOK_BUILTIN_BACA_FILE_BYTE] = "baca_file_byte",
    [SOK_BUILTIN_TULIS_FILE_BYTE] = "tulis_file_byte",
    [SOK_BUILTIN_TAMBAH_F64_BYTE] = "tambah_f64_byte",
    [SOK_BUILTIN_BACA_F64_BYTE] = "baca_f64_byte",
    [SOK_BUILTIN_PANJANG_BYTE] = "panjang_byte",
    [SOK_BUILTIN_BACA_BYTE_TEKS] = "baca_byte_teks"
};

static size_t builtin_id(const char *name, size_t length) {
    for (size_t id = 1U; id <= SOK_BUILTIN_BACA_BYTE_TEKS; id++) {
        const char *candidate = BUILTIN_NAMES[id];
        size_t candidate_length = strlen(candidate);
        if (length == candidate_length &&
            memcmp(name, candidate, candidate_length) == 0)
            return id;
    }
    return 0U;
}

static bool environment_is_root(SokRuntime *runtime, SokValue environment) {
    SokValue parent = sok_null();
    return sok_environment_parent(runtime, environment, &parent) &&
           sok_value_type(parent) == SOK_VALUE_NULL;
}

static bool install_global_builtins(SokRuntime *runtime,
                                    SokValue environment) {
    for (size_t id = 1U; id <= SOK_BUILTIN_SALIN_BYTE; id++) {
        const char *text = BUILTIN_NAMES[id];
        size_t length = strlen(text);
        SokValue name, function;
        name = sok_string(runtime, text, length);
        if (sok_value_type(name) != SOK_VALUE_OBJECT) return false;
        if (sok_environment_has_local(runtime, environment, name)) continue;
        function = sok_closure_new(runtime, SOK_BUILTIN_FUNCTION_BASE + id,
                                   environment);
        if (sok_value_type(function) != SOK_VALUE_OBJECT ||
            !sok_environment_define_binding(runtime, environment, name,
                                            function, false))
            return false;
    }
    return true;
}

static bool make_builtin(SokRuntime *runtime, SokValue environment,
                         SokValue name, SokValue *out) {
    const char *bytes = NULL;
    size_t length = 0U, id;
    if (!sok_value_as_string(name, &bytes, &length)) return false;
    id = builtin_id(bytes, length);
    if (id == 0U) return false;
    *out = sok_closure_new(runtime, SOK_BUILTIN_FUNCTION_BASE + id, environment);
    return sok_value_type(*out) == SOK_VALUE_OBJECT;
}

static SokValue builtin_numeric_result(double number, bool prefer_integer) {
    if (prefer_integer && isfinite(number) && floor(number) == number &&
        fabs(number) <= 9007199254740991.0)
        return sok_integer(number);
    return sok_float(number);
}

static SokVMExecutionCode builtin_call(SokRuntime *runtime, size_t id,
                                       const SokValue *args, size_t count,
                                       SokValue *out,
                                       const SokVMFileCapability *file_capability) {
    double number;
    const char *bytes = NULL, *other = NULL;
    size_t length = 0U, other_length = 0U;
    *out = sok_null();
    switch (id) {
    case SOK_BUILTIN_PANJANG:
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (sok_value_as_string(args[0], &bytes, &length)) {
            size_t pos = 0U, chars = 0U;
            while (pos < length) {
                pos += utf8_width((const unsigned char *)bytes + pos, length - pos);
                chars++;
            }
            *out = sok_integer((double)chars); return SOK_VM_OK;
        }
        if (sok_object_type(args[0]) == SOK_OBJECT_LIST) {
            *out = sok_integer((double)sok_list_length(runtime, args[0])); return SOK_VM_OK;
        }
        if (sok_object_type(args[0]) == SOK_OBJECT_DICTIONARY) {
            *out = sok_integer((double)sok_dictionary_length(runtime, args[0])); return SOK_VM_OK;
        }
        if (sok_object_type(args[0]) == SOK_OBJECT_BYTE_BUFFER) {
            size_t byte_length = 0U;
            if (!sok_byte_buffer_value_length(runtime, args[0], &byte_length))
                return SOK_VM_TYPE_ERROR;
            *out = sok_integer((double)byte_length);
            return SOK_VM_OK;
        }
        return SOK_VM_TYPE_ERROR;
    case SOK_BUILTIN_KONCI: {
        SokValue keys;
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_DICTIONARY) return SOK_VM_TYPE_ERROR;
        keys = sok_list_new(runtime);
        if (sok_value_type(keys) != SOK_VALUE_OBJECT) return SOK_VM_OUT_OF_MEMORY;
        if (!sok_root_push(runtime, keys)) return SOK_VM_OUT_OF_MEMORY;
        size_t key_count = sok_dictionary_length(runtime, args[0]);
        for (size_t i = 0U; i < key_count; i++) {
            SokValue key;
            if (!sok_dictionary_key_at(runtime, args[0], i, &key) ||
                !sok_list_append(runtime, keys, key)) {
                (void)sok_root_pop(runtime, 1U);
                return SOK_VM_OUT_OF_MEMORY;
            }
        }
        (void)sok_root_pop(runtime, 1U);
        *out = keys;
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_NILAI: {
        SokValue values;
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_DICTIONARY) return SOK_VM_TYPE_ERROR;
        values = sok_list_new(runtime);
        if (sok_value_type(values) != SOK_VALUE_OBJECT) return SOK_VM_OUT_OF_MEMORY;
        if (!sok_root_push(runtime, values)) return SOK_VM_OUT_OF_MEMORY;
        size_t value_count = sok_dictionary_length(runtime, args[0]);
        for (size_t i = 0U; i < value_count; i++) {
            SokValue item;
            if (!sok_dictionary_value_at(runtime, args[0], i, &item) ||
                !sok_list_append(runtime, values, item)) {
                (void)sok_root_pop(runtime, 1U);
                return SOK_VM_OUT_OF_MEMORY;
            }
        }
        (void)sok_root_pop(runtime, 1U);
        *out = values;
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_ASUPKEUN:
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_LIST) return SOK_VM_TYPE_ERROR;
        return sok_list_append(runtime, args[0], args[1]) ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    case SOK_BUILTIN_MUTLAK:
    case SOK_BUILTIN_BULEUDKEUN:
    case SOK_BUILTIN_HANDAP:
    case SOK_BUILTIN_LUHUR:
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_number(args[0], &number)) return SOK_VM_TYPE_ERROR;
        if (!isfinite(number)) return SOK_VM_ARITHMETIC_ERROR;
        {
            bool preserve_integer = sok_value_is_integer(args[0]);
            if (id == SOK_BUILTIN_MUTLAK) number = fabs(number);
            else if (id == SOK_BUILTIN_HANDAP) { number = floor(number); preserve_integer = true; }
            else if (id == SOK_BUILTIN_LUHUR) { number = ceil(number); preserve_integer = true; }
            else { number = number >= 0.0 ? floor(number + 0.5) : ceil(number - 0.5); preserve_integer = true; }
            *out = builtin_numeric_result(number, preserve_integer);
        }
        return SOK_VM_OK;
    case SOK_BUILTIN_GEDEKEUN:
    case SOK_BUILTIN_LEUTIKKEUN: {
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length)) return SOK_VM_TYPE_ERROR;
        char *copy = length == 0U ? NULL : (char *)malloc(length);
        if (length != 0U && copy == NULL) return SOK_VM_OUT_OF_MEMORY;
        for (size_t i = 0U; i < length; i++) {
            unsigned char ch = (unsigned char)bytes[i];
            copy[i] = (char)(id == SOK_BUILTIN_GEDEKEUN && ch >= 'a' && ch <= 'z'
                ? ch - ('a' - 'A') : id == SOK_BUILTIN_LEUTIKKEUN && ch >= 'A' && ch <= 'Z'
                ? ch + ('a' - 'A') : ch);
        }
        *out = sok_string(runtime, copy, length); free(copy);
        return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    case SOK_BUILTIN_AYA:
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length) ||
            !sok_value_as_string(args[1], &other, &other_length)) return SOK_VM_TYPE_ERROR;
        {
            bool found = other_length == 0U;
            if (!found && other_length <= length) {
                for (size_t i = 0U; i <= length - other_length; i++) {
                    if (memcmp(bytes + i, other, other_length) == 0) {
                        found = true;
                        break;
                    }
                }
            }
            *out = sok_bool(found);
        }
        return SOK_VM_OK;
    case SOK_BUILTIN_KANA_TEKS: {
        char buffer[64];
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (args[0].type == SOK_VALUE_NULL) { *out = sok_string(runtime, "kosong", 6U); }
        else if (args[0].type == SOK_VALUE_BOOL) {
            const char *word = args[0].as.boolean ? "leres" : "salah";
            *out = sok_string(runtime, word, strlen(word));
        } else if (args[0].type == SOK_VALUE_NUMBER) {
            int n;
            if (sok_value_is_integer(args[0])) {
                n = snprintf(buffer, sizeof(buffer), "%.0f", args[0].as.number);
            } else {
                n = snprintf(buffer, sizeof(buffer), "%.15g", args[0].as.number);
                if (n >= 0 && (size_t)n < sizeof(buffer) &&
                    strchr(buffer, '.') == NULL && strchr(buffer, 'e') == NULL &&
                    strchr(buffer, 'E') == NULL) {
                    if ((size_t)n + 2U >= sizeof(buffer)) return SOK_VM_ARITHMETIC_ERROR;
                    buffer[n++] = '.'; buffer[n++] = '0'; buffer[n] = '\0';
                }
            }
            if (n < 0 || (size_t)n >= sizeof(buffer)) return SOK_VM_ARITHMETIC_ERROR;
            *out = sok_string(runtime, buffer, (size_t)n);
        } else if (sok_value_as_string(args[0], &bytes, &length)) {
            *out = sok_string(runtime, bytes, length);
        } else return SOK_VM_TYPE_ERROR;
        return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }

    case SOK_BUILTIN_CABUT: {
        size_t index;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_LIST) return SOK_VM_TYPE_ERROR;
        if (!normalize_index(args[1], sok_list_length(runtime, args[0]), &index))
            return SOK_VM_INDEX_ERROR;
        return sok_list_remove_at(runtime, args[0], index, out)
            ? SOK_VM_OK : SOK_VM_INDEX_ERROR;
    }
    case SOK_BUILTIN_PANGTINU:
    case SOK_BUILTIN_PANGHANDAP: {
        size_t length;
        double current, best;
        SokValue list = args[0], first_item, best_item;
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(list) != SOK_OBJECT_LIST) return SOK_VM_TYPE_ERROR;
        length = sok_list_length(runtime, list);
        if (length == 0U || !sok_list_get(runtime, list, 0U, &first_item))
            return SOK_VM_TYPE_ERROR;
        if (!sok_value_as_number(first_item, &best)) return SOK_VM_TYPE_ERROR;
        best_item = first_item;
        if (!isfinite(best)) return SOK_VM_ARITHMETIC_ERROR;
        for (size_t i = 1U; i < length; i++) {
            SokValue item;
            if (!sok_list_get(runtime, list, i, &item) ||
                !sok_value_as_number(item, &current)) return SOK_VM_TYPE_ERROR;
            if (!isfinite(current)) return SOK_VM_ARITHMETIC_ERROR;
            if ((id == SOK_BUILTIN_PANGTINU && current > best) ||
                (id == SOK_BUILTIN_PANGHANDAP && current < best)) {
                best = current;
                best_item = item;
            }
        }
        *out = best_item; return SOK_VM_OK;
    }
    case SOK_BUILTIN_RAPIHKEUN: {
        size_t first = 0U, last;
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length)) return SOK_VM_TYPE_ERROR;
        last = length;
        while (first < last && (bytes[first] == ' ' || bytes[first] == '\t' ||
               bytes[first] == '\n' || bytes[first] == '\r' ||
               bytes[first] == '\f' || bytes[first] == '\v')) first++;
        while (last > first && (bytes[last - 1U] == ' ' || bytes[last - 1U] == '\t' ||
               bytes[last - 1U] == '\n' || bytes[last - 1U] == '\r' ||
               bytes[last - 1U] == '\f' || bytes[last - 1U] == '\v')) last--;
        *out = sok_string(runtime, bytes + first, last - first);
        return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    case SOK_BUILTIN_POTONG: {
        SokValue list;
        size_t position = 0U;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length) ||
            !sok_value_as_string(args[1], &other, &other_length)) return SOK_VM_TYPE_ERROR;
        if (other_length == 0U) return SOK_VM_TYPE_ERROR;
        list = sok_list_new(runtime);
        if (sok_value_type(list) != SOK_VALUE_OBJECT) return SOK_VM_OUT_OF_MEMORY;
        for (;;) {
            size_t match = position;
            bool found = false;
            while (match <= length && other_length <= length - match) {
                if (memcmp(bytes + match, other, other_length) == 0) {
                    found = true;
                    break;
                }
                match++;
            }
            if (!found) match = length;
            SokValue part = sok_string(runtime, bytes + position, match - position);
            if (sok_value_type(part) != SOK_VALUE_OBJECT ||
                !sok_list_append(runtime, list, part)) return SOK_VM_OUT_OF_MEMORY;
            if (!found) break;
            position = match + other_length;
        }
        *out = list; return SOK_VM_OK;
    }
    case SOK_BUILTIN_GANTI: {
        size_t matches = 0U, output_length, written = 0U;
        char *buffer;
        const char *replacement = NULL;
        size_t replacement_length = 0U;
        if (count != 3U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length) ||
            !sok_value_as_string(args[1], &other, &other_length) ||
            !sok_value_as_string(args[2], &replacement, &replacement_length))
            return SOK_VM_TYPE_ERROR;
        if (other_length == 0U) {
            *out = sok_string(runtime, bytes, length);
            return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
        }
        for (size_t i = 0U; i + other_length <= length;) {
            if (memcmp(bytes + i, other, other_length) == 0) {
                matches++;
                i += other_length;
            } else i++;
        }
        output_length = length;
        if (replacement_length >= other_length) {
            size_t extra = replacement_length - other_length;
            if (extra != 0U && matches > (SIZE_MAX - length) / extra)
                return SOK_VM_OUT_OF_MEMORY;
            output_length = length + matches * extra;
        } else {
            output_length = length - matches * (other_length - replacement_length);
        }
        buffer = output_length == 0U ? NULL : (char *)malloc(output_length);
        if (output_length != 0U && buffer == NULL) return SOK_VM_OUT_OF_MEMORY;
        for (size_t i = 0U; i < length;) {
            if (i + other_length <= length &&
                memcmp(bytes + i, other, other_length) == 0) {
                if (replacement_length != 0U) {
                    memcpy(buffer + written, replacement, replacement_length);
                    written += replacement_length;
                }
                i += other_length;
            } else buffer[written++] = bytes[i++];
        }
        *out = sok_string(runtime, buffer, written);
        free(buffer);
        return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    case SOK_BUILTIN_KANA_ANGKA: {
        char *end = NULL;
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length)) return SOK_VM_TYPE_ERROR;
        if (memchr(bytes, '\0', length) != NULL) return SOK_VM_ARITHMETIC_ERROR;
        if (length == SIZE_MAX) return SOK_VM_OUT_OF_MEMORY;
        char *copy = (char *)malloc(length + 1U);
        if (copy == NULL) return SOK_VM_OUT_OF_MEMORY;
        memcpy(copy, bytes, length); copy[length] = '\0';
        errno = 0;
        number = strtod(copy, &end);
        while (end != NULL && (*end == ' ' || *end == '\t' || *end == '\n' ||
               *end == '\r' || *end == '\f' || *end == '\v')) end++;
        if (end == copy || end == NULL || end != copy + length ||
            errno == ERANGE || !isfinite(number)) {
            free(copy); return SOK_VM_ARITHMETIC_ERROR;
        }
        size_t syntax_start = 0U;
        while (syntax_start < length &&
               (bytes[syntax_start] == 32U ||
                ((unsigned char)bytes[syntax_start] >= 9U &&
                 (unsigned char)bytes[syntax_start] <= 13U)))
            syntax_start++;
        if (syntax_start < length &&
            (bytes[syntax_start] == '+' || bytes[syntax_start] == '-'))
            syntax_start++;
        bool hexadecimal = syntax_start + 1U < length &&
            bytes[syntax_start] == '0' &&
            (bytes[syntax_start + 1U] == 'x' || bytes[syntax_start + 1U] == 'X');
        bool parsed_as_float = memchr(bytes, '.', length) != NULL ||
            (hexadecimal
                ? memchr(bytes, 'p', length) != NULL ||
                  memchr(bytes, 'P', length) != NULL
                : memchr(bytes, 'e', length) != NULL ||
                  memchr(bytes, 'E', length) != NULL);
        free(copy);
        bool safe_integer = fabs(number) <= 9007199254740991.0;
        *out = (!parsed_as_float && safe_integer) ?
            sok_integer(number) : sok_float(number);
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_JINIS: {
        const char *type = "teu dipikawanoh";
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (args[0].type == SOK_VALUE_NULL) type = "kosong";
        else if (args[0].type == SOK_VALUE_BOOL) type = "boolean";
        else if (args[0].type == SOK_VALUE_NUMBER) type = "angka";
        else if (sok_value_as_string(args[0], &bytes, &length)) type = "teks";
        else if (sok_object_type(args[0]) == SOK_OBJECT_LIST) type = "list";
        else if (sok_object_type(args[0]) == SOK_OBJECT_DICTIONARY) type = "kamus";
        else if (sok_object_type(args[0]) == SOK_OBJECT_CLOSURE) type = "fungsi";
        else if (sok_object_type(args[0]) == SOK_OBJECT_BYTE_BUFFER) type = "byte";
        *out = sok_string(runtime, type, strlen(type));
        return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    case SOK_BUILTIN_PANJANG_BYTE:
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length))
            return SOK_VM_TYPE_ERROR;
        *out = sok_integer((double)length);
        return SOK_VM_OK;
    case SOK_BUILTIN_TRUSTED_VM_PROBE:
        if (count != 0U) return SOK_VM_ARITY_ERROR;
        *out = sok_string(runtime, "SOK_VM_PRIVATE_OK", 17U);
        return sok_value_type(*out) == SOK_VALUE_OBJECT
            ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    case SOK_BUILTIN_BACA_BYTE_TEKS: {
        double raw_index;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length) ||
            !sok_value_as_number(args[1], &raw_index) ||
            !sok_value_is_integer(args[1]) || !isfinite(raw_index))
            return SOK_VM_TYPE_ERROR;
        if (raw_index < 0.0 || raw_index >= (double)length)
            return SOK_VM_INDEX_ERROR;
        *out = sok_integer((double)(unsigned char)bytes[(size_t)raw_index]);
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_JIEUN_BYTE:
        if (count != 0U) return SOK_VM_ARITY_ERROR;
        *out = sok_byte_buffer_value_new(runtime);
        return sok_value_type(*out) == SOK_VALUE_OBJECT
            ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    case SOK_BUILTIN_BACA_BYTE: {
        double raw_index;
        size_t byte_length = 0U;
        uint8_t byte = 0U;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_BYTE_BUFFER)
            return SOK_VM_TYPE_ERROR;
        if (!sok_value_as_number(args[1], &raw_index) ||
            !sok_value_is_integer(args[1])) return SOK_VM_TYPE_ERROR;
        if (raw_index < 0.0 ||
            !sok_byte_buffer_value_length(runtime, args[0], &byte_length) ||
            raw_index >= (double)byte_length)
            return SOK_VM_INDEX_ERROR;
        if (!sok_byte_buffer_value_get(runtime, args[0],
                                       (size_t)raw_index, &byte))
            return SOK_VM_INDEX_ERROR;
        *out = sok_integer((double)byte);
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_TAMBAH_BYTE: {
        double raw_byte;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_BYTE_BUFFER)
            return SOK_VM_TYPE_ERROR;
        if (!sok_value_as_number(args[1], &raw_byte) ||
            !sok_value_is_integer(args[1])) return SOK_VM_TYPE_ERROR;
        if (raw_byte < 0.0 || raw_byte > 255.0)
            return SOK_VM_ARITHMETIC_ERROR;
        return sok_byte_buffer_value_append(runtime, args[0],
                                            (uint32_t)raw_byte)
            ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    case SOK_BUILTIN_SALIN_BYTE:
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_BYTE_BUFFER)
            return SOK_VM_TYPE_ERROR;
        *out = sok_byte_buffer_value_clone(runtime, args[0]);
        return sok_value_type(*out) == SOK_VALUE_OBJECT
            ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    case SOK_BUILTIN_TAMBAH_F64_BYTE: {
        uint64_t bits = 0U;
        uint8_t raw[8];
        SokByteBuffer *buffer;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_BYTE_BUFFER ||
            args[1].type != SOK_VALUE_NUMBER) return SOK_VM_TYPE_ERROR;
        buffer = sok_byte_buffer_value_borrow_native(runtime, args[0]);
        if (buffer == NULL) return SOK_VM_TYPE_ERROR;
        memcpy(&bits, &args[1].as.number, sizeof(bits));
        for (size_t i = 0U; i < sizeof(raw); i++)
            raw[i] = (uint8_t)(bits >> (i * 8U));
        for (size_t i = 0U; i < sizeof(raw); i++) {
            SokByteBufferCode code = sok_byte_buffer_append(buffer, raw[i]);
            if (code != SOK_BYTE_BUFFER_OK)
                return code == SOK_BYTE_BUFFER_RESOURCE_LIMIT ||
                       code == SOK_BYTE_BUFFER_INVALID_BYTE
                    ? SOK_VM_ARITHMETIC_ERROR
                    : code == SOK_BYTE_BUFFER_INVALID_ARGUMENT
                    ? SOK_VM_TYPE_ERROR : SOK_VM_OUT_OF_MEMORY;
        }
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_BACA_F64_BYTE: {
        uint64_t bits = 0U;
        uint8_t byte = 0U;
        double number = 0.0;
        size_t length = 0U;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (sok_object_type(args[0]) != SOK_OBJECT_BYTE_BUFFER ||
            !sok_value_as_number(args[1], &number) ||
            !sok_value_is_integer(args[1]) || !isfinite(number))
            return SOK_VM_TYPE_ERROR;
        if (number < 0.0 ||
            !sok_byte_buffer_value_length(runtime, args[0], &length) ||
            number > (double)length || length - (size_t)number < 8U)
            return SOK_VM_INDEX_ERROR;
        for (size_t i = 0U; i < 8U; i++) {
            if (!sok_byte_buffer_value_get(runtime, args[0],
                                          (size_t)number + i, &byte))
                return SOK_VM_INDEX_ERROR;
            bits |= (uint64_t)byte << (i * 8U);
        }
        memcpy(&number, &bits, sizeof(number));
        *out = sok_float(number);
        return SOK_VM_OK;
    }
    case SOK_BUILTIN_BACA_FILE_BYTE: {
        SokByteBuffer *buffer = NULL;
        SokVMExecutionCode code;
        if (count != 1U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length)) return SOK_VM_TYPE_ERROR;
        if (memchr(bytes, 0, length) != NULL) return SOK_VM_FILE_PATH_ERROR;
        if (file_capability == NULL || file_capability->read_file == NULL)
            return SOK_VM_FILE_ACCESS_UNAVAILABLE;
        code = file_capability->read_file(file_capability->context, bytes, length, &buffer);
        if (code != SOK_VM_OK) {
            sok_byte_buffer_release(buffer);
            return code;
        }
        if (buffer == NULL) return SOK_VM_FILE_IO_ERROR;
        *out = sok_byte_buffer_value_adopt_native(runtime, buffer);
        return sok_value_type(*out) == SOK_VALUE_OBJECT ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    case SOK_BUILTIN_TULIS_FILE_BYTE: {
        SokByteBuffer *buffer;
        if (count != 2U) return SOK_VM_ARITY_ERROR;
        if (!sok_value_as_string(args[0], &bytes, &length) ||
            sok_object_type(args[1]) != SOK_OBJECT_BYTE_BUFFER) return SOK_VM_TYPE_ERROR;
        if (memchr(bytes, 0, length) != NULL) return SOK_VM_FILE_PATH_ERROR;
        if (file_capability == NULL || file_capability->write_file == NULL)
            return SOK_VM_FILE_ACCESS_UNAVAILABLE;
        buffer = sok_byte_buffer_value_borrow_native(runtime, args[1]);
        if (buffer == NULL) return SOK_VM_TYPE_ERROR;
        return file_capability->write_file(file_capability->context, bytes, length, buffer);
    }
    default: return SOK_VM_TYPE_ERROR;
    }
}

static bool normalize_index(SokValue index_value, size_t length, size_t *out) {
    double raw;
    double normalized;
    if (out == NULL || !sok_value_as_number(index_value, &raw) ||
        !isfinite(raw) || floor(raw) != raw)
        return false;
    normalized = raw < 0.0 ? raw + (double)length : raw;
    if (normalized < 0.0 || normalized >= (double)length)
        return false;
    *out = (size_t)normalized;
    return true;
}

static size_t utf8_width(const unsigned char *bytes, size_t remaining) {
    unsigned char first = bytes[0];
    size_t width = first < 0x80U ? 1U :
                   (first >= 0xC2U && first <= 0xDFU) ? 2U :
                   (first >= 0xE0U && first <= 0xEFU) ? 3U :
                   (first >= 0xF0U && first <= 0xF4U) ? 4U : 1U;
    if (width > remaining) return 1U;
    for (size_t i = 1U; i < width; i++)
        if ((bytes[i] & 0xC0U) != 0x80U) return 1U;
    return width;
}

static bool string_codepoint_at(SokValue string_value, size_t index,
                                const char **bytes, size_t *length) {
    const char *source = NULL;
    size_t source_length = 0U, position = 0U, current = 0U;
    if (!sok_value_as_string(string_value, &source, &source_length))
        return false;
    while (position < source_length) {
        size_t width = utf8_width((const unsigned char *)source + position,
                                  source_length - position);
        if (current == index) {
            *bytes = source + position;
            *length = width;
            return true;
        }
        position += width;
        current++;
    }
    return false;
}

static SokVMExecutionCode build_list(SokRuntime *runtime, SokVMStack *stack,
                                     size_t count, SokValue *out) {
    SokValue *items;
    SokValue list;
    if (count > SIZE_MAX / sizeof(SokValue))
        return SOK_VM_OUT_OF_MEMORY;
    items = count == 0U ? NULL :
        (SokValue *)malloc(count * sizeof(SokValue));
    if (count != 0U && items == NULL) return SOK_VM_OUT_OF_MEMORY;
    for (size_t i = count; i > 0U; i--) {
        if (!stack_pop(stack, &items[i - 1U])) {
            free(items);
            return SOK_VM_STACK_UNDERFLOW;
        }
    }
    list = sok_list_new(runtime);
    if (sok_value_type(list) != SOK_VALUE_OBJECT) {
        free(items);
        return SOK_VM_OUT_OF_MEMORY;
    }
    /* Collection operations do not trigger GC; operands are restored in source order. */
    for (size_t i = 0U; i < count; i++) {
        if (!sok_list_append(runtime, list, items[i])) {
            free(items);
            return SOK_VM_OUT_OF_MEMORY;
        }
    }
    free(items);
    *out = list;
    return SOK_VM_OK;
}

static SokVMExecutionCode build_dictionary(SokRuntime *runtime,
                                           SokVMStack *stack,
                                           size_t count, SokValue *out) {
    SokValue *pairs;
    SokValue dictionary;
    if (count > SIZE_MAX / (2U * sizeof(SokValue)))
        return SOK_VM_OUT_OF_MEMORY;
    pairs = count == 0U ? NULL :
        (SokValue *)malloc(count * 2U * sizeof(SokValue));
    if (count != 0U && pairs == NULL) return SOK_VM_OUT_OF_MEMORY;
    for (size_t i = count; i > 0U; i--) {
        if (!stack_pop(stack, &pairs[(i - 1U) * 2U + 1U]) ||
            !stack_pop(stack, &pairs[(i - 1U) * 2U])) {
            free(pairs);
            return SOK_VM_STACK_UNDERFLOW;
        }
    }
    dictionary = sok_dictionary_new(runtime);
    if (sok_value_type(dictionary) != SOK_VALUE_OBJECT) {
        free(pairs);
        return SOK_VM_OUT_OF_MEMORY;
    }
    /* Apply pairs in source order so later duplicate keys overwrite earlier ones. */
    for (size_t i = 0U; i < count; i++) {
        if (!sok_dictionary_set(runtime, dictionary, pairs[i * 2U],
                                pairs[i * 2U + 1U])) {
            free(pairs);
            return SOK_VM_TYPE_ERROR;
        }
    }
    free(pairs);
    *out = dictionary;
    return SOK_VM_OK;
}

static SokVMExecutionCode get_index(SokRuntime *runtime, SokValue target,
                                    SokValue index, SokValue *out) {
    double raw;
    size_t normalized;
    if (sok_object_type(target) == SOK_OBJECT_LIST) {
        size_t length = sok_list_length(runtime, target);
        if (!normalize_index(index, length, &normalized))
            return SOK_VM_INDEX_ERROR;
        return sok_list_get(runtime, target, normalized, out)
            ? SOK_VM_OK : SOK_VM_INDEX_ERROR;
    }
    if (sok_object_type(target) == SOK_OBJECT_DICTIONARY)
        return sok_dictionary_get(runtime, target, index, out)
            ? SOK_VM_OK : SOK_VM_KEY_ERROR;
    if (sok_object_type(target) == SOK_OBJECT_STRING) {
        const char *character;
        size_t character_length;
        const char *all_bytes;
        size_t byte_length, codepoints = 0U, position = 0U;
        if (!sok_value_as_number(index, &raw) || !isfinite(raw) ||
            floor(raw) != raw ||
            !sok_value_as_string(target, &all_bytes, &byte_length))
            return SOK_VM_TYPE_ERROR;
        while (position < byte_length) {
            position += utf8_width((const unsigned char *)all_bytes + position,
                                   byte_length - position);
            codepoints++;
        }
        if (!normalize_index(index, codepoints, &normalized) ||
            !string_codepoint_at(target, normalized, &character, &character_length))
            return SOK_VM_INDEX_ERROR;
        *out = sok_string(runtime, character, character_length);
        return sok_value_type(*out) == SOK_VALUE_OBJECT
            ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }
    return SOK_VM_TYPE_ERROR;
}

static SokVMExecutionCode store_index(SokRuntime *runtime, SokValue target,
                                      SokValue index, SokValue value) {
    size_t normalized;
    if (sok_object_type(target) == SOK_OBJECT_LIST) {
        size_t length = sok_list_length(runtime, target);
        if (!normalize_index(index, length, &normalized))
            return SOK_VM_INDEX_ERROR;
        return sok_list_set(runtime, target, normalized, value)
            ? SOK_VM_OK : SOK_VM_INDEX_ERROR;
    }
    if (sok_object_type(target) == SOK_OBJECT_DICTIONARY)
        return sok_dictionary_set(runtime, target, index, value)
            ? SOK_VM_OK : SOK_VM_TYPE_ERROR;
    return SOK_VM_TYPE_ERROR;
}

static bool string_compare(SokValue left, SokValue right, int *comparison) {
    const char *left_bytes = NULL, *right_bytes = NULL;
    size_t left_length = 0U, right_length = 0U;
    size_t common;
    int order;
    if (comparison == NULL ||
        !sok_value_as_string(left, &left_bytes, &left_length) ||
        !sok_value_as_string(right, &right_bytes, &right_length))
        return false;
    common = left_length < right_length ? left_length : right_length;
    order = common == 0U ? 0 : memcmp(left_bytes, right_bytes, common);
    if (order == 0) {
        if (left_length < right_length) order = -1;
        else if (left_length > right_length) order = 1;
    }
    *comparison = order < 0 ? -1 : (order > 0 ? 1 : 0);
    return true;
}

static SokVMExecutionCode binary_operation(SokRuntime *runtime,
                                           const SokBytecodeProgram *program,
                                           uint32_t operator_index,
                                           SokValue left, SokValue right,
                                           SokValue *out) {
    const SokBytecodeConstant *constant;
    const char *op;
    size_t op_length;
    double a, b;
    int comparison;
    if (out == NULL || operator_index >= program->constant_count)
        return SOK_VM_INVALID_BYTECODE;
    constant = &program->constants[operator_index];
    if (constant->type != SOK_BC_STRING) return SOK_VM_INVALID_BYTECODE;
    op = constant->as.string.bytes;
    op_length = constant->as.string.length;

    if (op_length == 1U && op[0] == '+' &&
        sok_object_type(left) == SOK_OBJECT_STRING &&
        sok_object_type(right) == SOK_OBJECT_STRING) {
        const char *left_bytes = NULL, *right_bytes = NULL;
        size_t left_length = 0U, right_length = 0U;
        char *joined;
        if (!sok_value_as_string(left, &left_bytes, &left_length) ||
            !sok_value_as_string(right, &right_bytes, &right_length))
            return SOK_VM_TYPE_ERROR;
        if (right_length > SIZE_MAX - left_length)
            return SOK_VM_OUT_OF_MEMORY;
        joined = (char *)malloc(left_length + right_length);
        if (joined == NULL && left_length + right_length != 0U)
            return SOK_VM_OUT_OF_MEMORY;
        if (left_length != 0U) memcpy(joined, left_bytes, left_length);
        if (right_length != 0U)
            memcpy(joined + left_length, right_bytes, right_length);
        *out = sok_string(runtime, joined, left_length + right_length);
        free(joined);
        return sok_value_type(*out) == SOK_VALUE_OBJECT
            ? SOK_VM_OK : SOK_VM_OUT_OF_MEMORY;
    }

    if (op_length == 2U && (memcmp(op, "==", 2U) == 0 ||
                            memcmp(op, "!=", 2U) == 0)) {
        bool equal = false;
        if ((left.type == SOK_VALUE_BOOL && right.type == SOK_VALUE_NUMBER) ||
            (left.type == SOK_VALUE_NUMBER && right.type == SOK_VALUE_BOOL)) {
            double left_number, right_number;
            if (!value_as_sok_number(left, &left_number) ||
                !value_as_sok_number(right, &right_number))
                return SOK_VM_TYPE_ERROR;
            equal = left_number == right_number;
        } else if (left.type != right.type) {
            equal = false;
        } else if (left.type == SOK_VALUE_NULL) {
            equal = true;
        } else if (left.type == SOK_VALUE_BOOL) {
            equal = left.as.boolean == right.as.boolean;
        } else if (left.type == SOK_VALUE_NUMBER) {
            equal = left.as.number == right.as.number;
        } else if (left.type == SOK_VALUE_OBJECT) {
            if (sok_object_type(left) == SOK_OBJECT_STRING &&
                sok_object_type(right) == SOK_OBJECT_STRING) {
                if (!string_compare(left, right, &comparison))
                    return SOK_VM_TYPE_ERROR;
                equal = comparison == 0;
            } else {
                equal = left.as.object == right.as.object;
            }
        }
        *out = sok_bool(memcmp(op, "==", 2U) == 0 ? equal : !equal);
        return SOK_VM_OK;
    }

    if (op_length == 1U && op[0] == '+' &&
        value_as_sok_number(left, &a) && value_as_sok_number(right, &b)) {
        double computed = a + b;
        if (!isfinite(computed)) return SOK_VM_ARITHMETIC_ERROR;
        *out = (value_is_integer_like(left) && value_is_integer_like(right) &&
                trunc(computed) == computed &&
                fabs(computed) <= 9007199254740991.0)
            ? sok_integer(computed) : sok_float(computed);
        return SOK_VM_OK;
    }
    if (op_length == 1U && op[0] == '-' &&
        value_as_sok_number(left, &a) && value_as_sok_number(right, &b)) {
        double computed = a - b;
        if (!isfinite(computed)) return SOK_VM_ARITHMETIC_ERROR;
        *out = (value_is_integer_like(left) && value_is_integer_like(right) &&
                trunc(computed) == computed &&
                fabs(computed) <= 9007199254740991.0)
            ? sok_integer(computed) : sok_float(computed);
        return SOK_VM_OK;
    }
    if (op_length == 1U && op[0] == '*' &&
        value_as_sok_number(left, &a) && value_as_sok_number(right, &b)) {
        double computed = a * b;
        if (!isfinite(computed)) return SOK_VM_ARITHMETIC_ERROR;
        *out = (value_is_integer_like(left) && value_is_integer_like(right) &&
                trunc(computed) == computed &&
                fabs(computed) <= 9007199254740991.0)
            ? sok_integer(computed) : sok_float(computed);
        return SOK_VM_OK;
    }
    if (op_length == 1U && op[0] == '/' &&
        value_as_sok_number(left, &a) && value_as_sok_number(right, &b)) {
        double computed;
        if (b == 0.0) return SOK_VM_ARITHMETIC_ERROR;
        computed = a / b;
        if (!isfinite(computed)) return SOK_VM_ARITHMETIC_ERROR;
        *out = sok_float(computed);
        return SOK_VM_OK;
    }
    if (op_length == 1U && op[0] == '%' &&
        value_as_sok_number(left, &a) && value_as_sok_number(right, &b)) {
        double remainder;
        if (b == 0.0) return SOK_VM_ARITHMETIC_ERROR;
        remainder = fmod(a, b);
        if (!isfinite(remainder)) return SOK_VM_ARITHMETIC_ERROR;
        if (remainder != 0.0 && ((remainder < 0.0) != (b < 0.0)))
            remainder += b;
        if (!isfinite(remainder)) return SOK_VM_ARITHMETIC_ERROR;
        *out = (value_is_integer_like(left) && value_is_integer_like(right) &&
                 trunc(remainder) == remainder &&
                 fabs(remainder) <= 9007199254740991.0)
            ? sok_integer(remainder) : sok_float(remainder);
        return SOK_VM_OK;
    }

    if ((op_length == 1U && (op[0] == '<' || op[0] == '>')) ||
        (op_length == 2U && (memcmp(op, "<=", 2U) == 0 ||
                             memcmp(op, ">=", 2U) == 0))) {
        if (value_as_sok_number(left, &a) && value_as_sok_number(right, &b)) {
            comparison = a < b ? -1 : (a > b ? 1 : 0);
        } else if (!string_compare(left, right, &comparison)) {
            return SOK_VM_TYPE_ERROR;
        }
        if (op[0] == '<')
            *out = sok_bool(op_length == 1U ? comparison < 0 : comparison <= 0);
        else
            *out = sok_bool(op_length == 1U ? comparison > 0 : comparison >= 0);
        return SOK_VM_OK;
    }
    return SOK_VM_TYPE_ERROR;
}

static SokVMResult vm_execute_in_environment_with_context(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue initial_environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context,
                           bool register_trusted_image,
                           bool inject_trusted_probe,
                           SokBytecodeImage *provided_image) {
    SokVMStack stack = { runtime, NULL, 0U, 0U, 0U };
    SokBytecodeValidationResult validation;
    SokVMResult result = vm_result(SOK_VM_OK, 0U, SOK_BC_VALID);
    size_t ip = 0U, root_base = 0U, environment_root = 0U;
    SokValue environment = initial_environment;
    SokBytecodeImage *active_image = NULL;
    const SokBytecodeProgram *active_program = program;
    size_t vm_root_count = 0U;
    SokVMIterator *iterators = NULL;
    size_t iterator_count = 0U, iterator_capacity = 0U;
    SokVMCallFrame *calls = NULL;
    size_t call_count = 0U, call_capacity = 0U;

    if (runtime == NULL || program == NULL)
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);

    validation = sok_bytecode_validate(program);
    if (validation.code != SOK_BC_VALID)
        return vm_result(SOK_VM_INVALID_BYTECODE,
                         validation.instruction_offset, validation.code);

    active_image = provided_image != NULL
        ? sok_bytecode_image_retain(provided_image)
        : sok_bytecode_image_new(program);
    if (active_image == NULL)
        return vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
    active_program = sok_bytecode_image_program(active_image);

    if (register_trusted_image) {
        if (trusted_context == NULL ||
            (trusted_context->trusted_image != NULL &&
             trusted_context->trusted_image != active_image)) {
            sok_bytecode_image_release(active_image);
            return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_VALID);
        }
        if (trusted_context->trusted_image == NULL) {
            trusted_context->trusted_image = sok_bytecode_image_retain(active_image);
            if (trusted_context->trusted_image == NULL) {
                sok_bytecode_image_release(active_image);
                return vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
            }
        }
    }

    root_base = sok_root_depth(runtime);
    if (sok_value_type(environment) == SOK_VALUE_NULL)
        environment = sok_environment_new(runtime, sok_null());
    else if (sok_value_type(environment) != SOK_VALUE_OBJECT ||
             sok_object_type(environment) != SOK_OBJECT_ENVIRONMENT) {
        sok_bytecode_image_release(active_image);
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_VALID);
    }
    if (sok_value_type(environment) != SOK_VALUE_OBJECT) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    if (!sok_root_push(runtime, environment)) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    vm_root_count++;
    if (!sok_root_push(runtime, environment)) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    vm_root_count++;
    environment_root = root_base + 1U;
    if (environment_is_root(runtime, environment) &&
        !install_global_builtins(runtime, environment)) {
        result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
        goto finished;
    }
    if (inject_trusted_probe) {
        if (trusted_context == NULL || trusted_context->trusted_image != active_image) {
            result = vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_VALID);
            goto finished;
        }
        SokValue probe_name = sok_string(runtime, "__sok_vm_private_probe", 22U);
        SokValue probe_function = sok_null();
        if (sok_value_type(probe_name) != SOK_VALUE_OBJECT ||
            sok_environment_has_local(runtime, environment, probe_name) ||
            !sok_root_push(runtime, probe_name)) {
            result = vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_VALID);
            goto finished;
        }
        probe_function = sok_closure_new(
            runtime, SOK_BUILTIN_FUNCTION_BASE + SOK_BUILTIN_TRUSTED_VM_PROBE,
            environment);
        if (sok_value_type(probe_function) != SOK_VALUE_OBJECT ||
            !sok_root_push(runtime, probe_function) ||
            !sok_environment_define_binding(runtime, environment, probe_name,
                                             probe_function, false)) {
            (void)sok_root_pop(runtime, 1U);
            result = vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
            goto finished;
        }
        (void)sok_root_pop(runtime, 2U);
    }

    while (ip < active_program->instruction_count) {
        size_t offset = ip;
        if (call_count != 0U && ip >= calls[call_count - 1U].function_end) {
            result = vm_result(SOK_VM_RETURN_ERROR, ip, SOK_BC_VALID);
            goto finished;
        }
        const SokBytecodeInstruction *instruction = &active_program->instructions[ip++];
        SokValue value = sok_null();

        switch (instruction->opcode) {
        case SOK_BC_IMPORT: {
            SokValue module_name_value = sok_null();
            const char *module_name = NULL;
            size_t module_name_length = 0U;
            if (importer == NULL ||
                !name_constant(runtime, active_program, instruction->a,
                               &module_name_value) ||
                !sok_value_as_string(module_name_value, &module_name,
                                     &module_name_length)) {
                result = vm_result(importer == NULL ? SOK_VM_IMPORT_ERROR
                                                    : SOK_VM_INVALID_BYTECODE,
                                   offset, SOK_BC_VALID);
                goto finished;
            }
            if (!sok_root_push(runtime, module_name_value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            bool imported = importer(importer_context, runtime, module_name,
                                     module_name_length, environment);
            (void)sok_root_pop(runtime, 1U);
            if (!imported) {
                result = vm_result(SOK_VM_IMPORT_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_HALT:
            goto finished;
        case SOK_BC_CONST:
            if (!constant_to_value(runtime, &active_program->constants[instruction->a], &value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(stack.count >= SOK_VM_DEFAULT_MAX_STACK
                                   ? SOK_VM_STACK_LIMIT : SOK_VM_OUT_OF_MEMORY,
                                   offset, SOK_BC_VALID);
                goto finished;
            }
            break;

        case SOK_BC_MAKE_FUNCTION: {
            value = sok_closure_new_with_image(runtime, (size_t)instruction->a,
                                               environment, active_image);
            if (sok_value_type(value) != SOK_VALUE_OBJECT ||
                !stack_push(&stack, value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_LOAD:
        case SOK_BC_DEFINE:
        case SOK_BC_STORE: {
            SokValue name = sok_null();
            if (!name_constant(runtime, active_program, instruction->a, &name)) {
                result = vm_result(SOK_VM_INVALID_BYTECODE, offset, SOK_BC_INVALID_CONSTANT);
                goto finished;
            }
            if (instruction->opcode == SOK_BC_LOAD) {
                if (!sok_environment_get(runtime, environment, name, &value) &&
                    !make_builtin(runtime, environment, name, &value)) {
                    result = vm_result(SOK_VM_NAME_ERROR, offset, SOK_BC_VALID);
                    goto finished;
                }
                if (!stack_push(&stack, value)) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
            } else {
                if (!stack_pop(&stack, &value)) {
                    result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                    goto finished;
                }
                if (instruction->opcode == SOK_BC_DEFINE) {
                    if (sok_environment_has_local(runtime, environment, name)) {
                        result = vm_result(SOK_VM_DUPLICATE_BINDING, offset, SOK_BC_VALID);
                        goto finished;
                    }
                    if (!sok_environment_define_binding(runtime, environment, name,
                                                        value, instruction->b != 0U)) {
                        result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                        goto finished;
                    }
                } else if (!sok_environment_assign(runtime, environment, name, value)) {
                    SokValue existing = sok_null();
                    bool immutable =
                        sok_environment_get(runtime, environment, name, &existing);
                    result = vm_result(immutable ? SOK_VM_IMMUTABLE_ASSIGNMENT
                                                 : SOK_VM_NAME_ERROR,
                                       offset, SOK_BC_VALID);
                    goto finished;
                }
            }
            break;
        }
        case SOK_BC_ENTER_SCOPE: {
            SokValue child = sok_environment_new(runtime, environment);
            if (sok_value_type(child) != SOK_VALUE_OBJECT) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            environment = child;
            if (!sok_root_set(runtime, environment_root, environment)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_EXIT_SCOPE:
            if (!sok_environment_parent(runtime, environment, &value) ||
                sok_value_type(value) == SOK_VALUE_NULL) {
                result = vm_result(SOK_VM_SCOPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            environment = value;
            (void)sok_root_set(runtime, environment_root, environment);
            break;
        case SOK_BC_PRINT:
            if (!stack_peek(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (output != NULL) output(output_context, value);
            (void)stack_pop(&stack, &value);
            break;
        case SOK_BC_POP:
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        case SOK_BC_DUP:
            if (!stack_peek(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(stack.count >= SOK_VM_DEFAULT_MAX_STACK
                                   ? SOK_VM_STACK_LIMIT : SOK_VM_OUT_OF_MEMORY,
                                   offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        case SOK_BC_TO_BOOL:
        case SOK_BC_NOT: {
            bool truthy;
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!value_truthy(value, &truthy)) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, sok_bool(
                    instruction->opcode == SOK_BC_NOT ? !truthy : truthy))) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_NEG: {
            double number;
            bool boolean_value = false;
            bool is_boolean = false;
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (sok_value_as_bool(value, &boolean_value)) {
                number = boolean_value ? -1.0 : 0.0;
                is_boolean = true;
            } else if (!sok_value_as_number(value, &number)) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            SokValue negated = is_boolean ? sok_integer(number)
                : (sok_value_is_integer(value) ? sok_integer(-number)
                                               : sok_float(-number));
            if (!stack_push(&stack, negated)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_BINARY: {
            SokValue right, left;
            SokVMExecutionCode binary_code;
            if (!stack_pop(&stack, &right) || !stack_pop(&stack, &left)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            binary_code = binary_operation(runtime, active_program, instruction->a,
                                           left, right, &value);
            if (binary_code != SOK_VM_OK) {
                result = vm_result(binary_code, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }

        case SOK_BC_BUILD_LIST: {
            SokVMExecutionCode code = build_list(runtime, &stack,
                                                 (size_t)instruction->a, &value);
            if (code != SOK_VM_OK) {
                result = vm_result(code, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_BUILD_DICT: {
            SokVMExecutionCode code = build_dictionary(runtime, &stack,
                                                       (size_t)instruction->a, &value);
            if (code != SOK_VM_OK) {
                result = vm_result(code, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_GET_INDEX: {
            SokValue index, target;
            SokVMExecutionCode code;
            if (!stack_pop(&stack, &index) || !stack_pop(&stack, &target)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            code = get_index(runtime, target, index, &value);
            if (code != SOK_VM_OK) {
                result = vm_result(code, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!stack_push(&stack, value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_STORE_INDEX: {
            SokValue stored, index, target;
            SokVMExecutionCode code;
            if (!stack_pop(&stack, &stored) || !stack_pop(&stack, &index) ||
                !stack_pop(&stack, &target)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            code = store_index(runtime, target, index, stored);
            if (code != SOK_VM_OK) {
                result = vm_result(code, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }

        case SOK_BC_ITER_START: {
            SokValue iterable;
            size_t frame_stack_base = call_count == 0U
                ? 0U : calls[call_count - 1U].stack_base;
            if (!stack_pop(&stack, &iterable) ||
                stack.count != frame_stack_base) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (sok_object_type(iterable) != SOK_OBJECT_LIST &&
                sok_object_type(iterable) != SOK_OBJECT_STRING) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (iterator_count == iterator_capacity) {
                size_t capacity = iterator_capacity == 0U ? 8U : iterator_capacity * 2U;
                SokVMIterator *grown;
                if (capacity < iterator_capacity ||
                    capacity > SOK_VM_DEFAULT_MAX_STACK ||
                    capacity > SIZE_MAX / sizeof(SokVMIterator)) {
                    result = vm_result(SOK_VM_STACK_LIMIT, offset, SOK_BC_VALID);
                    goto finished;
                }
                grown = (SokVMIterator *)realloc(iterators,
                                                 capacity * sizeof(SokVMIterator));
                if (grown == NULL) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                iterators = grown;
                iterator_capacity = capacity;
            }
            if (!sok_root_push(runtime, iterable)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            iterators[iterator_count].iterable = iterable;
            iterators[iterator_count].index = 0U;
            iterator_count++;
            break;
        }
        case SOK_BC_ITER_NEXT: {
            SokVMIterator *iterator;
            size_t length;
            size_t frame_stack_base = call_count == 0U
                ? 0U : calls[call_count - 1U].stack_base;
            if (iterator_count == 0U || stack.count != frame_stack_base) {
                result = vm_result(SOK_VM_SCOPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            iterator = &iterators[iterator_count - 1U];
            if (sok_object_type(iterator->iterable) == SOK_OBJECT_LIST) {
                length = sok_list_length(runtime, iterator->iterable);
            } else {
                const char *bytes = NULL;
                size_t byte_length = 0U, position = 0U;
                if (!sok_value_as_string(iterator->iterable, &bytes, &byte_length)) {
                    result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                    goto finished;
                }
                length = 0U;
                while (position < byte_length) {
                    position += utf8_width((const unsigned char *)bytes + position,
                                           byte_length - position);
                    length++;
                }
            }
            if (iterator->index >= length) {
                if (!sok_root_pop(runtime, 1U)) {
                    result = vm_result(SOK_VM_SCOPE_ERROR, offset, SOK_BC_VALID);
                    goto finished;
                }
                iterator_count--;
                ip = (size_t)instruction->b;
                break;
            }
            {
                SokValue index_value = sok_integer((double)iterator->index);
                SokValue item = sok_null();
                SokValue name = sok_null();
                SokValue child;
                SokVMExecutionCode code = get_index(runtime, iterator->iterable,
                                                   index_value, &item);
                if (code != SOK_VM_OK) {
                    result = vm_result(code, offset, SOK_BC_VALID);
                    goto finished;
                }
                if (!name_constant(runtime, active_program, instruction->a, &name)) {
                    result = vm_result(SOK_VM_INVALID_BYTECODE, offset,
                                       SOK_BC_INVALID_CONSTANT);
                    goto finished;
                }
                child = sok_environment_new(runtime, environment);
                if (sok_value_type(child) != SOK_VALUE_OBJECT ||
                    !sok_root_set(runtime, environment_root, child)) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                environment = child;
                if (!sok_environment_define_binding(runtime, environment, name,
                                                    item, false)) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                iterator->index++;
            }
            break;
        }

        case SOK_BC_CALL: {
            size_t argument_count = (size_t)instruction->a;
            SokValue *arguments;
            SokValue callee, captured_environment;
            size_t function_id;
            const SokBytecodePrototype *prototype;
            SokValue call_environment;
            SokBytecodeImage *callee_image = NULL;
            const SokBytecodeProgram *callee_program = NULL;
            if (argument_count > SIZE_MAX / sizeof(SokValue)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            arguments = argument_count == 0U ? NULL :
                (SokValue *)malloc(argument_count * sizeof(SokValue));
            if (argument_count != 0U && arguments == NULL) {
                free(arguments);
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            for (size_t i = argument_count; i > 0U; i--) {
                if (!stack_pop(&stack, &arguments[i - 1U])) {
                    free(arguments);
                    result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                    goto finished;
                }
            }
            if (!stack_pop(&stack, &callee)) {
                free(arguments);
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!sok_closure_function_id(runtime, callee, &function_id) ||
                !sok_closure_environment(runtime, callee, &captured_environment)) {
                free(arguments);
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (function_id >= SOK_BUILTIN_FUNCTION_BASE &&
                function_id < SOK_BUILTIN_FUNCTION_BASE + 64U) {
                SokValue builtin_result = sok_null();
                size_t id = function_id - SOK_BUILTIN_FUNCTION_BASE;
                if (id == SOK_BUILTIN_TRUSTED_VM_PROBE &&
                    (trusted_context == NULL ||
                     trusted_context->trusted_image != active_image)) {
                    free(arguments);
                    result = vm_result(SOK_VM_IMPORT_ERROR, offset, SOK_BC_VALID);
                    goto finished;
                }
                SokVMExecutionCode builtin_code =
                    builtin_call(runtime, id, arguments, argument_count, &builtin_result,
                                 file_capability);
                free(arguments);
                if (builtin_code != SOK_VM_OK) {
                    result = vm_result(builtin_code, offset, SOK_BC_VALID);
                    goto finished;
                }
                if (!stack_push(&stack, builtin_result)) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                break;
            }
            if (!sok_closure_image(runtime, callee, &callee_image))
                callee_image = active_image;
            callee_program = sok_bytecode_image_program(callee_image);
            if (callee_program == NULL ||
                function_id >= callee_program->prototype_count) {
                free(arguments);
                result = vm_result(SOK_VM_INVALID_BYTECODE, offset,
                                   SOK_BC_INVALID_PROTOTYPE);
                goto finished;
            }
            prototype = &callee_program->prototypes[function_id];
            if (argument_count != prototype->parameter_count) {
                free(arguments);
                result = vm_result(SOK_VM_ARITY_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (call_count >= SOK_VM_DEFAULT_MAX_STACK ||
                !call_frames_reserve(&calls, &call_capacity, call_count)) {
                free(arguments);
                result = vm_result(SOK_VM_CALL_DEPTH, offset, SOK_BC_VALID);
                goto finished;
            }
            {
                SokValue previous_environment = environment;
                if (!sok_root_push(runtime, previous_environment)) {
                    free(arguments);
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                call_environment = sok_environment_new(runtime, captured_environment);
                if (sok_value_type(call_environment) != SOK_VALUE_OBJECT ||
                    !sok_root_set(runtime, environment_root, call_environment)) {
                    (void)sok_root_pop(runtime, 1U);
                    free(arguments);
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                environment = call_environment;
                for (size_t i = 0U; i < argument_count; i++) {
                    SokValue parameter_name = sok_null();
                    if (!name_constant(runtime, callee_program,
                                       prototype->parameter_constants[i],
                                       &parameter_name) ||
                        !sok_environment_define_binding(runtime, environment,
                                                        parameter_name, arguments[i],
                                                        true)) {
                        environment = previous_environment;
                        (void)sok_root_set(runtime, environment_root, environment);
                        (void)sok_root_pop(runtime, 1U);
                        free(arguments);
                        result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                        goto finished;
                    }
                }
                calls[call_count].return_ip = ip;
                calls[call_count].stack_base = stack.count;
                calls[call_count].iterator_depth = iterator_count;
                calls[call_count].function_end = prototype->end;
                calls[call_count].previous_environment = previous_environment;
                calls[call_count].previous_image = sok_bytecode_image_retain(active_image);
                if (calls[call_count].previous_image == NULL ||
                    !sok_root_push(runtime, callee)) {
                    sok_bytecode_image_release(calls[call_count].previous_image);
                    environment = previous_environment;
                    (void)sok_root_set(runtime, environment_root, environment);
                    (void)sok_root_pop(runtime, 1U);
                    free(arguments);
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                call_count++;
                SokBytecodeImage *next_image = sok_bytecode_image_retain(callee_image);
                if (next_image == NULL) {
                    result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                    goto finished;
                }
                sok_bytecode_image_release(active_image);
                active_image = next_image;
                active_program = sok_bytecode_image_program(active_image);
                ip = prototype->start;
            }
            free(arguments);
            break;
        }
        case SOK_BC_RETURN: {
            SokValue return_value;
            SokVMCallFrame frame;
            if (call_count == 0U || !stack_pop(&stack, &return_value)) {
                result = vm_result(SOK_VM_RETURN_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            frame = calls[call_count - 1U];
            if (stack.count != frame.stack_base) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            while (iterator_count > frame.iterator_depth) {
                if (!sok_root_pop(runtime, 1U)) {
                    result = vm_result(SOK_VM_SCOPE_ERROR, offset, SOK_BC_VALID);
                    goto finished;
                }
                iterator_count--;
            }
            environment = frame.previous_environment;
            if (!sok_root_set(runtime, environment_root, environment) ||
                !sok_root_pop(runtime, 2U)) {
                result = vm_result(SOK_VM_SCOPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            sok_bytecode_image_release(active_image);
            active_image = frame.previous_image;
            active_program = sok_bytecode_image_program(active_image);
            call_count--;
            ip = frame.return_ip;
            if (!stack_push(&stack, return_value)) {
                result = vm_result(SOK_VM_OUT_OF_MEMORY, offset, SOK_BC_VALID);
                goto finished;
            }
            break;
        }
        case SOK_BC_JUMP:
            ip = (size_t)instruction->a;
            break;
        case SOK_BC_JUMP_IF_FALSE:
        case SOK_BC_JUMP_IF_TRUE: {
            bool truthy;
            if (!stack_pop(&stack, &value)) {
                result = vm_result(SOK_VM_STACK_UNDERFLOW, offset, SOK_BC_VALID);
                goto finished;
            }
            if (!value_truthy(value, &truthy)) {
                result = vm_result(SOK_VM_TYPE_ERROR, offset, SOK_BC_VALID);
                goto finished;
            }
            if (truthy == (instruction->opcode == SOK_BC_JUMP_IF_TRUE))
                ip = (size_t)instruction->a;
            break;
        }
        default:
            result = vm_result(SOK_VM_INVALID_OPCODE, offset, SOK_BC_VALID);
            goto finished;
        }
    }

finished:
    if (sok_root_depth(runtime) > root_base)
        (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    for (size_t i = 0U; i < call_count; i++)
        sok_bytecode_image_release(calls[i].previous_image);
    sok_bytecode_image_release(active_image);
    free(calls);
    free(iterators);
    free(stack.values);
    return result;
}


/* Execute a runtime-owned opaque PROGRAM without cloning its immutable image.
 * The PROGRAM is rooted for the entire execution; closures and call frames
 * retain the exact image identity used by the PROGRAM. */
SokVMResult sok_vm_execute_program_in_environment_with_capabilities(
                           SokRuntime *runtime,
                           SokValue program_value,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability) {
    if (runtime == NULL)
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);
    SokBytecodeImage *image = NULL;
    if (!sok_program_image(runtime, program_value, &image) || image == NULL)
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);
    size_t root_base = sok_root_depth(runtime);
    if (!sok_root_push(runtime, program_value))
        return vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
    if (!sok_program_image(runtime, program_value, &image) || image == NULL) {
        (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);
    }
    const SokBytecodeProgram *program = sok_bytecode_image_program(image);
    SokVMResult result = vm_execute_in_environment_with_context(
        runtime, program, environment, output, output_context, importer,
        importer_context, file_capability, NULL, false, false, image);
    if (sok_root_depth(runtime) > root_base)
        (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return result;
}

/* Trusted execution from a runtime-owned PROGRAM preserves the image identity
 * used by closures while keeping the opaque owner value rooted. */
SokVMResult sok_vm_execute_program_in_environment_with_trusted_context(
                           SokRuntime *runtime,
                           SokValue program_value,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context) {
    if (runtime == NULL || trusted_context == NULL)
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);
    SokBytecodeImage *image = NULL;
    if (!sok_program_image(runtime, program_value, &image) || image == NULL)
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);
    size_t root_base = sok_root_depth(runtime);
    if (!sok_root_push(runtime, program_value))
        return vm_result(SOK_VM_OUT_OF_MEMORY, 0U, SOK_BC_VALID);
    if (!sok_program_image(runtime, program_value, &image) || image == NULL) {
        (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
        return vm_result(SOK_VM_INVALID_ARGUMENT, 0U, SOK_BC_INVALID_ARGUMENT);
    }
    const SokBytecodeProgram *program = sok_bytecode_image_program(image);
    SokVMResult result = vm_execute_in_environment_with_context(
        runtime, program, environment, output, output_context, importer,
        importer_context, file_capability, trusted_context, true, true, image);
    if (sok_root_depth(runtime) > root_base)
        (void)sok_root_pop(runtime, sok_root_depth(runtime) - root_base);
    return result;
}

SokVMResult sok_vm_execute_in_environment_with_trusted_context(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context) {
    return vm_execute_in_environment_with_context(
        runtime, program, environment, output, output_context, importer,
        importer_context, file_capability, trusted_context, true, true, NULL);
}

SokVMResult sok_vm_execute_in_environment_with_runtime_context(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability,
                           SokVMTrustedModuleContext *trusted_context) {
    return vm_execute_in_environment_with_context(
        runtime, program, environment, output, output_context, importer,
        importer_context, file_capability, trusted_context, false, false, NULL);
}

SokVMResult sok_vm_execute_in_environment_with_capabilities(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context,
                           const SokVMFileCapability *file_capability) {
    return vm_execute_in_environment_with_context(
        runtime, program, environment, output, output_context, importer,
        importer_context, file_capability, NULL, false, false, NULL);
}

SokVMResult sok_vm_execute_in_environment_with_importer(
                           SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context,
                           SokVMImportFn importer,
                           void *importer_context) {
    return sok_vm_execute_in_environment_with_capabilities(
        runtime, program, environment, output, output_context, importer,
        importer_context, NULL);
}

SokVMResult sok_vm_execute_in_environment(SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokValue environment,
                           SokVMOutputFn output,
                           void *output_context) {
    return sok_vm_execute_in_environment_with_capabilities(
        runtime, program, environment, output, output_context, NULL, NULL, NULL);
}

SokVMResult sok_vm_execute(SokRuntime *runtime,
                           const SokBytecodeProgram *program,
                           SokVMOutputFn output,
                           void *output_context) {
    return sok_vm_execute_in_environment(runtime, program, sok_null(),
                                         output, output_context);
}
