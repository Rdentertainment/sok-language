#include "sok_compiler_descriptor.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static bool dictionary_field(SokRuntime *runtime, SokValue dictionary,
                             const char *name, SokValue *out) {
    SokValue key = sok_string(runtime, name, strlen(name));
    if (sok_value_type(key) != SOK_VALUE_OBJECT) return false;
    return sok_dictionary_get(runtime, dictionary, key, out);
}

static bool number_u32(SokValue value, uint32_t *out) {
    double number = 0.0;
    if (!sok_value_as_number(value, &number) || !isfinite(number) ||
        number < 0.0 || number > (double)UINT32_MAX ||
        number != (double)(uint32_t)number) return false;
    *out = (uint32_t)number;
    return true;
}
static bool field_u32(SokRuntime *runtime, SokValue dictionary,
                      const char *name, uint32_t *out) {
    SokValue value;
    return dictionary_field(runtime, dictionary, name, &value) &&
           number_u32(value, out);
}
static bool list_item(SokRuntime *runtime, SokValue list, size_t index,
                      SokValue *out) {
    return sok_list_get(runtime, list, index, out);
}
static bool allocation_size_valid(size_t count, size_t item_size) {
    return item_size != 0U && count <= SIZE_MAX / item_size;
}
void sok_compiler_descriptor_destroy(SokBytecodeProgram *program) {
    if (program == NULL) return;
    SokBytecodePrototype *prototypes = (SokBytecodePrototype *)program->prototypes;
    if (prototypes != NULL) {
        for (size_t i = 0U; i < program->prototype_count; i++)
            free((void *)prototypes[i].parameter_constants);
    }
    free((void *)program->constants);
    free((void *)program->instructions);
    free(prototypes);
    free((void *)program->source_map);
    memset(program, 0, sizeof(*program));
}
bool sok_compiler_descriptor_to_bytecode(SokRuntime *runtime, SokValue descriptor,
                                   SokBytecodeProgram *program) {
    SokValue ok_value, constants, instructions, prototypes, source_map;
    uint32_t version;
    memset(program, 0, sizeof(*program));
    if (!dictionary_field(runtime, descriptor, "ok", &ok_value) ||
        ok_value.type != SOK_VALUE_BOOL || !ok_value.as.boolean ||
        !field_u32(runtime, descriptor, "version", &version) ||
        !dictionary_field(runtime, descriptor, "constants", &constants) ||
        !dictionary_field(runtime, descriptor, "instructions", &instructions) ||
        !dictionary_field(runtime, descriptor, "prototypes", &prototypes) ||
        !dictionary_field(runtime, descriptor, "source_map", &source_map) ||
        sok_object_type(constants) != SOK_OBJECT_LIST ||
        sok_object_type(instructions) != SOK_OBJECT_LIST ||
        sok_object_type(prototypes) != SOK_OBJECT_LIST ||
        sok_object_type(source_map) != SOK_OBJECT_LIST) return false;

    program->version = version;
    program->constant_count = sok_list_length(runtime, constants);
    program->instruction_count = sok_list_length(runtime, instructions);
    program->prototype_count = sok_list_length(runtime, prototypes);
    program->source_map_count = sok_list_length(runtime, source_map);
    if (program->constant_count > SIZE_MAX / sizeof(SokBytecodeConstant) ||
        program->instruction_count > SIZE_MAX / sizeof(SokBytecodeInstruction) ||
        program->prototype_count > SIZE_MAX / sizeof(SokBytecodePrototype) ||
        program->source_map_count > SIZE_MAX / sizeof(SokBytecodeSourceLocation))
        goto invalid;
    program->constants = calloc(program->constant_count ? program->constant_count : 1U,
                                sizeof(SokBytecodeConstant));
    program->instructions = calloc(program->instruction_count ? program->instruction_count : 1U,
                                    sizeof(SokBytecodeInstruction));
    program->prototypes = calloc(program->prototype_count ? program->prototype_count : 1U,
                                 sizeof(SokBytecodePrototype));
    program->source_map = calloc(program->source_map_count ? program->source_map_count : 1U,
                                 sizeof(SokBytecodeSourceLocation));
    if (!program->constants || !program->instructions ||
        !program->prototypes || !program->source_map) goto invalid;

    SokBytecodeConstant *cs = (SokBytecodeConstant *)program->constants;
    for (size_t i = 0U; i < program->constant_count; i++) {
        SokValue item, value;
        uint32_t type;
        if (!list_item(runtime, constants, i, &item) ||
            !field_u32(runtime, item, "type", &type) ||
            !dictionary_field(runtime, item, "value", &value)) goto invalid;
        if (type == SOK_BC_NULL) {
            if (sok_value_type(value) != SOK_VALUE_NULL) goto invalid;
            cs[i].type = SOK_BC_NULL;
        } else if (type == SOK_BC_BOOL) {
            cs[i].type = SOK_BC_BOOL;
            if (!sok_value_as_bool(value, &cs[i].as.boolean)) goto invalid;
        } else if (type == SOK_BC_NUMBER) {
            SokValue numeric_kind;
            cs[i].type = SOK_BC_NUMBER;
            cs[i].number_is_float = false;
            if (!sok_value_as_number(value, &cs[i].as.number)) goto invalid;
            if (dictionary_field(runtime, item, "number_is_float", &numeric_kind) &&
                !sok_value_as_bool(numeric_kind, &cs[i].number_is_float)) goto invalid;
        } else if (type == SOK_BC_STRING) {
            cs[i].type = SOK_BC_STRING;
            if (!sok_value_as_string(value, &cs[i].as.string.bytes,
                                     &cs[i].as.string.length)) goto invalid;
        } else goto invalid;
    }

    SokBytecodeInstruction *ins = (SokBytecodeInstruction *)program->instructions;
    for (size_t i = 0U; i < program->instruction_count; i++) {
        SokValue item;
        uint32_t opcode;
        if (!list_item(runtime, instructions, i, &item) ||
            !field_u32(runtime, item, "opcode", &opcode) ||
            !field_u32(runtime, item, "a", &ins[i].a) ||
            !field_u32(runtime, item, "b", &ins[i].b)) goto invalid;
        ins[i].opcode = (SokBytecodeOpcode)opcode;
    }

    SokBytecodePrototype *ps = (SokBytecodePrototype *)program->prototypes;
    for (size_t i = 0U; i < program->prototype_count; i++) {
        SokValue item, params;
        uint32_t count, start, end;
        if (!list_item(runtime, prototypes, i, &item) ||
            !field_u32(runtime, item, "name_constant", &ps[i].name_constant) ||
            !field_u32(runtime, item, "parameter_count", &count) ||
            !field_u32(runtime, item, "start", &start) ||
            !field_u32(runtime, item, "end", &end) ||
            !dictionary_field(runtime, item, "parameter_constants", &params) ||
            sok_object_type(params) != SOK_OBJECT_LIST ||
            sok_list_length(runtime, params) != (size_t)count ||
            (uint32_t)(size_t)count != count ||
            !allocation_size_valid((size_t)count, sizeof(uint32_t))) goto invalid;
        ps[i].parameter_count = count;
        ps[i].start = start;
        ps[i].end = end;
        uint32_t *indices = count ? malloc((size_t)count * sizeof(uint32_t)) : NULL;
        if (count && !indices) goto invalid;
        ps[i].parameter_constants = indices;
        for (size_t j = 0U; j < (size_t)count; j++) {
            SokValue parameter;
            if (!list_item(runtime, params, j, &parameter) ||
                !number_u32(parameter, &indices[j])) goto invalid;
        }
    }

    SokBytecodeSourceLocation *locations = (SokBytecodeSourceLocation *)program->source_map;
    for (size_t i = 0U; i < program->source_map_count; i++) {
        SokValue item, source_line;
        if (!list_item(runtime, source_map, i, &item) ||
            !field_u32(runtime, item, "line", &locations[i].line) ||
            !field_u32(runtime, item, "column", &locations[i].column) ||
            !dictionary_field(runtime, item, "source_line", &source_line)) goto invalid;
        if (sok_value_type(source_line) == SOK_VALUE_NULL) {
            locations[i].source_line = NULL;
            locations[i].source_line_length = 0U;
        } else if (!sok_value_as_string(source_line, &locations[i].source_line,
                                        &locations[i].source_line_length)) goto invalid;
    }
    return true;

invalid:
    sok_compiler_descriptor_destroy(program);
    return false;
}
