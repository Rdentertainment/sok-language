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
 /* Collection and postfix AST locations point at their closing delimiter. */
 n=parse_ok("tulis [1]\ntulis {\"a\": 1}\ntulis f(2)\ntulis a[0]\n",&t);
 assert(n->child_count==4U);
 assert(n->children[0]->children[0]->kind==SOK_AST_LIST);
 assert(n->children[0]->children[0]->line==1U&&n->children[0]->children[0]->column==9U);
 assert(n->children[1]->children[0]->kind==SOK_AST_DICT);
 assert(n->children[1]->children[0]->line==2U&&n->children[1]->children[0]->column==14U);
 assert(n->children[2]->children[0]->kind==SOK_AST_CALL);
 assert(n->children[2]->children[0]->line==3U&&n->children[2]->children[0]->column==10U);
 assert(n->children[3]->children[0]->kind==SOK_AST_INDEX);
 assert(n->children[3]->children[0]->line==4U&&n->children[3]->children[0]->column==10U);
 sok_ast_destroy(n);sok_token_array_destroy(&t);
 /* Statement and block nodes follow the last-consumed-token location convention. */
 n=parse_ok("tulis 1\ntetep x = 2\nx = 4\nbalikeun 5\nmun leres { tulis 6 }\nsalila leres { tulis 7 }\nkeur x dina [1] { tulis x }\nfungsi f() { balikeun 8 }\n1 + 2\n",&t);
 assert(n->child_count==9U);
 assert(n->children[0]->kind==SOK_AST_PRINT&&n->children[0]->line==1U&&n->children[0]->column==7U);
 assert(n->children[1]->kind==SOK_AST_DECLARE&&n->children[1]->line==2U&&n->children[1]->column==11U);
 assert(n->children[2]->kind==SOK_AST_ASSIGN&&n->children[2]->line==3U&&n->children[2]->column==5U);
 assert(n->children[3]->kind==SOK_AST_RETURN&&n->children[3]->line==4U&&n->children[3]->column==10U);
 assert(n->children[4]->kind==SOK_AST_IF&&n->children[4]->line==5U&&n->children[4]->column==21U);
 assert(n->children[4]->children[1]->line==5U&&n->children[4]->children[1]->column==21U);
 assert(n->children[4]->children[1]->children[0]->column==19U);
 assert(n->children[5]->kind==SOK_AST_WHILE&&n->children[5]->line==6U&&n->children[5]->column==24U);
 assert(n->children[5]->children[1]->line==6U&&n->children[5]->children[1]->column==24U);
 assert(n->children[6]->kind==SOK_AST_FOR&&n->children[6]->line==7U&&n->children[6]->column==27U);
 assert(n->children[6]->children[1]->line==7U&&n->children[6]->children[1]->column==27U);
 assert(n->children[7]->kind==SOK_AST_FUNCTION&&n->children[7]->line==8U&&n->children[7]->column==25U);
 assert(n->children[7]->children[0]->line==8U&&n->children[7]->children[0]->column==25U);
 assert(n->children[7]->children[0]->children[0]->column==23U);
 assert(n->children[8]->kind==SOK_AST_EXPRESSION&&n->children[8]->line==9U&&n->children[8]->column==5U);
 sok_ast_destroy(n);sok_token_array_destroy(&t);
 n=parse_ok("tulis 1\ntulis 1.0\n",&t);
 assert(n->child_count==2U);
 assert(!n->children[0]->children[0]->number_is_float);
 assert(n->children[1]->children[0]->number_is_float);
 sok_ast_destroy(n);sok_token_array_destroy(&t);
 assert(sok_lex("tulis )",7U,&t).code==SOK_LEX_OK);
 SokParseResult r=sok_parse(&t,&n);assert(r.code!=SOK_PARSE_OK&&n==NULL);
 sok_token_array_destroy(&t);
 /* Statements must be separated by a physical newline. */
 assert(sok_lex("tulis 1 tulis 2",15U,&t).code==SOK_LEX_OK);
 r=sok_parse(&t,&n);assert(r.code==SOK_PARSE_EXPECTED_TOKEN&&n==NULL);
 sok_token_array_destroy(&t);
 assert(sok_lex("mun leres { tulis 1 tulis 2 }",29U,&t).code==SOK_LEX_OK);
 r=sok_parse(&t,&n);assert(r.code==SOK_PARSE_EXPECTED_TOKEN&&n==NULL);
 sok_token_array_destroy(&t);return 0;
}