#ifndef SOK_BYTECODE_H
#define SOK_BYTECODE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SOK_BYTECODE_FORMAT_VERSION 2U

typedef enum {
    SOK_BC_NULL = 0,
    SOK_BC_BOOL,
    SOK_BC_NUMBER,
    SOK_BC_STRING
} SokBytecodeConstantType;

typedef struct {
    SokBytecodeConstantType type;
    bool number_is_float;
    union {
        bool boolean;
        double number;
        struct { const char *bytes; size_t length; } string;
    } as;
} SokBytecodeConstant;

typedef enum {
    SOK_BC_HALT = 0,
    SOK_BC_CONST,
    SOK_BC_LOAD,
    SOK_BC_DEFINE,
    SOK_BC_STORE,
    SOK_BC_MAKE_FUNCTION,
    SOK_BC_PRINT,
    SOK_BC_POP,
    SOK_BC_ENTER_SCOPE,
    SOK_BC_EXIT_SCOPE,
    SOK_BC_DUP,
    SOK_BC_TO_BOOL,
    SOK_BC_NOT,
    SOK_BC_NEG,
    SOK_BC_JUMP_IF_FALSE,
    SOK_BC_JUMP_IF_TRUE,
    SOK_BC_JUMP,
    SOK_BC_BINARY,
    SOK_BC_BUILD_LIST,
    SOK_BC_BUILD_DICT,
    SOK_BC_GET_INDEX,
    SOK_BC_STORE_INDEX,
    SOK_BC_ITER_START,
    SOK_BC_ITER_NEXT,
    SOK_BC_CALL,
    SOK_BC_RETURN,
    SOK_BC_IMPORT
} SokBytecodeOpcode;

typedef struct {
    SokBytecodeOpcode opcode;
    uint32_t a;
    uint32_t b;
} SokBytecodeInstruction;

typedef struct {
    uint32_t name_constant;
    const uint32_t *parameter_constants;
    size_t parameter_count;
    size_t start;
    size_t end;
} SokBytecodePrototype;

typedef struct {
    uint32_t line;
    uint32_t column;
    const char *source_line;
    size_t source_line_length;
} SokBytecodeSourceLocation;

typedef struct {
    uint32_t version;
    const SokBytecodeConstant *constants;
    size_t constant_count;
    const SokBytecodeInstruction *instructions;
    size_t instruction_count;
    const SokBytecodePrototype *prototypes;
    size_t prototype_count;
    const SokBytecodeSourceLocation *source_map;
    size_t source_map_count;
} SokBytecodeProgram;

typedef enum {
    SOK_BC_VALID = 0,
    SOK_BC_INVALID_ARGUMENT,
    SOK_BC_UNSUPPORTED_VERSION,
    SOK_BC_INVALID_TABLE,
    SOK_BC_INVALID_CONSTANT,
    SOK_BC_INVALID_OPCODE,
    SOK_BC_INVALID_OPERAND,
    SOK_BC_INVALID_TARGET,
    SOK_BC_INVALID_PROTOTYPE,
    SOK_BC_INVALID_SOURCE_MAP,
    SOK_BC_STACK_UNDERFLOW,
    SOK_BC_STACK_MISMATCH,
    SOK_BC_INVALID_CONTROL_FLOW,
    SOK_BC_VALIDATION_OUT_OF_MEMORY
} SokBytecodeValidationCode;

typedef struct {
    SokBytecodeValidationCode code;
    size_t instruction_offset;
} SokBytecodeValidationResult;

typedef struct SokBytecodeImage SokBytecodeImage;

typedef enum {
    SOK_BC_CODEC_OK = 0,
    SOK_BC_CODEC_INVALID_ARGUMENT,
    SOK_BC_CODEC_INVALID_PROGRAM,
    SOK_BC_CODEC_INVALID_FORMAT,
    SOK_BC_CODEC_UNSUPPORTED_VERSION,
    SOK_BC_CODEC_TRUNCATED,
    SOK_BC_CODEC_TRAILING_DATA,
    SOK_BC_CODEC_LIMIT_EXCEEDED,
    SOK_BC_CODEC_OUT_OF_MEMORY
} SokBytecodeCodecCode;

typedef struct {
    SokBytecodeCodecCode code;
    size_t offset;
} SokBytecodeCodecResult;

/* Version-2 binary codec. Encoded buffers are malloc-owned by the caller. */
SokBytecodeCodecResult sok_bytecode_encode(
    const SokBytecodeProgram *program, uint8_t **out_bytes, size_t *out_length);
SokBytecodeImage *sok_bytecode_decode(
    const uint8_t *bytes, size_t length, SokBytecodeCodecResult *out_result);

/* Immutable deep-copied bytecode ownership. Images are not thread-safe. */
SokBytecodeImage *sok_bytecode_image_new(const SokBytecodeProgram *source);
SokBytecodeImage *sok_bytecode_image_retain(SokBytecodeImage *image);
void sok_bytecode_image_release(SokBytecodeImage *image);
const SokBytecodeProgram *sok_bytecode_image_program(const SokBytecodeImage *image);

/* Validates structure and references; it does not execute or prove stack safety. */
SokBytecodeValidationResult sok_bytecode_validate(const SokBytecodeProgram *program);

#ifdef __cplusplus
}
#endif

#endif
