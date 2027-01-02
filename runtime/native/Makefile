CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -Werror -O2
LDLIBS ?= -lm
CPPFLAGS ?= -Iinclude
BUILD_DIR := build
TEST_BIN := $(BUILD_DIR)/test_value
BYTE_BUFFER_TEST_BIN := $(BUILD_DIR)/test_byte_buffer
BYTE_IO_TEST_BIN := $(BUILD_DIR)/test_byte_io
BYTECODE_TEST_BIN := $(BUILD_DIR)/test_bytecode
BYTECODE_GOLDEN_TEST_BIN := $(BUILD_DIR)/test_bytecode_golden
BYTECODE_FIXTURES_TEST_BIN := $(BUILD_DIR)/test_bytecode_fixtures
VM_TEST_BIN := $(BUILD_DIR)/test_vm
VM_HOST_INVOCATION_TEST_BIN := $(BUILD_DIR)/test_sok_vm_host_invocation
LEXER_TEST_BIN := $(BUILD_DIR)/test_lexer
PARSER_TEST_BIN := $(BUILD_DIR)/test_parser
COMPILER_TEST_BIN := $(BUILD_DIR)/test_compiler
SOK_BIN := $(BUILD_DIR)/sok
SOK_VM_BIN := $(BUILD_DIR)/sok-vm
SOK_COMPILE_VM_BIN := $(BUILD_DIR)/sok-compile-vm
VM_LOADER_BINDINGS_TEST_BIN := $(BUILD_DIR)/test_vm_loader_bindings
COMPILER_DESCRIPTOR_TEST_BIN := $(BUILD_DIR)/test_compiler_descriptor
SOKBC_PARITY_TEST_BIN := $(BUILD_DIR)/test_sokbc_serializer_parity
SOKBC_STRING_OPERAND_PARITY_TEST_BIN := $(BUILD_DIR)/test_sokbc_string_operand_parity
SOKBC_ALL_OPCODE_PARITY_TEST_BIN := $(BUILD_DIR)/test_sokbc_all_opcode_parity
PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin

.PHONY: all test check-compiler-interfaces install uninstall clean

