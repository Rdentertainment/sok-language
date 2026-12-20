#include "sok_compiler.h"
#include "sok_lexer.h"
#include "sok_vm.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_value(SokRuntime *runtime,SokValue value,unsigned depth){
 if(depth>8U){fputs("…",stdout);return;}
 if(value.type==SOK_VALUE_NULL){fputs("kosong",stdout);return;}
 if(value.type==SOK_VALUE_BOOL){bool b=false;(void)sok_value_as_bool(value,&b);fputs(b?"leres":"salah",stdout);return;}
 if(value.type==SOK_VALUE_NUMBER){double n=0;(void)sok_value_as_number(value,&n);printf("%.15g",n);return;}
 if(value.type==SOK_VALUE_OBJECT){
  SokObjectType type=sok_object_type(value);
  if(type==SOK_OBJECT_STRING){const char*bytes=NULL;size_t len=0;if(sok_value_as_string(value,&bytes,&len)&&len)fwrite(bytes,1U,len,stdout);return;}
  if(type==SOK_OBJECT_LIST){size_t count=sok_list_length(runtime,value);fputc('[',stdout);for(size_t i=0;i<count;i++){SokValue item;if(i)fputs(", ",stdout);if(sok_list_get(runtime,value,i,&item))print_value(runtime,item,depth+1U);}fputc(']',stdout);return;}
  if(type==SOK_OBJECT_DICTIONARY){fputs("{kamus}",stdout);return;}
 }
 fputs("<nilai>",stdout);
}
static void output_value(void*context,SokValue value){print_value((SokRuntime*)context,value,0U);fputc('\n',stdout);}
static char *read_source(const char*path,size_t*length){
 FILE*f=fopen(path,"rb");if(!f)return NULL;
 if(fseek(f,0,SEEK_END)!=0){fclose(f);return NULL;}long size=ftell(f);
 if(size<0||(unsigned long)size>SIZE_MAX-1U||fseek(f,0,SEEK_SET)!=0){fclose(f);return NULL;}
 char*data=(char*)malloc((size_t)size+1U);if(!data){fclose(f);return NULL;}
 size_t got=fread(data,1U,(size_t)size,f);if(got!=(size_t)size||ferror(f)){free(data);fclose(f);return NULL;}
 fclose(f);data[got]='\0';*length=got;return data;
}
static const char*vm_error(SokVMExecutionCode c){
 static const char*names[]={"ok","invalid argument","invalid bytecode","out of memory","stack limit","stack underflow","type error","invalid opcode","name error","immutable assignment","duplicate binding","scope error","arithmetic error","index error","key error","arity error","return error","call depth","module import error"};
 return (size_t)c<sizeof(names)/sizeof(names[0])?names[c]:"unknown VM error";
}
static int run_file(const char*path){
 size_t length=0;char*source=read_source(path,&length);if(!source){fprintf(stderr,"SOK: cannot read '%s': %s\n",path,strerror(errno));return 66;}
 SokTokenArray tokens={0};SokLexResult lex=sok_lex(source,length,&tokens);
 if(lex.code!=SOK_LEX_OK){fprintf(stderr,"SOK lexical error at %zu:%zu (code %d)\n",lex.line,lex.column,(int)lex.code);free(source);sok_token_array_destroy(&tokens);return 65;}
 SokAstNode*ast=NULL;SokParseResult parse=sok_parse(&tokens,&ast);
 if(parse.code!=SOK_PARSE_OK){fprintf(stderr,"SOK syntax error at %zu:%zu (code %d, expected %s, got %s)\n",parse.line,parse.column,(int)parse.code,sok_token_kind_name(parse.expected),sok_token_kind_name(parse.actual));sok_token_array_destroy(&tokens);free(source);return 65;}
 SokNativeProgram*program=NULL;SokCompileResult compiled=sok_compile_native(ast,&program);
 if(compiled.code!=SOK_COMPILE_OK){fprintf(stderr,"SOK compile error at %zu:%zu (code %d, AST %s)\n",compiled.node_line,compiled.node_column,(int)compiled.code,sok_ast_kind_name(compiled.node_kind));sok_ast_destroy(ast);sok_token_array_destroy(&tokens);free(source);return 65;}
 SokRuntime*runtime=sok_runtime_new();if(!runtime){fputs("SOK: cannot create runtime\n",stderr);sok_native_program_destroy(program);sok_ast_destroy(ast);sok_token_array_destroy(&tokens);free(source);return 70;}
 SokVMResult result=sok_vm_execute(runtime,sok_native_program_bytecode(program),output_value,runtime);
 int status=0;if(result.code!=SOK_VM_OK){fprintf(stderr,"SOK runtime error at instruction %zu: %s\n",result.instruction_offset,vm_error(result.code));status=70;}
 (void)sok_gc_collect(runtime);sok_runtime_destroy(runtime);sok_native_program_destroy(program);sok_ast_destroy(ast);sok_token_array_destroy(&tokens);free(source);return status;
}
int main(int argc,char**argv){
 if(argc!=3||strcmp(argv[1],"run")!=0){fprintf(stderr,"Usage: sok run <file.sok>\n");return 64;}
 return run_file(argv[2]);
}
