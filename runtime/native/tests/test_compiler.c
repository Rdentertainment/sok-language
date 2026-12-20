#include "sok_compiler.h"
#include "sok_lexer.h"
#include "sok_vm.h"
#include <assert.h>
#include <string.h>
typedef struct { SokValue values[32]; size_t count; } Output;
static void capture(void *ctx,SokValue v){Output*o=(Output*)ctx;assert(o->count<32U);o->values[o->count++]=v;}
static SokNativeProgram *compile(const char*source,SokTokenArray*t){
 assert(sok_lex(source,strlen(source),t).code==SOK_LEX_OK);
 SokAstNode*ast=NULL;SokParseResult parsed=sok_parse(t,&ast);assert(parsed.code==SOK_PARSE_OK&&ast);
 SokNativeProgram*p=NULL;SokCompileResult result=sok_compile_native(ast,&p);
 assert(result.code==SOK_COMPILE_OK&&p);sok_ast_destroy(ast);return p;
}
static void expect_number(SokValue v,double expected){double n=0;assert(sok_value_as_number(v,&n)&&n==expected);}
int main(void){
 const char*source=
 "tetep x = 2\n"
 "robah y = 0\n"
 "salila y < 3 { tulis x + y\n y = y + 1 }\n"
 "fungsi tambah(a, b) { balikeun a + b }\n"
 "tulis tambah(4, 5)\n"
 "tetep arr = [7, 8]\n"
 "arr[1] = 9\n"
 "tulis arr[1]\n"
 "mun y == 3 { tulis leres } lain { tulis salah }\n"
 "keur item dina [3, 4] { tulis item }\n"
 "tetep kamus = { \"ngaran\": \"SOK\" }\n"
 "tulis kamus[\"ngaran\"]\n";
 SokTokenArray tokens={0};SokNativeProgram*p=compile(source,&tokens);
 const SokBytecodeProgram*bc=sok_native_program_bytecode(p);assert(bc&&bc->version==SOK_BYTECODE_FORMAT_VERSION);
 SokRuntime*runtime=sok_runtime_new();assert(runtime);Output out={{{0}},0U};
 SokVMResult r=sok_vm_execute(runtime,bc,capture,&out);assert(r.code==SOK_VM_OK);
 assert(out.count==9U);
 expect_number(out.values[0],2);expect_number(out.values[1],3);expect_number(out.values[2],4);
 expect_number(out.values[3],9);expect_number(out.values[4],9);
 bool b=false;assert(sok_value_as_bool(out.values[5],&b)&&b);
 expect_number(out.values[6],3);expect_number(out.values[7],4);
 const char*bytes=NULL;size_t length=0;assert(sok_value_as_string(out.values[8],&bytes,&length));
 assert(length==3U&&memcmp(bytes,"SOK",3U)==0);
 assert(sok_root_depth(runtime)==0U);(void)sok_gc_collect(runtime);assert(sok_runtime_object_count(runtime)==0U);
 sok_runtime_destroy(runtime);sok_native_program_destroy(p);sok_token_array_destroy(&tokens);
 const char*import_source="paké demo\\n";
 SokTokenArray import_tokens={0};SokNativeProgram*import_compiled=compile(import_source,&import_tokens);
 const SokBytecodeProgram*import_bc=sok_native_program_bytecode(import_compiled);
 assert(import_bc&&import_bc->instruction_count==2U);
 assert(import_bc->instructions[0].opcode==SOK_BC_IMPORT);
 assert(import_bc->constants[import_bc->instructions[0].a].type==SOK_BC_STRING);
 assert(import_bc->constants[import_bc->instructions[0].a].as.string.length==4U);
 assert(memcmp(import_bc->constants[import_bc->instructions[0].a].as.string.bytes,"demo",4U)==0);
 sok_native_program_destroy(import_compiled);sok_token_array_destroy(&import_tokens);
 return 0;
}