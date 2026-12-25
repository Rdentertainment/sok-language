#include "sok_bytecode.h"
#include "sok_byte_buffer.h"

#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static SokBytecodeValidationResult validate(const SokBytecodeProgram *program) {
    return sok_bytecode_validate(program);
}

static void expect_decode_failure(const uint8_t *bytes, size_t length,
                                   SokBytecodeCodecCode expected) {
    SokBytecodeCodecResult result;
    SokBytecodeImage *image = sok_bytecode_decode(bytes, length, &result);
    assert(image == NULL);
    assert(result.code == expected);
}

int main(void) {
    const SokBytecodeConstant constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "name", 4U } },
        { .type = SOK_BC_NUMBER, .number_is_float = false, .as.number = 42.0 },
        { .type = SOK_BC_NUMBER, .number_is_float = true, .as.number = 42.0 }
    };
    const SokBytecodeInstruction code[] = {
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_PRINT, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation locations[] = {
        { 1U, 1U, "tulis 42", 8U },
        { 1U, 1U, "tulis 42", 8U },
        { 0U, 0U, NULL, 0U }
    };
    SokBytecodeProgram program = {
        SOK_BYTECODE_FORMAT_VERSION,
        constants, 3U, code, 3U, NULL, 0U, locations, 3U
    };
    assert(validate(&program).code == SOK_BC_VALID);

    uint8_t *encoded = NULL;
    size_t encoded_length = 0U;
    SokBytecodeCodecResult codec;
    assert(sok_bytecode_encode(&program, &encoded, &encoded_length).code == SOK_BC_CODEC_OK);
    assert(encoded != NULL && encoded_length > 28U);
    SokBytecodeImage *decoded = sok_bytecode_decode(encoded, encoded_length, &codec);
    assert(decoded != NULL && codec.code == SOK_BC_CODEC_OK);
    const SokBytecodeProgram *roundtrip = sok_bytecode_image_program(decoded);
    assert(roundtrip != NULL && roundtrip->version == program.version);
    assert(roundtrip->constant_count == program.constant_count);
    assert(!roundtrip->constants[1].number_is_float);
    assert(roundtrip->constants[2].number_is_float);
    assert(roundtrip->instruction_count == program.instruction_count);
    assert(roundtrip->constants[0].type == SOK_BC_STRING);
    assert(roundtrip->constants[0].as.string.length == 4U);
    assert(memcmp(roundtrip->constants[0].as.string.bytes, "name", 4U) == 0);
    assert(roundtrip->constants[1].as.number == 42.0);
    assert(roundtrip->constants[2].as.number == 42.0);
    assert(roundtrip->instructions[1].opcode == SOK_BC_PRINT);
    assert(roundtrip->source_map[0].line == 1U);
    assert(roundtrip->source_map[0].source_line_length == 8U);
    sok_bytecode_image_release(decoded);

    /* Reject malformed version-2 fields, not just truncated containers. */
    uint8_t saved = encoded[8U];
    encoded[8U] = (uint8_t)(SOK_BYTECODE_FORMAT_VERSION + 1U);
    expect_decode_failure(encoded, encoded_length, SOK_BC_CODEC_UNSUPPORTED_VERSION);
    encoded[8U] = saved;

    /* Constant 1 is a number; its numeric-kind byte follows the 8-byte value. */
    saved = encoded[46U];
    encoded[46U] = 2U;
    expect_decode_failure(encoded, encoded_length, SOK_BC_CODEC_INVALID_FORMAT);
    encoded[46U] = saved;

    /* Source-map entry 0 has line=1; a zero column is invalid. */
    saved = encoded[97U];
    encoded[97U] = 0U;
    expect_decode_failure(encoded, encoded_length, SOK_BC_CODEC_INVALID_PROGRAM);
    encoded[97U] = saved;

    assert(sok_bytecode_decode(encoded, encoded_length - 1U, &codec) == NULL);
    assert(codec.code == SOK_BC_CODEC_TRUNCATED);
    uint8_t *with_trailing = (uint8_t *)malloc(encoded_length + 1U);
    assert(with_trailing != NULL);
    memcpy(with_trailing, encoded, encoded_length);
    with_trailing[encoded_length] = 0U;
    assert(sok_bytecode_decode(with_trailing, encoded_length + 1U, &codec) == NULL);
    assert(codec.code == SOK_BC_CODEC_TRAILING_DATA);
    free(with_trailing);
    uint8_t saved_magic = encoded[0];
    encoded[0] ^= 0xffU;
    assert(sok_bytecode_decode(encoded, encoded_length, &codec) == NULL);
    assert(codec.code == SOK_BC_CODEC_INVALID_FORMAT);
    encoded[0] = saved_magic;

    /* The decoder must reject oversized input before reading the supplied pointer. */
    const uint8_t oversized_input = 0U;
    assert(sok_bytecode_decode(&oversized_input,
                               SOK_BYTE_BUFFER_MAX_SIZE + 1U, &codec) == NULL);
    assert(codec.code == SOK_BC_CODEC_LIMIT_EXCEEDED);
    free(encoded);

    SokBytecodeProgram bad = program;
    bad.version++;
    assert(validate(&bad).code == SOK_BC_UNSUPPORTED_VERSION);
    bad = program; bad.version = 1U;
    assert(validate(&bad).code == SOK_BC_UNSUPPORTED_VERSION);
    bad = program; bad.instructions = NULL;
    assert(validate(&bad).code == SOK_BC_INVALID_TABLE);
    bad = program; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_SOURCE_MAP);

    const SokBytecodeInstruction bad_constant[] = {
        { SOK_BC_CONST, 99U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation two_locations[] = {
        {1U, 1U, "tulis 42", 8U}, {0U, 0U, NULL, 0U}
    };
    bad = program; bad.instructions = bad_constant; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPERAND);

    const SokBytecodeInstruction bad_jump[] = {
        { SOK_BC_JUMP, 9U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = bad_jump; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_TARGET);

    const SokBytecodeInstruction unknown[] = {
        { (SokBytecodeOpcode)999, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = unknown; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPCODE);

    const SokBytecodeInstruction bad_name[] = {
        { SOK_BC_LOAD, 1U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = bad_name; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPERAND);

    const SokBytecodePrototype prototypes[] = {
        { 1U, NULL, 0U, 0U, 2U }
    };
    const SokBytecodeInstruction make_closure[] = {
        { SOK_BC_MAKE_FUNCTION, 4U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = make_closure; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_INVALID_OPERAND);

    bad = program; bad.prototypes = prototypes; bad.prototype_count = 1U;
    assert(validate(&bad).code == SOK_BC_INVALID_PROTOTYPE);

    const SokBytecodeInstruction underflow[] = {
        { SOK_BC_POP, 0U, 0U }, { SOK_BC_HALT, 0U, 0U }
    };
    bad = program; bad.instructions = underflow; bad.instruction_count = 2U;
    bad.source_map = two_locations; bad.source_map_count = 2U;
    assert(validate(&bad).code == SOK_BC_STACK_UNDERFLOW);

    const SokBytecodeConstant branch_constants[] = {
        { .type = SOK_BC_BOOL, .as.boolean = true },
        { .type = SOK_BC_NUMBER, .as.number = 1.0 }
    };
    const SokBytecodeInstruction mismatched_join[] = {
        { SOK_BC_CONST, 0U, 0U },
        { SOK_BC_JUMP_IF_FALSE, 5U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_CONST, 1U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation six_locations[] = {
        {1U,1U,"x",1U},{1U,1U,"x",1U},{1U,1U,"x",1U},
        {1U,1U,"x",1U},{1U,1U,"x",1U},{0U,0U,NULL,0U}
    };
    bad = program; bad.constants = branch_constants; bad.constant_count = 2U;
    bad.instructions = mismatched_join; bad.instruction_count = 6U;
    bad.source_map = six_locations; bad.source_map_count = 6U;
    assert(validate(&bad).code == SOK_BC_STACK_MISMATCH);

    const SokBytecodeConstant function_constants[] = {
        { .type = SOK_BC_STRING, .as.string = { "fungsi", 6U } },
        { .type = SOK_BC_STRING, .as.string = { "x", 1U } }
    };
    const uint32_t function_parameters[] = { 1U };
    const SokBytecodePrototype valid_prototype[] = {
        { 0U, function_parameters, 1U, 1U, 5U }
    };
    const SokBytecodeInstruction function_program[] = {
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_ENTER_SCOPE, 0U, 0U },
        { SOK_BC_LOAD, 1U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_MAKE_FUNCTION, 0U, 0U },
        { SOK_BC_DEFINE, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation eight_locations[] = {
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{1U,1U,"fn",2U},
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{1U,1U,"fn",2U},
        {1U,1U,"fn",2U},{0U,0U,NULL,0U}
    };
    bad = program; bad.constants = function_constants; bad.constant_count = 2U;
    bad.instructions = function_program; bad.instruction_count = 8U;
    bad.prototypes = valid_prototype; bad.prototype_count = 1U;
    bad.source_map = eight_locations; bad.source_map_count = 8U;
    assert(validate(&bad).code == SOK_BC_VALID);

    const SokBytecodeInstruction cross_function_jump[] = {
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_JUMP, 5U, 0U },
        { SOK_BC_RETURN, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_EXIT_SCOPE, 0U, 0U },
        { SOK_BC_HALT, 0U, 0U }
    };
    const SokBytecodeSourceLocation six_fn_locations[] = {
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{1U,1U,"fn",2U},
        {1U,1U,"fn",2U},{1U,1U,"fn",2U},{0U,0U,NULL,0U}
    };
    const SokBytecodePrototype crossing_prototype[] = {
        { 0U, NULL, 0U, 1U, 5U }
    };
    bad = program; bad.constants = function_constants; bad.constant_count = 2U;
    bad.instructions = cross_function_jump; bad.instruction_count = 6U;
    bad.prototypes = crossing_prototype; bad.prototype_count = 1U;
    bad.source_map = six_fn_locations; bad.source_map_count = 6U;
    assert(validate(&bad).code == SOK_BC_INVALID_CONTROL_FLOW);

    /* Bytecode images own every referenced byte, table, and nested parameter array. */
    SokBytecodeProgram image_source = {
        SOK_BYTECODE_FORMAT_VERSION,
        function_constants, 2U, function_program, 8U,
        valid_prototype, 1U, eight_locations, 8U
    };
    SokBytecodeImage *image = sok_bytecode_image_new(&image_source);
    assert(image != NULL);
    const SokBytecodeProgram *image_program = sok_bytecode_image_program(image);
    assert(image_program != NULL);
    assert(image_program->constants != image_source.constants);
    assert(image_program->instructions != image_source.instructions);
    assert(image_program->prototypes != image_source.prototypes);
    assert(image_program->source_map != image_source.source_map);
    assert(image_program->constants[0].as.string.bytes !=
           image_source.constants[0].as.string.bytes);
    assert(image_program->prototypes[0].parameter_constants !=
           image_source.prototypes[0].parameter_constants);
    assert(image_program->source_map[0].source_line !=
           image_source.source_map[0].source_line);
    assert(image_program->constants[0].as.string.length == 6U);
    assert(image_program->prototypes[0].parameter_count == 1U);
    assert(image_program->source_map[0].source_line_length == 2U);

    SokBytecodeImage *retained = sok_bytecode_image_retain(image);
    assert(retained == image);
    sok_bytecode_image_release(image);
    assert(sok_bytecode_image_program(retained) != NULL);
    sok_bytecode_image_release(retained);
    assert(sok_bytecode_image_program(NULL) == NULL);
    assert(sok_bytecode_image_retain(NULL) == NULL);
    sok_bytecode_image_release(NULL);

    SokBytecodeProgram invalid_image_source = image_source;
    invalid_image_source.version++;
    assert(sok_bytecode_image_new(&invalid_image_source) == NULL);
    return 0;
}
