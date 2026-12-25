#include "sok_bytecode.h"
#include "sok_byte_buffer.h"

#include <float.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define SOK_BC_HEADER_SIZE 28U
#define SOK_BC_NULL_SOURCE UINT32_MAX
static const uint8_t sok_bc_magic[8] = { 'S', 'O', 'K', 'B', 'C', '\r', '\n', 0x1aU };

typedef struct { uint8_t *bytes; size_t length; size_t capacity; } Writer;
typedef struct { const uint8_t *bytes; size_t length; size_t offset; } Reader;

static SokBytecodeCodecResult codec_result(SokBytecodeCodecCode code, size_t offset) {
    SokBytecodeCodecResult r = { code, offset };
    return r;
}
static bool writer_reserve(Writer *w, size_t amount) {
    if (amount > SIZE_MAX - w->length) return false;
    size_t need = w->length + amount;
    if (need <= w->capacity) return true;
    size_t cap = w->capacity == 0U ? 128U : w->capacity;
    while (cap < need) {
        if (cap > SIZE_MAX / 2U) { cap = need; break; }
        cap *= 2U;
    }
    uint8_t *p = (uint8_t *)realloc(w->bytes, cap);
    if (p == NULL) return false;
    w->bytes = p; w->capacity = cap; return true;
}
static bool put_bytes(Writer *w, const void *bytes, size_t n) {
    if (!writer_reserve(w, n)) return false;
    if (n != 0U) memcpy(w->bytes + w->length, bytes, n);
    w->length += n; return true;
}
static bool put_u8(Writer *w, uint8_t v) { return put_bytes(w, &v, 1U); }
static bool put_u32(Writer *w, uint32_t v) {
    uint8_t b[4] = {(uint8_t)v,(uint8_t)(v>>8),(uint8_t)(v>>16),(uint8_t)(v>>24)};
    return put_bytes(w,b,sizeof b);
}
static bool put_u64(Writer *w, uint64_t v) {
    uint8_t b[8];
    for (size_t i=0;i<8U;i++) b[i]=(uint8_t)(v>>(i*8U));
    return put_bytes(w,b,sizeof b);
}
static bool get_bytes(Reader *r, void *out, size_t n) {
    if (n > r->length - r->offset) return false;
    if (n != 0U) memcpy(out,r->bytes+r->offset,n);
    r->offset += n; return true;
}
static bool get_u8(Reader *r,uint8_t *v) { return get_bytes(r,v,1U); }
static bool get_u32(Reader *r,uint32_t *v) {
    uint8_t b[4]; if(!get_bytes(r,b,4U)) return false;
    *v=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
    return true;
}
static bool get_u64(Reader *r,uint64_t *v) {
    uint8_t b[8]; if(!get_bytes(r,b,8U)) return false;
    *v=0U; for(size_t i=0;i<8U;i++) *v|=(uint64_t)b[i]<<(i*8U);
    return true;
}
static bool supported_double(void) {
    return sizeof(double)==8U && DBL_MANT_DIG==53 && DBL_MAX_EXP==1024;
}
static bool program_sizes_valid(const SokBytecodeProgram *p) {
    if (p->constant_count>UINT32_MAX || p->instruction_count>UINT32_MAX ||
        p->prototype_count>UINT32_MAX || p->source_map_count>UINT32_MAX) return false;
    for(size_t i=0;i<p->constant_count;i++)
        if(p->constants[i].type==SOK_BC_STRING && p->constants[i].as.string.length>=UINT32_MAX) return false;
    for(size_t i=0;i<p->prototype_count;i++)
        if(p->prototypes[i].parameter_count>UINT32_MAX ||
           p->prototypes[i].start>UINT32_MAX || p->prototypes[i].end>UINT32_MAX) return false;
    for(size_t i=0;i<p->source_map_count;i++)
        if(p->source_map[i].source_line!=NULL && p->source_map[i].source_line_length>=UINT32_MAX) return false;
    return true;
}
SokBytecodeCodecResult sok_bytecode_encode(const SokBytecodeProgram *p,uint8_t **out,size_t *out_len) {
    if(out==NULL || out_len==NULL || p==NULL) return codec_result(SOK_BC_CODEC_INVALID_ARGUMENT,0U);
    *out=NULL; *out_len=0U;
    SokBytecodeValidationResult valid=sok_bytecode_validate(p);
    if(valid.code!=SOK_BC_VALID) return codec_result(SOK_BC_CODEC_INVALID_PROGRAM,valid.instruction_offset);
    if(!program_sizes_valid(p)) return codec_result(SOK_BC_CODEC_LIMIT_EXCEEDED,0U);
    if(!supported_double()) return codec_result(SOK_BC_CODEC_INVALID_FORMAT,0U);
    Writer w={0};
    bool ok=put_bytes(&w,sok_bc_magic,sizeof sok_bc_magic) &&
        put_u32(&w,p->version) && put_u32(&w,(uint32_t)p->constant_count) &&
        put_u32(&w,(uint32_t)p->instruction_count) && put_u32(&w,(uint32_t)p->prototype_count) &&
        put_u32(&w,(uint32_t)p->source_map_count);
    for(size_t i=0;ok && i<p->constant_count;i++) {
        const SokBytecodeConstant *c=&p->constants[i];
        ok=put_u8(&w,(uint8_t)c->type);
        if(!ok) break;
        if(c->type==SOK_BC_BOOL) ok=put_u8(&w,c->as.boolean?1U:0U);
        else if(c->type==SOK_BC_NUMBER) { uint64_t bits; memcpy(&bits,&c->as.number,8U); ok=put_u64(&w,bits) && put_u8(&w,c->number_is_float?1U:0U); }
        else if(c->type==SOK_BC_STRING) ok=put_u32(&w,(uint32_t)c->as.string.length) &&
            put_bytes(&w,c->as.string.bytes,c->as.string.length);
    }
    for(size_t i=0;ok && i<p->instruction_count;i++) {
        const SokBytecodeInstruction *in=&p->instructions[i];
        ok=put_u32(&w,(uint32_t)in->opcode)&&put_u32(&w,in->a)&&put_u32(&w,in->b);
    }
    for(size_t i=0;ok && i<p->prototype_count;i++) {
        const SokBytecodePrototype *pr=&p->prototypes[i];
        ok=put_u32(&w,pr->name_constant)&&put_u32(&w,(uint32_t)pr->parameter_count)&&
           put_u32(&w,(uint32_t)pr->start)&&put_u32(&w,(uint32_t)pr->end);
        for(size_t j=0;ok && j<pr->parameter_count;j++) ok=put_u32(&w,pr->parameter_constants[j]);
    }
    for(size_t i=0;ok && i<p->source_map_count;i++) {
        const SokBytecodeSourceLocation *loc=&p->source_map[i];
        uint32_t n=loc->source_line==NULL?SOK_BC_NULL_SOURCE:(uint32_t)loc->source_line_length;
        ok=put_u32(&w,loc->line)&&put_u32(&w,loc->column)&&put_u32(&w,n);
        if(ok && loc->source_line!=NULL) ok=put_bytes(&w,loc->source_line,loc->source_line_length);
    }
    if(!ok) { free(w.bytes); return codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,w.length); }
    *out=w.bytes; *out_len=w.length; return codec_result(SOK_BC_CODEC_OK,w.length);
}
static void decoded_free(SokBytecodeProgram *p) {
    SokBytecodeConstant *cs=(SokBytecodeConstant *)p->constants;
    SokBytecodePrototype *ps=(SokBytecodePrototype *)p->prototypes;
    SokBytecodeSourceLocation *ss=(SokBytecodeSourceLocation *)p->source_map;
    for(size_t i=0;i<p->constant_count;i++) if(cs && cs[i].type==SOK_BC_STRING) free((void *)cs[i].as.string.bytes);
    for(size_t i=0;i<p->prototype_count;i++) if(ps) free((void *)ps[i].parameter_constants);
    for(size_t i=0;i<p->source_map_count;i++) if(ss) free((void *)ss[i].source_line);
    free(cs); free((void *)p->instructions); free(ps); free(ss);
}
SokBytecodeImage *sok_bytecode_decode(const uint8_t *bytes,size_t length,SokBytecodeCodecResult *out_result) {
    SokBytecodeCodecResult result=codec_result(SOK_BC_CODEC_INVALID_ARGUMENT,0U);
    Reader r={bytes,length,0U}; SokBytecodeProgram p={0}; SokBytecodeImage *image=NULL;
    if(bytes==NULL || out_result==NULL) { if(out_result) *out_result=result; return NULL; }
    if(length>SOK_BYTE_BUFFER_MAX_SIZE) {
        result=codec_result(SOK_BC_CODEC_LIMIT_EXCEEDED,0U);
        goto done;
    }
    uint8_t magic[8]; uint32_t version,nc,ni,np,ns;
    if(length<SOK_BC_HEADER_SIZE) { result=codec_result(SOK_BC_CODEC_TRUNCATED,length); goto done; }
    if(!get_bytes(&r,magic,8U) || memcmp(magic,sok_bc_magic,8U)!=0) { result=codec_result(SOK_BC_CODEC_INVALID_FORMAT,0U); goto done; }
    if(!get_u32(&r,&version)||!get_u32(&r,&nc)||!get_u32(&r,&ni)||!get_u32(&r,&np)||!get_u32(&r,&ns)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto done; }
    if(version!=SOK_BYTECODE_FORMAT_VERSION) { result=codec_result(SOK_BC_CODEC_UNSUPPORTED_VERSION,8U); goto done; }
    uint64_t minimum = (uint64_t)nc + (uint64_t)ni * 12U +
        (uint64_t)np * 16U + (uint64_t)ns * 12U;
    if(ni==0U || minimum > (uint64_t)(length-r.offset) ||
       (uint64_t)nc+ni+np+ns>SIZE_MAX/sizeof(size_t)) {
        result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto done;
    }
    p.version=version; p.constant_count=nc; p.instruction_count=ni; p.prototype_count=np; p.source_map_count=ns;
    SokBytecodeConstant *constants=(SokBytecodeConstant *)calloc(nc?nc:1U,sizeof(SokBytecodeConstant));
    SokBytecodeInstruction *instructions=(SokBytecodeInstruction *)calloc(ni,sizeof(SokBytecodeInstruction));
    SokBytecodePrototype *prototypes=(SokBytecodePrototype *)calloc(np?np:1U,sizeof(SokBytecodePrototype));
    SokBytecodeSourceLocation *source_map=(SokBytecodeSourceLocation *)calloc(ns?ns:1U,sizeof(SokBytecodeSourceLocation));
    p.constants=constants; p.instructions=instructions; p.prototypes=prototypes; p.source_map=source_map;
    if(!constants||!instructions||!prototypes||!source_map) { result=codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,r.offset); goto cleanup; }
    if(!supported_double()) { result=codec_result(SOK_BC_CODEC_INVALID_FORMAT,r.offset); goto cleanup; }
    for(size_t i=0;i<nc;i++) {
        uint8_t type;
        if(!get_u8(&r,&type)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
        constants[i].type=(SokBytecodeConstantType)type;
        if(type==SOK_BC_BOOL) {
            uint8_t b; if(!get_u8(&r,&b)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            if(b>1U) { result=codec_result(SOK_BC_CODEC_INVALID_FORMAT,r.offset-1U); goto cleanup; }
            constants[i].as.boolean=b!=0U;
        } else if(type==SOK_BC_NUMBER) {
            uint64_t bits; if(!get_u64(&r,&bits)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            memcpy(&constants[i].as.number,&bits,8U);
            uint8_t number_is_float;
            if(!get_u8(&r,&number_is_float)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            if(number_is_float>1U) { result=codec_result(SOK_BC_CODEC_INVALID_FORMAT,r.offset-1U); goto cleanup; }
            constants[i].number_is_float=number_is_float!=0U;
        } else if(type==SOK_BC_STRING) {
            uint32_t n; if(!get_u32(&r,&n)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            if(n>r.length-r.offset) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            char *s=(char *)malloc((size_t)n+1U); if(!s) { result=codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,r.offset); goto cleanup; }
            if(!get_bytes(&r,s,n)) { free(s); result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            s[n]='\0'; constants[i].as.string.bytes=s; constants[i].as.string.length=n;
        } else if(type!=SOK_BC_NULL) { result=codec_result(SOK_BC_CODEC_INVALID_FORMAT,r.offset-1U); goto cleanup; }
    }
    for(size_t i=0;i<ni;i++) {
        uint32_t op,a,b;
        if(!get_u32(&r,&op)||!get_u32(&r,&a)||!get_u32(&r,&b)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
        instructions[i].opcode=(SokBytecodeOpcode)op; instructions[i].a=a; instructions[i].b=b;
    }
    for(size_t i=0;i<np;i++) {
        uint32_t name,count,start,end;
        if(!get_u32(&r,&name)||!get_u32(&r,&count)||!get_u32(&r,&start)||!get_u32(&r,&end)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
        prototypes[i].name_constant=name; prototypes[i].parameter_count=count;
        prototypes[i].start=start; prototypes[i].end=end;
        if(count> (r.length-r.offset)/4U) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
        uint32_t *params=count?(uint32_t *)malloc((size_t)count*sizeof(uint32_t)):NULL;
        if(count && !params) { result=codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,r.offset); goto cleanup; }
        prototypes[i].parameter_constants=params;
        for(size_t j=0;j<count;j++) if(!get_u32(&r,&params[j])) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
    }
    for(size_t i=0;i<ns;i++) {
        uint32_t line,column,n;
        if(!get_u32(&r,&line)||!get_u32(&r,&column)||!get_u32(&r,&n)) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
        source_map[i].line=line; source_map[i].column=column;
        if(n!=SOK_BC_NULL_SOURCE) {
            if(n>r.length-r.offset) { result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            char *s=(char *)malloc((size_t)n+1U); if(!s) { result=codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,r.offset); goto cleanup; }
            if(!get_bytes(&r,s,n)) { free(s); result=codec_result(SOK_BC_CODEC_TRUNCATED,r.offset); goto cleanup; }
            s[n]='\0'; source_map[i].source_line=s; source_map[i].source_line_length=n;
        }
    }
    if(r.offset!=r.length) { result=codec_result(SOK_BC_CODEC_TRAILING_DATA,r.offset); goto cleanup; }
    SokBytecodeValidationResult validation=sok_bytecode_validate(&p);
    if(validation.code==SOK_BC_VALIDATION_OUT_OF_MEMORY) {
        result=codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,r.offset); goto cleanup;
    }
    if(validation.code!=SOK_BC_VALID) {
        result=codec_result(SOK_BC_CODEC_INVALID_PROGRAM,r.offset); goto cleanup;
    }
    image=sok_bytecode_image_new(&p);
    if(!image) { result=codec_result(SOK_BC_CODEC_OUT_OF_MEMORY,r.offset); goto cleanup; }
    result=codec_result(SOK_BC_CODEC_OK,r.offset);
cleanup:
    decoded_free(&p);
done:
    *out_result=result; return image;
}
