#ifndef SOK_VALUE_H
#define SOK_VALUE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct SokRuntime SokRuntime;
typedef struct SokObject SokObject;
typedef struct SokBytecodeImage SokBytecodeImage;
typedef struct SokByteBuffer SokByteBuffer;
typedef enum { SOK_VALUE_NULL=0, SOK_VALUE_BOOL, SOK_VALUE_NUMBER, SOK_VALUE_OBJECT } SokValueType;
typedef enum { SOK_OBJECT_STRING=1, SOK_OBJECT_LIST, SOK_OBJECT_DICTIONARY, SOK_OBJECT_ENVIRONMENT, SOK_OBJECT_CLOSURE, SOK_OBJECT_BINDING, SOK_OBJECT_BYTE_BUFFER, SOK_OBJECT_PROGRAM } SokObjectType;
typedef struct { SokValueType type; bool number_is_float; union { bool boolean; double number; SokObject *object; } as; } SokValue;
SokRuntime *sok_runtime_new(void);
void sok_runtime_destroy(SokRuntime *runtime);
SokValue sok_null(void);
SokValue sok_bool(bool value);
SokValue sok_number(double value); /* Compatibility constructor: floating-point value. */
SokValue sok_integer(double value);
SokValue sok_float(double value);
bool sok_value_is_integer(SokValue value);
SokValue sok_string(SokRuntime *runtime, const char *bytes, size_t length);
/* Opaque byte buffers are GC-owned runtime objects. Value aliases share mutations;
 * clone creates an independent copy. Bytes are never implicitly text-converted. */
SokValue sok_byte_buffer_value_new(SokRuntime *runtime);
/* Adopt transfers one owned native reference; borrow returns a runtime-checked
 * pointer valid while the corresponding GC-owned value remains alive. */
SokValue sok_byte_buffer_value_adopt_native(SokRuntime *runtime, SokByteBuffer *buffer);
SokByteBuffer *sok_byte_buffer_value_borrow_native(SokRuntime *runtime, SokValue value);
bool sok_byte_buffer_value_length(SokRuntime *runtime, SokValue value, size_t *out);
bool sok_byte_buffer_value_get(SokRuntime *runtime, SokValue value,
                               size_t index, uint8_t *out);
bool sok_byte_buffer_value_append(SokRuntime *runtime, SokValue value,
                                  uint32_t byte);
SokValue sok_byte_buffer_value_clone(SokRuntime *runtime, SokValue value);
SokValue sok_list_new(SokRuntime *runtime);
bool sok_list_append(SokRuntime *runtime, SokValue list, SokValue value);
bool sok_list_get(SokRuntime *runtime, SokValue list, size_t index, SokValue *out);
bool sok_list_set(SokRuntime *runtime, SokValue list, size_t index, SokValue value);
bool sok_list_remove_at(SokRuntime *runtime, SokValue list, size_t index, SokValue *out);
size_t sok_list_length(SokRuntime *runtime, SokValue list);
/* Native dictionaries accept string and numeric/boolean keys. Numeric keys use value equality (bool aliases 0/1); keys and values are GC-traced. */
SokValue sok_dictionary_new(SokRuntime *runtime);
bool sok_dictionary_set(SokRuntime *runtime, SokValue dictionary, SokValue key, SokValue value);
bool sok_dictionary_get(SokRuntime *runtime, SokValue dictionary, SokValue key, SokValue *out);
/* Returns keys/values by insertion-order position; overwriting a key preserves its position. */
bool sok_dictionary_key_at(SokRuntime *runtime, SokValue dictionary, size_t index, SokValue *out);
bool sok_dictionary_value_at(SokRuntime *runtime, SokValue dictionary, size_t index, SokValue *out);
size_t sok_dictionary_length(SokRuntime *runtime, SokValue dictionary);
/* Lexical environments: define locally, resolve through parents, assign nearest binding. */
SokValue sok_environment_new(SokRuntime *runtime, SokValue parent);
bool sok_environment_define(SokRuntime *runtime, SokValue environment, SokValue name, SokValue value);
bool sok_environment_define_binding(SokRuntime *runtime, SokValue environment, SokValue name, SokValue value, bool mutable);
bool sok_environment_get(SokRuntime *runtime, SokValue environment, SokValue name, SokValue *out);
bool sok_environment_has_local(SokRuntime *runtime, SokValue environment, SokValue name);
typedef enum {
    SOK_ENVIRONMENT_IMPORT_OK = 0,
    SOK_ENVIRONMENT_IMPORT_CONFLICT,
    SOK_ENVIRONMENT_IMPORT_OUT_OF_MEMORY,
    SOK_ENVIRONMENT_IMPORT_INVALID_ARGUMENT
} SokEnvironmentImportResult;
/* Import local bindings only. Existing identical bindings are accepted; conflicting
 * local names reject the operation without changing the destination. */
SokEnvironmentImportResult sok_environment_import_bindings(
    SokRuntime *runtime, SokValue destination, SokValue source);
/* As above, but omit one exact string binding from the imported module. */
SokEnvironmentImportResult sok_environment_import_bindings_excluding_name(
    SokRuntime *runtime, SokValue destination, SokValue source,
    const char *excluded_name, size_t excluded_name_length);
bool sok_environment_parent(SokRuntime *runtime, SokValue environment, SokValue *out);
bool sok_environment_assign(SokRuntime *runtime, SokValue environment, SokValue name, SokValue value);
/* Closures retain a lexical environment and an opaque bytecode function ID.
 * Image-backed closures also retain the immutable program image they execute. */
SokValue sok_closure_new(SokRuntime *runtime, size_t function_id, SokValue environment);
SokValue sok_closure_new_with_image(SokRuntime *runtime, size_t function_id,
                                    SokValue environment, SokBytecodeImage *image);
bool sok_closure_image(SokRuntime *runtime, SokValue closure,
                       SokBytecodeImage **out);
bool sok_closure_function_id(SokRuntime *runtime, SokValue closure, size_t *out);
bool sok_closure_environment(SokRuntime *runtime, SokValue closure, SokValue *out);
/* Opaque PROGRAM values retain an immutable bytecode image. The returned
 * image is borrowed and remains valid only while the PROGRAM stays rooted. */
SokValue sok_program_new_with_image(SokRuntime *runtime,
                                    SokBytecodeImage *image);
bool sok_program_image(SokRuntime *runtime, SokValue program,
                       SokBytecodeImage **out);
size_t sok_root_depth(const SokRuntime *runtime);
bool sok_root_set(SokRuntime *runtime, size_t index, SokValue value);
bool sok_root_push(SokRuntime *runtime, SokValue value);
bool sok_root_pop(SokRuntime *runtime, size_t count);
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
