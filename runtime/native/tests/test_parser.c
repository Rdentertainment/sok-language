#include "sok_parser.h"
#include <assert.h>
#include <string.h>
static SokAstNode *parse_ok(const char*s,SokTokenArray*t){assert(sok_lex(s,strlen(s),t).code==SOK_LEX_OK);SokAstNode*n=NULL;SokParseResult r=sok_parse(t,&n);assert(r.code==SOK_PARSE_OK&&n);return n;}
int main(void){
 SokTokenArray t={0};SokAstNode*n=parse_ok("tetep x = 1 + 2 * 3\nrobah y = [x, 4]\ntulis y[0]\nmun x >= 2 { tulis leres } lain { tulis salah }\n",&t);
 assert(n->kind==SOK_AST_BLOCK&&n->child_count==4U);
 assert(n->children[0]->kind==SOK_AST_DECLARE&&!n->children[0]->mutable_binding);
 assert(n->children[0]->children[0]->kind==SOK_AST_BINARY);
 assert(strcmp(n->children[0]->children[0]->text,"+")==0);
 assert(n->children[1]->mutable_binding&&n->children[1]->children[0]->kind==SOK_AST_LIST);
 assert(n->children[2]->children[0]->kind==SOK_AST_INDEX);
 assert(n->children[3]->kind==SOK_AST_IF&&n->children[3]->child_count==3U);
 sok_ast_destroy(n);sok_token_array_destroy(&t);
 n=parse_ok("fungsi tambah(a, b) { balikeun a + b }\ntulis tambah(2, 3)\nkeur x dina [1,2] { tulis x }\n",&t);
 assert(n->child_count==3U&&n->children[0]->kind==SOK_AST_FUNCTION);
 assert(n->children[0]->child_count==3U&&n->children[1]->children[0]->kind==SOK_AST_CALL);
 sok_ast_destroy(n);sok_token_array_destroy(&t);
 n=parse_ok("tulis 1\ntulis 1.0\n",&t);
 assert(n->child_count==2U);
 assert(!n->children[0]->children[0]->number_is_float);
 assert(n->children[1]->children[0]->number_is_float);
 sok_ast_destroy(n);sok_token_array_destroy(&t);
 assert(sok_lex("tulis )",7U,&t).code==SOK_LEX_OK);
 SokParseResult r=sok_parse(&t,&n);assert(r.code!=SOK_PARSE_OK&&n==NULL);
 /* Statements must be separated by a physical newline. */
 assert(sok_lex("tulis 1 tulis 2",15U,&t).code==SOK_LEX_OK);
 r=sok_parse(&t,&n);assert(r.code==SOK_PARSE_EXPECTED_TOKEN&&n==NULL);
 sok_token_array_destroy(&t);
 assert(sok_lex("mun leres { tulis 1 tulis 2 }",29U,&t).code==SOK_LEX_OK);
 r=sok_parse(&t,&n);assert(r.code==SOK_PARSE_EXPECTED_TOKEN&&n==NULL);
 sok_token_array_destroy(&t);
 sok_token_array_destroy(&t);return 0;
}