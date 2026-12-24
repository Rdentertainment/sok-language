#include "sok_value.h"
#include "sok_bytecode.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
int main(void) {
    SokRuntime *r = sok_runtime_new(); assert(r != NULL);
    SokValue n = sok_null(); assert(sok_value_type(n) == SOK_VALUE_NULL);
    bool b = false; assert(sok_value_as_bool(sok_bool(true), &b) && b);
    double d = 0; assert(sok_value_as_number(sok_number(42.5), &d) && fabs(d - 42.5) < 1e-6);
    SokValue s = sok_string(r, "SOK", 3), binary = sok_string(r, "A\0B", 3);
    const char *bytes = NULL; size_t len = 0;
    assert(sok_value_as_string(s, &bytes, &len) && len == 3 && !memcmp(bytes, "SOK", 3));
    assert(sok_value_as_string(binary, &bytes, &len) && len == 3 && !memcmp(bytes, "A\0B", 3));
    assert(sok_root_push(r, s)); assert(sok_gc_collect(r) == 1); assert(sok_root_pop(r, 1)); assert(sok_gc_collect(r) == 1);
    SokValue stale_object = sok_list_new(r);
    assert(sok_gc_collect(r) == 1U);
    assert(sok_list_length(r, stale_object) == 0U);

    SokValue parent = sok_list_new(r), child = sok_list_new(r), nested = sok_string(r, "nested", 6), got = sok_null();
    assert(sok_root_push(r, parent)); assert(sok_list_append(r, parent, child)); assert(sok_list_append(r, child, nested));
    assert(sok_list_length(r, parent) == 1 && sok_list_get(r, parent, 0, &got) && sok_object_type(got) == SOK_OBJECT_LIST);
    assert(sok_gc_collect(r) == 0 && sok_runtime_object_count(r) == 3);
    assert(sok_list_get(r, child, 0, &got) && sok_value_as_string(got, &bytes, &len) && len == 6);
    assert(sok_list_append(r, child, parent)); assert(sok_root_pop(r, 1)); assert(sok_gc_collect(r) == 3);
    assert(sok_runtime_object_count(r) == 0 && sok_gc_collect(r) == 0);

    SokValue dict = sok_dictionary_new(r); assert(sok_root_push(r, dict));
    SokValue k1 = sok_string(r, "alpha", 5), k2 = sok_string(r, "alpha", 5); assert(sok_root_push(r, k2));
    SokValue value = sok_string(r, "kept", 4);
    assert(sok_dictionary_set(r, dict, k1, value));
    assert(sok_dictionary_get(r, dict, k2, &got) && sok_value_as_string(got, &bytes, &len) && len == 4);
    assert(sok_dictionary_set(r, dict, k2, sok_number(7)));
    assert(sok_dictionary_length(r, dict) == 1);
    assert(sok_dictionary_key_at(r, dict, 0U, &got));
    assert(sok_value_as_string(got, &bytes, &len) && len == 5U && memcmp(bytes, "alpha", 5U) == 0);
    assert(sok_dictionary_get(r, dict, k1, &got) && sok_value_as_number(got, &d) && d == 7);
    for (int i = 0; i < 40; i++) {
        char key[16]; int count = snprintf(key, sizeof(key), "key-%d", i);
        SokValue key_value = sok_string(r, key, (size_t)count);
        assert(sok_dictionary_set(r, dict, key_value, sok_number((double)i)));
    }
    assert(sok_dictionary_length(r, dict) == 41);
    for (size_t i = 0U; i < sok_dictionary_length(r, dict); i++) {
        assert(sok_dictionary_key_at(r, dict, i, &got));
        assert(sok_value_as_string(got, &bytes, &len));
        if (i == 0U) assert(len == 5U && memcmp(bytes, "alpha", 5U) == 0);
        if (i == 1U) assert(len == 5U && memcmp(bytes, "key-0", 5U) == 0);
        if (i == 40U) assert(len == 6U && memcmp(bytes, "key-39", 6U) == 0);
    }
    assert(!sok_dictionary_key_at(r, dict, 41U, &got));
    assert(sok_gc_collect(r) == 1);
    assert(sok_dictionary_get(r, dict, k1, &got) && sok_value_as_number(got, &d) && d == 7);
    assert(sok_dictionary_get(r, dict, k2, &got) && sok_value_as_number(got, &d) && d == 7);
    assert(sok_dictionary_set(r, dict, sok_string(r, "self", 4), dict));
    assert(sok_gc_collect(r) == 0);
    assert(sok_root_pop(r, 2)); assert(sok_gc_collect(r) == 44);
    assert(sok_runtime_object_count(r) == 0);

    /* A deep chain must be traced without consuming the C call stack. */
    SokValue deep_root = sok_list_new(r), deep_tail = deep_root;
    assert(sok_root_push(r, deep_root));
    for (size_t i = 0U; i < 20000U; i++) {
        SokValue next = sok_list_new(r);
        assert(sok_list_append(r, deep_tail, next));
        deep_tail = next;
    }
    assert(sok_runtime_object_count(r) == 20001U);
    assert(sok_gc_collect(r) == 0U);
    assert(sok_runtime_object_count(r) == 20001U);
    assert(sok_root_pop(r, 1U));
    assert(sok_gc_collect(r) == 20001U);
    assert(sok_runtime_object_count(r) == 0U);

    /* Reuse and rehash the object index after a large collection. */
    SokValue registry_probe = sok_list_new(r);
    assert(sok_root_push(r, registry_probe));
    for (size_t i = 0U; i < 6000U; i++) {
        char text[32];
        int length = snprintf(text, sizeof(text), "registry-%zu", i);
        assert(length > 0 && (size_t)length < sizeof(text));
        assert(sok_list_append(r, registry_probe, sok_string(r, text, (size_t)length)));
    }
    for (size_t i = 0U; i < 6000U; i++) {
        assert(sok_list_get(r, registry_probe, i, &got));
        assert(sok_value_as_string(got, &bytes, &len));
        assert(len > 9U && memcmp(bytes, "registry-", 9U) == 0);
    }
    assert(sok_gc_collect(r) == 0U);
    assert(sok_root_pop(r, 1U));
    assert(sok_gc_collect(r) == 6001U);
    assert(sok_runtime_object_count(r) == 0U);

    /* Lexical environments: shadowing, parent lookup, and nearest assignment. */
    SokValue global_env = sok_environment_new(r, sok_null());
    assert(sok_object_type(global_env) == SOK_OBJECT_ENVIRONMENT);
    assert(sok_root_push(r, global_env));
    SokValue local_env = sok_environment_new(r, global_env);
    assert(sok_object_type(local_env) == SOK_OBJECT_ENVIRONMENT);
    assert(sok_root_push(r, local_env));
    SokValue name_x = sok_string(r, "x", 1), name_y = sok_string(r, "y", 1);
    SokValue name_const = sok_string(r, "fixed", 5);
    assert(sok_root_push(r, name_x) && sok_root_push(r, name_y) &&
           sok_root_push(r, name_const));
    assert(sok_environment_define(r, global_env, name_x, sok_number(10)));
    assert(sok_environment_define(r, local_env, name_y, sok_number(20)));
    assert(sok_environment_get(r, local_env, name_x, &got));
    assert(sok_value_as_number(got, &d) && d == 10);
    assert(sok_environment_get(r, local_env, name_y, &got));
    assert(sok_value_as_number(got, &d) && d == 20);
    assert(sok_environment_assign(r, local_env, name_x, sok_number(11)));
    assert(sok_environment_get(r, global_env, name_x, &got));
    assert(sok_value_as_number(got, &d) && d == 11);
    assert(sok_environment_define(r, local_env, name_x, sok_number(99)));
    assert(sok_environment_get(r, local_env, name_x, &got));
    assert(sok_value_as_number(got, &d) && d == 99);
    assert(sok_environment_assign(r, local_env, name_y, sok_number(21)));
    assert(sok_environment_define_binding(r, local_env, name_const, sok_number(7), false));
    assert(!sok_environment_assign(r, local_env, name_const, sok_number(8)));
    assert(sok_environment_get(r, local_env, name_const, &got));
    assert(sok_value_as_number(got, &d) && d == 7);
    SokValue missing_name = sok_string(r, "missing", 7);
    assert(sok_root_push(r, missing_name));
    assert(!sok_environment_assign(r, local_env, missing_name, n));
    /* Module export merge is local-only, conflict-safe, and binding-preserving. */
    SokValue module_env = sok_environment_new(r, global_env);
    SokValue import_env = sok_environment_new(r, global_env);
    assert(sok_root_push(r, module_env) && sok_root_push(r, import_env));
    SokValue module_name = sok_string(r, "exported", 8);
    SokValue conflict_name = sok_string(r, "conflict", 8);
    assert(sok_root_push(r, module_name) && sok_root_push(r, conflict_name));
    assert(sok_environment_define_binding(r, module_env, module_name, sok_number(77), false));
    assert(sok_environment_define(r, module_env, conflict_name, sok_number(1)));
    assert(sok_environment_define(r, import_env, conflict_name, sok_number(2)));
    assert(sok_environment_import_bindings(r, import_env, module_env) ==
           SOK_ENVIRONMENT_IMPORT_CONFLICT);
    assert(!sok_environment_has_local(r, import_env, module_name));
    SokValue clean_import_env = sok_environment_new(r, global_env);
    assert(sok_root_push(r, clean_import_env));
    assert(sok_environment_import_bindings(r, clean_import_env, module_env) ==
           SOK_ENVIRONMENT_IMPORT_OK);
    assert(sok_environment_import_bindings(r, clean_import_env, module_env) ==
           SOK_ENVIRONMENT_IMPORT_OK);
    assert(sok_environment_get(r, clean_import_env, module_name, &got));
    assert(sok_value_as_number(got, &d) && d == 77);
    assert(!sok_environment_assign(r, clean_import_env, module_name, sok_number(88)));
    assert(sok_root_pop(r, 5U));
    assert(sok_gc_collect(r) > 0U);
    assert(sok_root_pop(r, 6U));
    assert(sok_gc_collect(r) == 12U);
    assert(sok_runtime_object_count(r) == 0U);

    /* A closure keeps its lexical environment alive and observes shared mutation. */
    SokValue captured_env = sok_environment_new(r, sok_null());
    assert(sok_root_push(r, captured_env));
    SokValue captured_name = sok_string(r, "counter", 7);
    assert(sok_root_push(r, captured_name));
    assert(sok_environment_define(r, captured_env, captured_name, sok_number(1)));
    SokValue closure = sok_closure_new(r, 42U, captured_env);
    assert(sok_object_type(closure) == SOK_OBJECT_CLOSURE);
    assert(sok_root_push(r, closure));
    size_t function_id = 0U;
    assert(sok_closure_function_id(r, closure, &function_id) && function_id == 42U);
    assert(sok_root_pop(r, 3U)); /* Re-root the closure after dropping temporary roots. */
    assert(sok_root_push(r, closure));
    assert(sok_gc_collect(r) == 0U);
    SokValue closure_env = sok_null();
    assert(sok_closure_environment(r, closure, &closure_env));
    assert(sok_environment_get(r, closure_env, captured_name, &got));
    assert(sok_value_as_number(got, &d) && d == 1);
    assert(sok_environment_assign(r, closure_env, captured_name, sok_number(2)));
    assert(sok_environment_get(r, closure_env, captured_name, &got));
    assert(sok_value_as_number(got, &d) && d == 2);
    assert(!sok_closure_function_id(r, captured_env, &function_id));
    assert(sok_root_pop(r, 1U));
    assert(sok_gc_collect(r) == 5U);
    assert(sok_runtime_object_count(r) == 0U);

    /* Image-backed closures retain their immutable program image until GC. */
    const SokBytecodeInstruction image_code[] = {{ SOK_BC_HALT, 0U, 0U }};
    const SokBytecodeSourceLocation image_locations[] = {{0}};
    const SokBytecodeProgram image_source = {
        SOK_BYTECODE_FORMAT_VERSION, NULL, 0U, image_code, 1U,
        NULL, 0U, image_locations, 1U
    };
    SokBytecodeImage *image = sok_bytecode_image_new(&image_source);
    assert(image != NULL);
    SokBytecodeImage *image_observer = sok_bytecode_image_retain(image);
    assert(image_observer == image);
    SokValue image_env = sok_environment_new(r, sok_null());
    assert(sok_root_push(r, image_env));
    SokValue image_closure = sok_closure_new_with_image(r, 0U, image_env, image);
    assert(sok_object_type(image_closure) == SOK_OBJECT_CLOSURE);
    assert(sok_root_push(r, image_closure));
    sok_bytecode_image_release(image); /* Drop creator ownership. */
    SokBytecodeImage *closure_image = NULL;
    assert(sok_closure_image(r, image_closure, &closure_image));
    assert(closure_image == image_observer);
    const SokBytecodeProgram *owned_program =
        sok_bytecode_image_program(closure_image);
    assert(owned_program != NULL && owned_program->instruction_count == 1U);
    assert(owned_program->instructions != image_source.instructions);
    assert(!sok_closure_image(r, closure, &closure_image));
    assert(sok_root_pop(r, 2U));
    assert(sok_gc_collect(r) == 3U);
    assert(sok_runtime_object_count(r) == 0U);
    /* Numeric dictionary keys share value equality across int/float/bool. */
    SokValue numeric_dict = sok_dictionary_new(r), numeric_key = sok_null();
    assert(sok_root_push(r, numeric_dict));
    assert(sok_dictionary_set(r, numeric_dict, sok_integer(1.0), sok_integer(10.0)));
    assert(sok_dictionary_set(r, numeric_dict, sok_float(1.0), sok_integer(20.0)));
    assert(sok_dictionary_set(r, numeric_dict, sok_bool(true), sok_integer(30.0)));
    assert(sok_dictionary_set(r, numeric_dict, sok_integer(0.0), sok_integer(40.0)));
    assert(sok_dictionary_set(r, numeric_dict, sok_bool(false), sok_integer(50.0)));
    assert(sok_dictionary_length(r, numeric_dict) == 2U);
    assert(sok_dictionary_get(r, numeric_dict, sok_float(1.0), &got));
    assert(sok_value_as_number(got, &d) && d == 30.0);
    assert(sok_dictionary_get(r, numeric_dict, sok_bool(true), &got));
    assert(sok_value_as_number(got, &d) && d == 30.0);
    assert(sok_dictionary_get(r, numeric_dict, sok_float(-0.0), &got));
    assert(sok_value_as_number(got, &d) && d == 50.0);
    assert(sok_dictionary_key_at(r, numeric_dict, 0U, &numeric_key));
    assert(sok_value_is_integer(numeric_key) && sok_value_as_number(numeric_key, &d) && d == 1.0);
    assert(sok_dictionary_key_at(r, numeric_dict, 1U, &numeric_key));
    assert(sok_value_is_integer(numeric_key) && sok_value_as_number(numeric_key, &d) && d == 0.0);
    assert(sok_gc_collect(r) == 0U);
    assert(sok_root_pop(r, 1U));
    assert(sok_gc_collect(r) == 1U);
    /* The observer reference proves the closure's GC finalizer released its ref. */
    assert(sok_bytecode_image_program(image_observer)->instruction_count == 1U);
    sok_bytecode_image_release(image_observer);

    assert(!sok_dictionary_set(r, dict, sok_number(1), n));
    assert(!sok_dictionary_get(r, dict, k1, NULL));
    assert(sok_dictionary_length(r, dict) == 0);
    assert(!sok_list_append(r, s, n) && !sok_list_get(r, parent, 0, NULL));
    assert(!sok_root_pop(r, 1)); assert(!sok_root_push(NULL, n)); assert(sok_gc_collect(NULL) == 0);

    /* VM-owned byte buffers: aliasing, clone independence, type checks, and GC. */
    SokValue byte_buffer = sok_byte_buffer_value_new(r);
    assert(sok_object_type(byte_buffer) == SOK_OBJECT_BYTE_BUFFER);
    assert(sok_root_push(r, byte_buffer));
    SokValue byte_alias = byte_buffer;
    const uint32_t byte_values[] = {0U, 1U, 127U, 128U, 254U, 255U};
    for (size_t i = 0U; i < sizeof(byte_values) / sizeof(byte_values[0]); i++)
        assert(sok_byte_buffer_value_append(r, byte_buffer, byte_values[i]));
    assert(!sok_byte_buffer_value_append(r, byte_buffer, 256U));
    assert(!sok_byte_buffer_value_append(r, byte_buffer, UINT32_MAX));
    size_t byte_length = 0U;
    assert(sok_byte_buffer_value_length(r, byte_alias, &byte_length));
    assert(byte_length == sizeof(byte_values) / sizeof(byte_values[0]));
    for (size_t i = 0U; i < byte_length; i++) {
        uint8_t actual = 0U;
        assert(sok_byte_buffer_value_get(r, byte_alias, i, &actual));
        assert(actual == byte_values[i]);
    }
    uint8_t out_of_bounds = 0U;
    assert(!sok_byte_buffer_value_get(r, byte_buffer, byte_length, &out_of_bounds));
    /* Use a live non-object value for wrong-type checks; s was already collected. */
    assert(!sok_byte_buffer_value_length(r, n, &byte_length));
    assert(!sok_byte_buffer_value_get(r, n, 0U, &out_of_bounds));
    assert(!sok_byte_buffer_value_append(r, n, 7U));
    SokValue byte_clone = sok_byte_buffer_value_clone(r, byte_buffer);
    assert(sok_object_type(byte_clone) == SOK_OBJECT_BYTE_BUFFER);
    assert(sok_root_push(r, byte_clone));
    assert(sok_byte_buffer_value_append(r, byte_buffer, 42U));
    assert(sok_byte_buffer_value_length(r, byte_clone, &byte_length) &&
           byte_length == sizeof(byte_values) / sizeof(byte_values[0]));
    assert(sok_byte_buffer_value_length(r, byte_alias, &byte_length) &&
           byte_length == sizeof(byte_values) / sizeof(byte_values[0]) + 1U);
    assert(sok_byte_buffer_value_append(r, byte_clone, 99U));
    assert(sok_byte_buffer_value_length(r, byte_clone, &byte_length) &&
           byte_length == sizeof(byte_values) / sizeof(byte_values[0]) + 1U);
    assert(sok_gc_collect(r) == 0U);
    assert(sok_root_pop(r, 2U));
    assert(sok_gc_collect(r) == 2U);
    assert(sok_runtime_object_count(r) == 0U);

    assert(!sok_byte_buffer_value_length(r, byte_buffer, &byte_length));
    sok_runtime_destroy(r); return 0;
}
