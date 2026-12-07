#ifndef QOL_PERSIST_FIELDS_H
#define QOL_PERSIST_FIELDS_H
#include "../cheat_persistence/persistence.h"
/* Flat integer properties: prefix + record index + field index. No addresses. */
static void pf_key(char *key, char domain, uint32_t row, uint32_t field) {
    key[0]='Q'; key[1]=domain; key[2]='_';
    for (uint32_t i=0;i<6;++i) { key[3+i]="0123456789ABCDEF"[(row >> (20-i*4))&15]; }
    key[9]='_'; key[10]="0123456789ABCDEF"[(field>>4)&15]; key[11]="0123456789ABCDEF"[field&15]; key[12]=0;
}
static void pf_save(void *root,char domain,uint32_t row,uint32_t field,uint32_t value) {
    char key[13];pf_key(key,domain,row,field);QolSaveInt(root,key,(int32_t)value);
}
static uint32_t pf_load(void *root,char domain,uint32_t row,uint32_t field,uint32_t fallback) {
    char key[13];pf_key(key,domain,row,field);return (uint32_t)QolLoadInt(root,key,(int32_t)fallback);
}
static void pf_save64(void *root,char domain,uint32_t row,uint32_t field,uint64_t value) {
    pf_save(root,domain,row,field,(uint32_t)value);pf_save(root,domain,row,field+1,(uint32_t)(value>>32));
}
static uint64_t pf_load64(void *root,char domain,uint32_t row,uint32_t field,uint64_t fallback) {
    return pf_load(root,domain,row,field,(uint32_t)fallback)|((uint64_t)pf_load(root,domain,row,field+1,(uint32_t)(fallback>>32))<<32);
}
static void pf_saved(void *root,char domain,uint32_t row,uint32_t field,double value) {
    union {double d;uint64_t u;} v={.d=value};pf_save64(root,domain,row,field,v.u);
}
static double pf_loadd(void *root,char domain,uint32_t row,uint32_t field) {
    union {double d;uint64_t u;} v={.u=pf_load64(root,domain,row,field,0)};return v.d;
}
#endif
