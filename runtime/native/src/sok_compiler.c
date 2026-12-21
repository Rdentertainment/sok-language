#include "sok_compiler.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct SokNativeProgram {
 SokBytecodeProgram bytecode;
 SokBytecodeConstant *constants; size_t constant_count, constant_capacity;
 SokBytecodeInstruction *instructions; size_t instruction_count, instruction_capacity;
 SokBytecodePrototype *prototypes; size_t prototype_count, prototype_capacity;
 SokBytecodeSourceLocation *source_map; size_t source_capacity;
};
typedef struct { const SokAstNode *node; uint32_t prototype_index; } PendingFunction;
typedef struct { SokNativeProgram *program; SokCompileResult result; const SokAstNode *current; bool failed; PendingFunction *pending; size_t pending_count, pending_capacity, pending_next; } Compiler;
static bool grow(void **ptr,size_t *capacity,size_t need,size_t item){
 if (need <= *capacity) return true;
 size_t cap = *capacity ? *capacity : 16U;
 while(cap<need){if(cap>SIZE_MAX/2U){cap=need;break;}cap*=2U;}
 if (cap > SIZE_MAX / item) return false;
 void *p = realloc(*ptr, cap * item);
 if (!p) return false;
 *ptr = p;
 *capacity = cap;
 return true;
}
static void fail(Compiler*c,SokCompileCode code,const SokAstNode*n){
 if (c->failed) return;
 c->failed = true;
 c->result.code = code;
 c->result.node_line = n ? n->line : 0U;
 c->result.node_column = n ? n->column : 0U;
 c->result.node_kind = n ? n->kind : SOK_AST_BLOCK;
}
static uint32_t add_constant(Compiler*c,SokBytecodeConstant value,const SokAstNode*n){
 SokNativeProgram*p=c->program;if(p->constant_count>=UINT32_MAX||!grow((void**)&p->constants,&p->constant_capacity,p->constant_count+1U,sizeof(*p->constants))){fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);return 0U;}
 uint32_t index=(uint32_t)p->constant_count;p->constants[p->constant_count++]=value;return index;
}
static uint32_t add_string(Compiler*c,const char*s,const SokAstNode*n){
 size_t len=s?strlen(s):0U;char*copy=(char*)malloc(len+1U);if(!copy){fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);return 0U;}if(len)memcpy(copy,s,len);copy[len]='\0';
 SokBytecodeConstant v={.type=SOK_BC_STRING,.as.string={copy,len}};return add_constant(c,v,n);
}
static size_t emit(Compiler*c,SokBytecodeOpcode op,uint32_t a,uint32_t b,const SokAstNode*n){
 SokNativeProgram*p=c->program;if(p->instruction_count>=UINT32_MAX||!grow((void**)&p->instructions,&p->instruction_capacity,p->instruction_count+1U,sizeof(*p->instructions))||!grow((void**)&p->source_map,&p->source_capacity,p->instruction_count+1U,sizeof(*p->source_map))){fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);return 0U;}
 size_t at=p->instruction_count++;p->instructions[at]=(SokBytecodeInstruction){op,a,b};
 uint32_t line=0U,column=0U;if(n&&n->line<=UINT32_MAX&&n->column<=UINT32_MAX){line=(uint32_t)n->line;column=(uint32_t)n->column;}
 p->source_map[at]=(SokBytecodeSourceLocation){line,column,NULL,0U};return at;
}
static void patch(Compiler*c,size_t at,uint32_t target){if(at<c->program->instruction_count)c->program->instructions[at].a=target;else fail(c,SOK_COMPILE_INVALID_AST,c->current);}
static bool add_prototype(Compiler*c,SokBytecodePrototype proto,const SokAstNode*n,uint32_t*out){
 SokNativeProgram*p=c->program;if(p->prototype_count>=UINT32_MAX||!grow((void**)&p->prototypes,&p->prototype_capacity,p->prototype_count+1U,sizeof(*p->prototypes))){free((void*)proto.parameter_constants);fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);return false;}
 *out=(uint32_t)p->prototype_count;p->prototypes[p->prototype_count++]=proto;return true;
}
static void statement(Compiler*c,const SokAstNode*n);
static void expression(Compiler*c,const SokAstNode*n);
static void block(Compiler*c,const SokAstNode*n){if(!n||n->kind!=SOK_AST_BLOCK){fail(c,SOK_COMPILE_INVALID_AST,n);return;}for(size_t i=0;i<n->child_count&&!c->failed;i++)statement(c,n->children[i]);}
static void statement(Compiler*c,const SokAstNode*n){
 if(!n){fail(c,SOK_COMPILE_INVALID_AST,n);return;}c->current=n;
 switch(n->kind){
 case SOK_AST_BLOCK:block(c,n);break;
 case SOK_AST_PRINT: if(n->child_count!=1U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);emit(c,SOK_BC_PRINT,0U,0U,n);break;
 case SOK_AST_EXPRESSION:if(n->child_count!=1U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);emit(c,SOK_BC_POP,0U,0U,n);break;
 case SOK_AST_DECLARE:if(n->child_count!=1U||!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);emit(c,SOK_BC_DEFINE,add_string(c,n->text,n),n->mutable_binding?1U:0U,n);break;
 case SOK_AST_ASSIGN:if(n->child_count!=1U||!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);emit(c,SOK_BC_STORE,add_string(c,n->text,n),0U,n);break;
 case SOK_AST_INDEX_ASSIGN:
  if(n->child_count!=2U||n->children[0]->kind!=SOK_AST_INDEX||n->children[0]->child_count!=2U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}
  expression(c,n->children[0]->children[0]);expression(c,n->children[0]->children[1]);expression(c,n->children[1]);emit(c,SOK_BC_STORE_INDEX,0U,0U,n);break;
 case SOK_AST_IF:{
  if(n->child_count<2U||n->child_count>3U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}
  expression(c,n->children[0]);size_t no=emit(c,SOK_BC_JUMP_IF_FALSE,0U,0U,n);
  emit(c,SOK_BC_ENTER_SCOPE,0U,0U,n);statement(c,n->children[1]);emit(c,SOK_BC_EXIT_SCOPE,0U,0U,n);
  if(n->child_count==3U){size_t end=emit(c,SOK_BC_JUMP,0U,0U,n);patch(c,no,(uint32_t)c->program->instruction_count);emit(c,SOK_BC_ENTER_SCOPE,0U,0U,n);statement(c,n->children[2]);emit(c,SOK_BC_EXIT_SCOPE,0U,0U,n);patch(c,end,(uint32_t)c->program->instruction_count);}else patch(c,no,(uint32_t)c->program->instruction_count);break;}
 case SOK_AST_WHILE:{
  if(n->child_count!=2U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}uint32_t start=(uint32_t)c->program->instruction_count;expression(c,n->children[0]);size_t done=emit(c,SOK_BC_JUMP_IF_FALSE,0U,0U,n);emit(c,SOK_BC_ENTER_SCOPE,0U,0U,n);statement(c,n->children[1]);emit(c,SOK_BC_EXIT_SCOPE,0U,0U,n);emit(c,SOK_BC_JUMP,start,0U,n);patch(c,done,(uint32_t)c->program->instruction_count);break;}
 case SOK_AST_FOR:{
  if(n->child_count!=2U||!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);emit(c,SOK_BC_ITER_START,0U,0U,n);uint32_t start=(uint32_t)c->program->instruction_count;size_t next=emit(c,SOK_BC_ITER_NEXT,add_string(c,n->text,n),0U,n);statement(c,n->children[1]);emit(c,SOK_BC_EXIT_SCOPE,0U,0U,n);emit(c,SOK_BC_JUMP,start,0U,n);if(c->program->instruction_count>UINT32_MAX){fail(c,SOK_COMPILE_LIMIT,n);break;}c->program->instructions[next].b=(uint32_t)c->program->instruction_count;break;}
 case SOK_AST_FUNCTION:{
  if(!n->text||n->child_count<1U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}
  size_t count=n->child_count-1U;
  if(count>UINT32_MAX||count>SIZE_MAX/sizeof(uint32_t)){fail(c,SOK_COMPILE_LIMIT,n);break;}
  uint32_t*params=count?(uint32_t*)malloc(count*sizeof(*params)):NULL;
  if(count&&!params){fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);break;}
  for(size_t i=0;i<count;i++){
   if(!n->children[i]||n->children[i]->kind!=SOK_AST_VARIABLE||!n->children[i]->text){
    free(params);fail(c,SOK_COMPILE_INVALID_AST,n);return;
   }
   params[i]=add_string(c,n->children[i]->text,n);
   if(c->failed){free(params);return;}
  }
  uint32_t name=add_string(c,n->text,n),proto_index=0U;
  if(c->failed){free(params);return;}
  SokBytecodePrototype proto={name,params,count,0U,0U};
  if(!add_prototype(c,proto,n,&proto_index))return;
  if(!grow((void**)&c->pending,&c->pending_capacity,c->pending_count+1U,sizeof(*c->pending))){
   fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);return;
  }
  c->pending[c->pending_count++]=(PendingFunction){n,proto_index};
  emit(c,SOK_BC_MAKE_FUNCTION,proto_index,0U,n);
  emit(c,SOK_BC_DEFINE,name,0U,n);
  break;}
 case SOK_AST_RETURN:{
  if(n->child_count>1U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}if(n->child_count)expression(c,n->children[0]);else{SokBytecodeConstant v={.type=SOK_BC_NULL};uint32_t ci=add_constant(c,v,n);emit(c,SOK_BC_CONST,ci,0U,n);}emit(c,SOK_BC_RETURN,0U,0U,n);break;}
 case SOK_AST_IMPORT:if(!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}emit(c,SOK_BC_IMPORT,add_string(c,n->text,n),0U,n);break;
 default:fail(c,SOK_COMPILE_UNSUPPORTED_NODE,n);break;
 }
}
static void expression(Compiler*c,const SokAstNode*n){
 if(!n){fail(c,SOK_COMPILE_INVALID_AST,n);return;}c->current=n;
 switch(n->kind){
 case SOK_AST_LITERAL:{
  SokBytecodeConstant v={0};switch(n->literal_kind){case SOK_AST_LITERAL_NULL:v.type=SOK_BC_NULL;break;case SOK_AST_LITERAL_BOOL:v.type=SOK_BC_BOOL;v.as.boolean=n->boolean;break;case SOK_AST_LITERAL_NUMBER:v.type=SOK_BC_NUMBER;v.number_is_float=n->number_is_float;v.as.number=n->number;break;case SOK_AST_LITERAL_STRING:{v.type=SOK_BC_STRING;size_t len=n->text?strlen(n->text):0U;char*s=(char*)malloc(len+1U);if(!s){fail(c,SOK_COMPILE_OUT_OF_MEMORY,n);return;}if(len)memcpy(s,n->text,len);s[len]='\0';v.as.string.bytes=s;v.as.string.length=len;break;}default:fail(c,SOK_COMPILE_INVALID_AST,n);return;}emit(c,SOK_BC_CONST,add_constant(c,v,n),0U,n);break;}
 case SOK_AST_VARIABLE:if(!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}emit(c,SOK_BC_LOAD,add_string(c,n->text,n),0U,n);break;
 case SOK_AST_UNARY:if(n->child_count!=1U||!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);emit(c,strcmp(n->text,"-")==0?SOK_BC_NEG:SOK_BC_NOT,0U,0U,n);break;
 case SOK_AST_BINARY:{
  if(n->child_count!=2U||!n->text){fail(c,SOK_COMPILE_INVALID_AST,n);break;}
  if(strcmp(n->text,"jeung")==0||strcmp(n->text,"atawa")==0){expression(c,n->children[0]);emit(c,SOK_BC_TO_BOOL,0U,0U,n);emit(c,SOK_BC_DUP,0U,0U,n);size_t jump=emit(c,strcmp(n->text,"jeung")==0?SOK_BC_JUMP_IF_FALSE:SOK_BC_JUMP_IF_TRUE,0U,0U,n);emit(c,SOK_BC_POP,0U,0U,n);expression(c,n->children[1]);emit(c,SOK_BC_TO_BOOL,0U,0U,n);patch(c,jump,(uint32_t)c->program->instruction_count);}
  else{expression(c,n->children[0]);expression(c,n->children[1]);emit(c,SOK_BC_BINARY,add_string(c,n->text,n),0U,n);}break;}
 case SOK_AST_LIST:for(size_t i=0;i<n->child_count;i++)expression(c,n->children[i]);if(n->child_count>UINT32_MAX){fail(c,SOK_COMPILE_LIMIT,n);break;}emit(c,SOK_BC_BUILD_LIST,(uint32_t)n->child_count,0U,n);break;
 case SOK_AST_DICT:if(n->child_count%2U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}for(size_t i=0;i<n->child_count;i++)expression(c,n->children[i]);if(n->child_count/2U>UINT32_MAX){fail(c,SOK_COMPILE_LIMIT,n);break;}emit(c,SOK_BC_BUILD_DICT,(uint32_t)(n->child_count/2U),0U,n);break;
 case SOK_AST_INDEX:if(n->child_count!=2U){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);expression(c,n->children[1]);emit(c,SOK_BC_GET_INDEX,0U,0U,n);break;
 case SOK_AST_CALL:if(n->child_count<1U||n->child_count-1U>UINT32_MAX){fail(c,SOK_COMPILE_INVALID_AST,n);break;}expression(c,n->children[0]);for(size_t i=1;i<n->child_count;i++)expression(c,n->children[i]);emit(c,SOK_BC_CALL,(uint32_t)(n->child_count-1U),0U,n);break;
 default:fail(c,SOK_COMPILE_UNSUPPORTED_NODE,n);break;
 }
}
SokCompileResult sok_compile_native(const SokAstNode*root,SokNativeProgram**out){
 if (out) *out = NULL;
 if (!root || !out) return (SokCompileResult){SOK_COMPILE_INVALID_ARGUMENT,0U,0U,SOK_AST_BLOCK};
 SokNativeProgram*p=(SokNativeProgram*)calloc(1U,sizeof(*p));if(!p)return(SokCompileResult){SOK_COMPILE_OUT_OF_MEMORY,0U,0U,SOK_AST_BLOCK};
 Compiler c={p,{SOK_COMPILE_OK,0U,0U,SOK_AST_BLOCK},root,false,NULL,0U,0U,0U};statement(&c,root);
 if(!c.failed)emit(&c,SOK_BC_HALT,0U,0U,root);
 while(!c.failed&&c.pending_next<c.pending_count){
  PendingFunction pending=c.pending[c.pending_next++];
  size_t start=p->instruction_count;
  if(start>UINT32_MAX){fail(&c,SOK_COMPILE_LIMIT,pending.node);break;}
  p->prototypes[pending.prototype_index].start=(uint32_t)start;
  emit(&c,SOK_BC_ENTER_SCOPE,0U,0U,pending.node);
  statement(&c,pending.node->children[pending.node->child_count-1U]);
  emit(&c,SOK_BC_EXIT_SCOPE,0U,0U,pending.node);
  SokBytecodeConstant nullv={.type=SOK_BC_NULL};
  uint32_t ci=add_constant(&c,nullv,pending.node);
  emit(&c,SOK_BC_CONST,ci,0U,pending.node);
  emit(&c,SOK_BC_RETURN,0U,0U,pending.node);
  if(p->instruction_count>UINT32_MAX){fail(&c,SOK_COMPILE_LIMIT,pending.node);break;}
  p->prototypes[pending.prototype_index].end=(uint32_t)p->instruction_count;
 }
 free(c.pending);
 if(c.failed){sok_native_program_destroy(p);return c.result;}
 p->bytecode=(SokBytecodeProgram){SOK_BYTECODE_FORMAT_VERSION,p->constants,p->constant_count,p->instructions,p->instruction_count,p->prototypes,p->prototype_count,p->source_map,p->instruction_count};
 SokBytecodeValidationResult valid=sok_bytecode_validate(&p->bytecode);if(valid.code!=SOK_BC_VALID){sok_native_program_destroy(p);return(SokCompileResult){SOK_COMPILE_INVALID_AST,0U,0U,SOK_AST_BLOCK};}
 *out=p;return c.result;
}
const SokBytecodeProgram*sok_native_program_bytecode(const SokNativeProgram*p){return p?&p->bytecode:NULL;}
void sok_native_program_destroy(SokNativeProgram*p){if(!p)return;for(size_t i=0;i<p->constant_count;i++)if(p->constants[i].type==SOK_BC_STRING)free((void*)p->constants[i].as.string.bytes);for(size_t i=0;i<p->prototype_count;i++)free((void*)p->prototypes[i].parameter_constants);free(p->constants);free(p->instructions);free(p->prototypes);free(p->source_map);free(p);}
