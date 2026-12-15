/* GPL-2.0-or-later. Initial paged JIT subset: register-only integer operations.
 * No memory operands, stack operations, branches, mode changes or x87 helpers.
 * The release baseline uses one instruction. The experimental group counter
 * accepts only complete instructions inside caller-validated page/segment RAM. */
#pragma once
#include <stdint.h>
static inline unsigned pc_paged_register_length(unsigned opcode,unsigned modrm,int big){
 unsigned word=big?4:2;
 if((opcode>=0x40&&opcode<=0x4f)||(opcode>=0x90&&opcode<=0x97))return 1;
 if(opcode>=0xb0&&opcode<=0xb7)return 2;
 if(opcode>=0xb8&&opcode<=0xbf)return 1+word;
 if(opcode<=0x3d&&(opcode&7)==4)return 2;
 if(opcode<=0x3d&&(opcode&7)==5)return 1+word;
 if((modrm&0xc0)!=0xc0)return 0;
 if((opcode<=0x3b&&(opcode&7)<=3)||(opcode>=0x88&&opcode<=0x8b)||opcode==0x84||opcode==0x85||opcode==0x86||opcode==0x87)return 2;
 if(opcode==0x80||opcode==0x83)return 3;
 if(opcode==0x81)return 2+word;
 if(opcode==0xc0||opcode==0xc1)return 3;
 if(opcode>=0xd0&&opcode<=0xd3)return 2;
 return 0;
}

/* Only the experimental grouped path decodes extended opcodes. The release
 * length check sees just two bytes, insufficient for an 0F ModR/M. */
static inline unsigned pc_paged_group_length(const uint8_t *code,
 unsigned remaining,int big){
 if(!remaining)return 0;
 unsigned op=code[0],mr=remaining>1?code[1]:0;
 if(op==0x0f){
  if(remaining<3||(code[2]&0xc0)!=0xc0)return 0;
  switch(mr){
   case 0xaf: /* IMUL */
   case 0xb6: case 0xbe: /* MOVZX/MOVSX byte */
    return 3;
   case 0xb7: case 0xbf: /* word to dword */
   case 0xa5: case 0xad: /* SHLD/SHRD by CL */
    return big?3:0;
   case 0xa4: case 0xac: /* SHLD/SHRD by immediate */
    return big?4:0;
   default:return 0;
  }
 }
 if(op==0x98||op==0x99)return 1; /* CBW/CWDE and CWD/CDQ */
 if(op==0xa8||op==0xa9)return op==0xa8?2:(big?5:3); /* TEST accumulator */
 if((op==0x69||op==0x6b)&&(mr&0xc0)==0xc0)
  return op==0x6b?3:(big?6:4); /* IMUL reg,reg,imm */
 return pc_paged_register_length(op,mr,big);
}

/* The caller validates the page permissions and supplies only contiguous RAM
 * within the current code page/segment. Never inspect a following page, even
 * to classify an instruction which would subsequently fall back. */
static inline unsigned pc_paged_register_count(const uint8_t *code,
 unsigned available,int big,unsigned maximum){
 unsigned count=0,offset=0;
 while(count<maximum&&offset<available){
  unsigned remaining=available-offset;
  unsigned length=pc_paged_group_length(code+offset,remaining,big);
  if(!length||length>remaining)break;
  offset+=length;count++;
 }
 return count;
}

/* A cached block is indexed by physical page and offset. Never shorten its
 * classification for a smaller event budget or a different CS alias and then
 * dispatch an older, longer translation. Use the interpreter for that slice. */
static inline unsigned pc_paged_dispatch_count(const uint8_t *code,
 unsigned page_left,int big,unsigned ip,int cycles){
 if(cycles<=0)return 0;
 if(!big && 65536u-(ip&65535u)<page_left)return 0;
 unsigned count=pc_paged_register_count(code,page_left,big,32);
 return count<=(unsigned)cycles?count:0;
}
