#include "sok_value.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
struct SokObject { SokObjectType type; bool marked; struct SokObject *next; };
typedef struct { SokObject base; size_t length; char bytes[]; } SokStringObject;
typedef struct { SokObject base; size_t length, capacity; SokValue *items; } SokListObject;
struct SokRuntime { SokObject *objects; size_t object_count; SokValue *roots; size_t root_count, root_capacity; };
static SokValue make_value(SokValueType type) { SokValue v={0}; v.type=type; return v; }
static SokObject *find_object(SokRuntime *r,const SokObject *p) {
 if(!r||!p)return NULL; for(SokObject *o=r->objects;o;o=o->next)if(o==p)return o; return NULL;
}
static void free_object(SokObject *o) { if(o->type==SOK_OBJECT_LIST)free(((SokListObject *)o)->items); free(o); }
SokRuntime *sok_runtime_new(void){return (SokRuntime *)calloc(1,sizeof(SokRuntime));}
void sok_runtime_destroy(SokRuntime *r){if(!r)return; SokObject *o=r->objects; while(o){SokObject *n=o->next;free_object(o);o=n;} free(r->roots);free(r);}
SokValue sok_null(void){return make_value(SOK_VALUE_NULL);}
SokValue sok_bool(bool b){SokValue v=make_value(SOK_VALUE_BOOL);v.as.boolean=b;return v;}
SokValue sok_number(double n){SokValue v=make_value(SOK_VALUE_NUMBER);v.as.number=n;return v;}
static bool link_object(SokRuntime *r,SokObject *o){if(!r||!o||r->object_count==SIZE_MAX)return false;o->next=r->objects;r->objects=o;r->object_count++;return true;}
SokValue sok_string(SokRuntime *r,const char *bytes,size_t n){
 if(!r||(bytes==NULL&&n)||n>SIZE_MAX-sizeof(SokStringObject)-1U)return sok_null();
 SokStringObject *s=(SokStringObject *)malloc(sizeof(*s)+n+1U);if(!s)return sok_null();
 s->base.type=SOK_OBJECT_STRING;s->base.marked=false;s->length=n;if(n)memcpy(s->bytes,bytes,n);s->bytes[n]='\0';
 if(!link_object(r,&s->base)){free(s);return sok_null();} SokValue v=make_value(SOK_VALUE_OBJECT);v.as.object=&s->base;return v;
}
SokValue sok_list_new(SokRuntime *r){
 if(!r||r->object_count==SIZE_MAX)return sok_null();SokListObject *l=(SokListObject *)calloc(1,sizeof(*l));if(!l)return sok_null();
 l->base.type=SOK_OBJECT_LIST;l->base.marked=false;if(!link_object(r,&l->base)){free(l);return sok_null();}
 SokValue v=make_value(SOK_VALUE_OBJECT);v.as.object=&l->base;return v;
}
static SokListObject *owned_list(SokRuntime *r,SokValue v){
 if(!r||v.type!=SOK_VALUE_OBJECT||!v.as.object)return NULL;SokObject *o=find_object(r,v.as.object);
 return o&&o->type==SOK_OBJECT_LIST?(SokListObject *)o:NULL;
}
bool sok_list_append(SokRuntime *r,SokValue v,SokValue item){
 SokListObject *l=owned_list(r,v);if(!l)return false;
 if(l->length==l->capacity){size_t cap=l->capacity?l->capacity*2U:8U;
 if(cap<l->capacity||cap>SIZE_MAX/sizeof(SokValue))return false;
 SokValue *p=(SokValue *)realloc(l->items,cap*sizeof(SokValue));if(!p)return false;l->items=p;l->capacity=cap;}
 l->items[l->length++]=item;return true;
}
bool sok_list_get(SokRuntime *r,SokValue v,size_t i,SokValue *out){SokListObject *l=owned_list(r,v);if(!l||!out||i>=l->length)return false;*out=l->items[i];return true;}
size_t sok_list_length(SokRuntime *r,SokValue v){SokListObject *l=owned_list(r,v);return l?l->length:0U;}
bool sok_root_push(SokRuntime *r,SokValue v){
 if(!r)return false;if(r->root_count==r->root_capacity){size_t cap=r->root_capacity?r->root_capacity*2U:8U;
 if(cap<r->root_capacity||cap>SIZE_MAX/sizeof(SokValue))return false;
 SokValue *p=(SokValue *)realloc(r->roots,cap*sizeof(SokValue));if(!p)return false;r->roots=p;r->root_capacity=cap;}
 r->roots[r->root_count++]=v;return true;
}
bool sok_root_pop(SokRuntime *r,size_t n){if(!r||n>r->root_count)return false;r->root_count-=n;return true;}
static void mark_value(SokRuntime *,SokValue);
static void mark_object(SokRuntime *r,SokObject *o){
 if(!o||o->marked)return;o->marked=true;
 if(o->type==SOK_OBJECT_LIST){SokListObject *l=(SokListObject *)o;for(size_t i=0;i<l->length;i++)mark_value(r,l->items[i]);}
}
static void mark_value(SokRuntime *r,SokValue v){if(v.type==SOK_VALUE_OBJECT&&v.as.object){SokObject *o=find_object(r,v.as.object);if(o)mark_object(r,o);}}
size_t sok_gc_collect(SokRuntime *r){
 if(!r)return 0U;for(size_t i=0;i<r->root_count;i++)mark_value(r,r->roots[i]);
 size_t freed=0;SokObject **p=&r->objects;while(*p){SokObject *o=*p;if(!o->marked){*p=o->next;free_object(o);r->object_count--;freed++;}else{o->marked=false;p=&o->next;}}return freed;
}
size_t sok_runtime_object_count(const SokRuntime *r){return r?r->object_count:0U;}
SokValueType sok_value_type(SokValue v){return v.type;}
bool sok_value_as_bool(SokValue v,bool *out){if(v.type!=SOK_VALUE_BOOL||!out)return false;*out=v.as.boolean;return true;}
bool sok_value_as_number(SokValue v,double *out){if(v.type!=SOK_VALUE_NUMBER||!out)return false;*out=v.as.number;return true;}
bool sok_value_as_string(SokValue v,const char **bytes,size_t *n){
 if(v.type!=SOK_VALUE_OBJECT||!v.as.object||!bytes||!n||v.as.object->type!=SOK_OBJECT_STRING)return false;
 SokStringObject *s=(SokStringObject *)v.as.object;*bytes=s->bytes;*n=s->length;return true;
}
SokObjectType sok_object_type(SokValue v){return v.type==SOK_VALUE_OBJECT&&v.as.object?v.as.object->type:(SokObjectType)0;}
