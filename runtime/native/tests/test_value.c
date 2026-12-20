#include "sok_value.h"
#include <assert.h>
#include <math.h>
#include <string.h>
int main(void){
 SokRuntime *r=sok_runtime_new();assert(r);
 SokValue n=sok_null();assert(sok_value_type(n)==SOK_VALUE_NULL);
 bool b=false;assert(sok_value_as_bool(sok_bool(true),&b)&&b);
 double d=0;assert(sok_value_as_number(sok_number(42.5),&d)&&fabs(d-42.5)<1e-6);
 SokValue s=sok_string(r,"SOK",3),binary=sok_string(r,"A\0B",3);
 const char *bytes=NULL;size_t len=0;assert(sok_value_as_string(s,&bytes,&len)&&len==3&&!memcmp(bytes,"SOK",3));
 assert(sok_value_as_string(binary,&bytes,&len)&&len==3&&!memcmp(bytes,"A\0B",3));
 assert(sok_root_push(r,s));assert(sok_gc_collect(r)==1);assert(sok_root_pop(r,1));assert(sok_gc_collect(r)==1);
 SokValue parent=sok_list_new(r),child=sok_list_new(r),nested=sok_string(r,"nested",6),got=sok_null();
 assert(sok_root_push(r,parent));assert(sok_list_append(r,parent,child));assert(sok_list_append(r,child,nested));
 assert(sok_list_length(r,parent)==1&&sok_list_get(r,parent,0,&got)&&sok_object_type(got)==SOK_OBJECT_LIST);
 assert(sok_gc_collect(r)==0&&sok_runtime_object_count(r)==3);
 assert(sok_list_get(r,child,0,&got)&&sok_value_as_string(got,&bytes,&len)&&len==6);
 assert(sok_list_append(r,child,parent));assert(sok_root_pop(r,1));assert(sok_gc_collect(r)==3);
 assert(sok_runtime_object_count(r)==0&&sok_gc_collect(r)==0);
 assert(!sok_list_append(r,s,n)&&!sok_list_get(r,parent,0,NULL)&&sok_list_length(r,n)==0);
 assert(!sok_root_pop(r,1));assert(!sok_root_push(NULL,n));assert(sok_gc_collect(NULL)==0);
 sok_runtime_destroy(r);return 0;
}