all: $(TEST_BIN) $(BYTE_BUFFER_TEST_BIN) $(BYTE_IO_TEST_BIN) $(BYTECODE_TEST_BIN) $(BYTECODE_GOLDEN_TEST_BIN) $(SOKBC_PARITY_TEST_BIN) $(SOKBC_STRING_OPERAND_PARITY_TEST_BIN) $(SOKBC_ALL_OPCODE_PARITY_TEST_BIN) $(BYTECODE_FIXTURES_TEST_BIN) $(VM_TEST_BIN) $(VM_HOST_INVOCATION_TEST_BIN) $(LEXER_TEST_BIN) $(PARSER_TEST_BIN) $(COMPILER_TEST_BIN) $(SOK_BIN) $(SOK_VM_BIN) $(SOK_COMPILE_VM_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TEST_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c tests/test_value.c include/sok_value.h include/sok_byte_buffer.h include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c tests/test_value.c -o $(TEST_BIN)

$(BYTE_BUFFER_TEST_BIN): src/sok_byte_buffer.c tests/test_byte_buffer.c include/sok_byte_buffer.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_byte_buffer.c tests/test_byte_buffer.c -o $(BYTE_BUFFER_TEST_BIN)

$(BYTE_IO_TEST_BIN): src/sok_byte_buffer.c src/sok_byte_io.c tests/test_byte_io.c include/sok_byte_buffer.h include/sok_byte_io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_byte_buffer.c src/sok_byte_io.c tests/test_byte_io.c -o $(BYTE_IO_TEST_BIN)

$(BYTECODE_TEST_BIN): src/sok_bytecode.c src/sok_bytecode_io.c tests/test_bytecode.c include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_bytecode.c src/sok_bytecode_io.c tests/test_bytecode.c -o $(BYTECODE_TEST_BIN)

$(BYTECODE_GOLDEN_TEST_BIN): src/sok_bytecode.c src/sok_bytecode_io.c tests/test_bytecode_golden.c include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_bytecode.c src/sok_bytecode_io.c tests/test_bytecode_golden.c -o $(BYTECODE_GOLDEN_TEST_BIN)

$(SOKBC_PARITY_TEST_BIN): src/sok_bytecode.c src/sok_bytecode_io.c tests/test_sokbc_serializer_parity.c include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_bytecode.c src/sok_bytecode_io.c tests/test_sokbc_serializer_parity.c -o $(SOKBC_PARITY_TEST_BIN)

$(SOKBC_STRING_OPERAND_PARITY_TEST_BIN): src/sok_bytecode.c src/sok_bytecode_io.c tests/test_sokbc_string_operand_parity.c include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_bytecode.c src/sok_bytecode_io.c tests/test_sokbc_string_operand_parity.c -o $(SOKBC_STRING_OPERAND_PARITY_TEST_BIN)

$(SOKBC_ALL_OPCODE_PARITY_TEST_BIN): src/sok_bytecode.c src/sok_bytecode_io.c tests/test_sokbc_all_opcode_parity.c include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_bytecode.c src/sok_bytecode_io.c tests/test_sokbc_all_opcode_parity.c -o $(SOKBC_ALL_OPCODE_PARITY_TEST_BIN)

$(BYTECODE_FIXTURES_TEST_BIN): src/sok_bytecode.c src/sok_bytecode_io.c tests/test_bytecode_fixtures.c include/sok_bytecode.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_bytecode.c src/sok_bytecode_io.c tests/test_bytecode_fixtures.c -o $(BYTECODE_FIXTURES_TEST_BIN)

$(VM_TEST_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c tests/test_vm.c include/sok_value.h include/sok_byte_buffer.h include/sok_bytecode.h include/sok_vm.h include/sok_byte_io.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c tests/test_vm.c -o $(VM_TEST_BIN) $(LDLIBS)


$(VM_HOST_INVOCATION_TEST_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_lexer.c src/sok_parser.c src/sok_compiler.c tests/test_sok_vm_host_invocation.c include/sok_value.h include/sok_byte_buffer.h include/sok_bytecode.h include/sok_vm.h include/sok_lexer.h include/sok_parser.h include/sok_compiler.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_lexer.c src/sok_parser.c src/sok_compiler.c tests/test_sok_vm_host_invocation.c -o $(VM_HOST_INVOCATION_TEST_BIN) $(LDLIBS)

$(LEXER_TEST_BIN): src/sok_lexer.c tests/test_lexer.c include/sok_lexer.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_lexer.c tests/test_lexer.c -o $(LEXER_TEST_BIN)

$(PARSER_TEST_BIN): src/sok_lexer.c src/sok_parser.c tests/test_parser.c include/sok_lexer.h include/sok_parser.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_lexer.c src/sok_parser.c tests/test_parser.c -o $(PARSER_TEST_BIN)

$(COMPILER_TEST_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_lexer.c src/sok_parser.c src/sok_compiler.c tests/test_compiler.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_lexer.c src/sok_parser.c src/sok_compiler.c tests/test_compiler.c -o $(COMPILER_TEST_BIN) $(LDLIBS)

$(VM_LOADER_BINDINGS_TEST_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_vm_loader.c src/sok_byte_io.c tests/test_vm_loader_bindings.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_vm_loader.c src/sok_byte_io.c tests/test_vm_loader_bindings.c -o $(VM_LOADER_BINDINGS_TEST_BIN) $(LDLIBS)

$(SOK_VM_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_vm_loader.c src/sok_byte_io.c src/sok_vm_main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_vm_loader.c src/sok_byte_io.c src/sok_vm_main.c -o $(SOK_VM_BIN) $(LDLIBS)

$(SOK_COMPILE_VM_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_vm_loader.c src/sok_byte_io.c src/sok_compiler_descriptor.c src/sok_compile_vm_main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_vm_loader.c src/sok_byte_io.c src/sok_compiler_descriptor.c src/sok_compile_vm_main.c -o $(SOK_COMPILE_VM_BIN) $(LDLIBS)

$(COMPILER_DESCRIPTOR_TEST_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_compiler_descriptor.c tests/test_compiler_descriptor.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_compiler_descriptor.c tests/test_compiler_descriptor.c -o $(COMPILER_DESCRIPTOR_TEST_BIN) $(LDLIBS)

$(SOK_BIN): src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_lexer.c src/sok_parser.c src/sok_compiler.c src/sok_compiler_descriptor.c src/sok_main.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/sok_value.c src/sok_byte_buffer.c src/sok_bytecode.c src/sok_bytecode_io.c src/sok_vm.c src/sok_lexer.c src/sok_parser.c src/sok_compiler.c src/sok_compiler_descriptor.c src/sok_main.c -o $(SOK_BIN) $(LDLIBS)

check-compiler-interfaces:
	python -m unittest discover -s ../../tests -p 'test_compiler_interfaces.py'

test: check-compiler-interfaces $(TEST_BIN) $(BYTE_BUFFER_TEST_BIN) $(BYTE_IO_TEST_BIN) $(BYTECODE_TEST_BIN) $(BYTECODE_GOLDEN_TEST_BIN) $(BYTECODE_FIXTURES_TEST_BIN) $(VM_TEST_BIN) $(VM_HOST_INVOCATION_TEST_BIN) $(LEXER_TEST_BIN) $(PARSER_TEST_BIN) $(COMPILER_TEST_BIN) $(SOK_BIN) $(SOK_VM_BIN) $(SOK_COMPILE_VM_BIN) $(VM_LOADER_BINDINGS_TEST_BIN) $(COMPILER_DESCRIPTOR_TEST_BIN) $(SOKBC_PARITY_TEST_BIN) $(SOKBC_STRING_OPERAND_PARITY_TEST_BIN) $(SOKBC_ALL_OPCODE_PARITY_TEST_BIN)
	./$(TEST_BIN)
	./$(BYTE_BUFFER_TEST_BIN)
	./$(BYTE_IO_TEST_BIN)
	./$(BYTECODE_TEST_BIN)
	./$(BYTECODE_GOLDEN_TEST_BIN)
	sh tests/test_sokbc_serializer_parity.sh ./$(SOK_BIN) ../../compiler/test_sokbc_serializer_parity.sok ./$(SOKBC_PARITY_TEST_BIN)
	sh tests/test_sokbc_all_opcode_parity.sh ./$(SOK_BIN) ../../compiler/test_sokbc_all_opcode_parity.sok ./$(SOKBC_ALL_OPCODE_PARITY_TEST_BIN)
	./$(BYTECODE_FIXTURES_TEST_BIN)
	./$(VM_TEST_BIN)
	./$(VM_HOST_INVOCATION_TEST_BIN) ../../runtime/vm.sok
	./$(LEXER_TEST_BIN)
	./$(PARSER_TEST_BIN)
	./$(COMPILER_TEST_BIN)
	./$(COMPILER_DESCRIPTOR_TEST_BIN)
	sh tests/test_vm_cli.sh ./$(SOK_VM_BIN) ./$(VM_LOADER_BINDINGS_TEST_BIN)
	sh tests/test_sokbc_u32.sh ./$(SOK_BIN) ../../compiler/sokbc/test_u32.sok
	sh tests/test_sokbc_f64.sh ./$(SOK_BIN) ../../compiler/sokbc/test_f64.sok
	sh tests/test_sokbc_header.sh ./$(SOK_BIN) ../../compiler/sokbc/test_header.sok
	sh tests/test_sokbc_constants.sh ./$(SOK_BIN) ../../compiler/sokbc/test_constants.sok
	sh tests/test_sokbc_number.sh ./$(SOK_BIN) ../../compiler/sokbc/test_number.sok
	sh tests/test_sokbc_string_bytes.sh ./$(SOK_BIN) ../../compiler/sokbc/test_string_bytes.sok
	sh tests/test_sokbc_string.sh ./$(SOK_BIN) ../../compiler/sokbc/test_string.sok
	sh tests/test_sokbc_instruction.sh ./$(SOK_BIN) ../../compiler/sokbc/test_instruction.sok
	sh tests/test_sokbc_prototype.sh ./$(SOK_BIN) ../../compiler/sokbc/test_prototype.sok
	sh tests/test_sokbc_source_map.sh ./$(SOK_BIN) ../../compiler/sokbc/test_source_map.sok
	sh tests/test_sokbc_serialize.sh ./$(SOK_BIN) ../../compiler/sokbc/test_serialize.sok
	sh tests/test_sokbc_pipeline.sh ./$(SOK_BIN) ../../compiler/test_sokbc_pipeline.sok
	sh tests/test_sokbc_source_pipeline_vm.sh ./$(SOK_BIN) ./$(SOK_VM_BIN) ../../compiler/test_sokbc_source_pipeline_vm.sok
	sh tests/test_sok_owned_vm.sh ./$(SOK_BIN) ./$(SOK_VM_BIN) tests/fixtures/sok_owned_vm.sok
	sh tests/test_vm_source_pipeline.sh ./$(SOK_BIN)
	sh tests/test_vm_compiler.sh ./$(SOK_BIN) ./$(SOK_COMPILE_VM_BIN) ../../compiler tests/fixtures/cli_smoke.sok tests/fixtures/cli_smoke.expected
	sh tests/test_cli.sh ./$(SOK_BIN) tests/fixtures/cli_smoke.sok tests/fixtures/cli_smoke.expected tests/fixtures/modules/main.sok tests/fixtures/modules/main.expected tests/fixtures/stdlib_project/main.sok tests/fixtures/stdlib_project/main.expected tests/fixtures/stdlib tests/fixtures/stdlib_shadow/main.sok tests/fixtures/stdlib_shadow/main.expected ../../examples/stdlib_demo.sok ../../examples/stdlib_demo.expected ../../stdlib ../../examples/stdlib_salin.sok ../../examples/stdlib_salin.expected ../../examples/stdlib_balik.sok ../../examples/stdlib_balik.expected ../../examples/stdlib_gabung.sok ../../examples/stdlib_gabung.expected ../../examples/stdlib_math_koleksi.sok ../../examples/stdlib_math_koleksi.expected ../../examples/stdlib_text_koleksi.sok ../../examples/stdlib_text_koleksi.expected ../../examples/stdlib_all_modules.sok ../../examples/stdlib_all_modules.expected ../../examples/stdlib_math_sequence.sok ../../examples/stdlib_math_sequence.expected ../../examples/stdlib_koleksi_nested_builtin.sok ../../examples/stdlib_koleksi_nested_builtin.expected ../../examples/self_hosting_lexer.sok ../../examples/self_hosting_lexer.expected
	python ../../tests/test_sok_written_lexer.py ./$(SOK_BIN) ../../compiler
	sh ../../tools/test_compiler_module_bootstrap.sh ./$(SOK_BIN) ../../compiler

install: $(SOK_BIN) $(SOK_VM_BIN) $(SOK_COMPILE_VM_BIN)
	install -d $(DESTDIR)$(BINDIR)
	install -m 755 $(SOK_BIN) $(DESTDIR)$(BINDIR)/sok
	install -m 755 $(SOK_VM_BIN) $(DESTDIR)$(BINDIR)/sok-vm
	install -m 755 $(SOK_COMPILE_VM_BIN) $(DESTDIR)$(BINDIR)/sok-compile-vm

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/sok $(DESTDIR)$(BINDIR)/sok-vm $(DESTDIR)$(BINDIR)/sok-compile-vm

clean:
	rm -rf $(BUILD_DIR)
