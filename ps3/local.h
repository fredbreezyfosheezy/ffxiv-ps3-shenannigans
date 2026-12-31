#pragma once
#include <string.h>
// The memory of the RSX is not cached. RPCS3 takes any write there. The console takes whole words on their own places
// only, and a write across two of them ends the program. Compilers and copy routines do not know that, so what goes
// there is made in main memory and copied by this. `to` is at least 8-byte aligned, as rsxMemalign gives it.
static void toLocal(void *to,const void *from,size_t bytes){
    auto *d=(volatile unsigned long long*)to;auto *s=(const unsigned char*)from;
    for(size_t n=bytes/8;n;n--,s+=8){unsigned long long v;memcpy(&v,s,8);*d++=v;}
    if(bytes&7){unsigned long long v=0;memcpy(&v,s,bytes&7);*(volatile unsigned*)d=(unsigned)(v>>32);if((bytes&7)>4)((volatile unsigned*)d)[1]=(unsigned)v;}
}
