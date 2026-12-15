/* GPL-2.0-or-later. Register-run bounds, not a speculative x86 decoder. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "../../../amiga/dosbox/pc/paged_plan.h"
int main(void){
 const uint8_t run[]={0xb8,1,0,0,0,0x40,0x31,0xdb,0x83,0xc3,7,0x89,0x18};
 assert(pc_paged_register_count(run,sizeof run,1,32)==4);
 assert(pc_paged_register_count(run,sizeof run,1,2)==2);
 assert(pc_paged_dispatch_count(run,sizeof run,1,0,4)==4);
 assert(!pc_paged_dispatch_count(run,sizeof run,1,0,3));
 assert(!pc_paged_dispatch_count(run,sizeof run,1,0,-1));
 assert(!pc_paged_dispatch_count(run,sizeof run,1,0,0));
 assert(!pc_paged_dispatch_count(run,sizeof run,0,0xfffd,32));
 assert(pc_paged_dispatch_count(run,3,0,0xfffd,1)==1);
 assert(pc_paged_register_count(run,4,1,32)==0);
 assert(pc_paged_register_count(run,5,1,32)==1);
 const uint8_t prefix[]={0x66,0xb8,1,0,0x90};
 assert(pc_paged_register_count(prefix,sizeof prefix,1,32)==0);
 const uint8_t small[]={0xb8,1,0,0x40,0xc3};
 assert(pc_paged_register_count(small,sizeof small,0,32)==2);
 const uint8_t boundary[]={0x90,0xb8,0};
 assert(pc_paged_register_count(boundary,sizeof boundary,1,32)==1);
 assert(pc_paged_register_count(boundary,0,1,32)==0);
 const uint8_t mixed[]={0x98,0x99,0x0f,0xb6,0xc0,0x6b,0xc0,7,
  0x0f,0xaf,0xd0,0x0f,0xac,0xd0,8,0xa9,1,2,3,4,0x0f,0xb6,0x00};
 assert(pc_paged_register_count(mixed,sizeof mixed,1,32)==7);
 assert(pc_paged_register_count(mixed,14,1,32)==5);
 assert(pc_paged_register_count(mixed,19,1,32)==6);
 const uint8_t imul[]={0x69,0xc0,1,0,0,0};
 assert(pc_paged_register_count(imul,4,1,32)==0);
 assert(pc_paged_register_count(imul,4,0,32)==1);
 assert(pc_paged_register_count(imul,6,1,32)==1);
 const uint8_t word[]={0x0f,0xbf,0xc0};
 assert(pc_paged_register_count(word,sizeof word,1,32)==1);
 assert(pc_paged_register_count(word,sizeof word,0,32)==0);
 const uint8_t unsupported[]={0x0f,0x20,0xc0}; /* MOV CR0 */
 assert(!pc_paged_register_count(unsupported,sizeof unsupported,1,32));
 for(unsigned op=0;op<256;op++){
  for(unsigned mr=0;mr<192;mr++){
   const uint8_t mem[]={0x0f,op,mr,0};
   assert(!pc_paged_register_count(mem,sizeof mem,1,32));
  }
 }
 long page=sysconf(_SC_PAGESIZE);
 uint8_t *p=mmap(0,page*2,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON,-1,0);
 assert(p!=MAP_FAILED);assert(mprotect(p+page,page,PROT_NONE)==0);
 /* A rejected slice must not even fetch a byte for classification. */
 assert(!pc_paged_dispatch_count(p+page,4096,1,0,0));
 assert(!pc_paged_dispatch_count(p+page,4096,0,0xffff,32));
 memset(p,0x90,page);
 assert(pc_paged_dispatch_count(p,4096,1,0,32)==32);
 assert(!pc_paged_dispatch_count(p,4096,1,0,31));
 assert(pc_paged_register_count(p+page-1,1,1,32)==1);
 p[page-1]=0x31;assert(pc_paged_register_count(p+page-1,1,1,32)==0);
 p[page-1]=0xb8;assert(pc_paged_register_count(p+page-1,1,1,32)==0);
 assert(pc_paged_register_count(p,page,1,32)==32);
 p[page-1]=0x0f;assert(!pc_paged_register_count(p+page-1,1,1,32));
 p[page-2]=0x0f;p[page-1]=0xb6;assert(!pc_paged_register_count(p+page-2,2,1,32));
 p[page-3]=0x0f;p[page-2]=0xac;p[page-1]=0xc1;
 assert(!pc_paged_register_count(p+page-3,3,1,32));
 assert(munmap(p,page*2)==0);
 puts("PASS paged register blocks: event and segment limits, truncation, memory/prefix stop and inaccessible next page");
}
