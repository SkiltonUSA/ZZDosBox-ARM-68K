/* Host regression tests for the launcher. Use synthetic disk headers only. */
#include <assert.h>
#include <strings.h>
#define stricmp strcasecmp
#include "../../../amiga/dosbox/launcher/home.h"

int main(void){
 struct dl_profile p;
 dl_profile_default(&p);
 p.category=DL_OS;
 strcpy(p.drive,"Work:ZZDosBox/Drives/C");
 assert(dl_home_prompt(&p,0,"WORK:ZZDosBox/Drives/C"));
 assert(!dl_home_prompt(&p,0,"Work:Other"));
 strcpy(p.program,"GAME.EXE");
 assert(!dl_home_prompt(&p,0,p.drive));
 p.system=1;
 assert(!dl_home_prompt(&p,1,NULL));
 p.program[0]=0;
 assert(dl_home_prompt(&p,1,NULL));
 p.system=2;
 assert(!dl_home_prompt(&p,1,NULL));
 p.system=0;p.category=DL_GAMES;
 assert(!dl_home_prompt(&p,0,p.drive));

 assert(dl_home_filename("games.img")&&dl_home_filename("MY_DISK1.IMG"));
 assert(!dl_home_filename("Long name.img")&&!dl_home_filename("123456789.IMG"));
 assert(!dl_home_filename("bad.vhd")&&!dl_home_filename(".IMG"));
 unsigned char sector[512]={0},readback[512];
 sector[510]=0x55;sector[511]=0xaa;
 sector[450]=6;sector[454]=32;sector[458]=0xe0;sector[459]=0xff;
 assert(di_raw_fat_image(sector,33554432));
 assert(dl_home_mode(sector,0)==3&&dl_home_mode(sector,1)==2);
 sector[446]=0x80;
 assert(dl_home_mode(sector,0)==2&&dl_home_mode(sector,2)==3);
 FILE *f=fopen("test.img","wb");assert(f);
 assert(fwrite(sector,1,sizeof sector,f)==sizeof sector);
 assert(fclose(f)==0);
 assert(!di_read_fat_image("test.img",readback));
 f=fopen("test.img","r+b");assert(f);
 assert(!fseek(f,33554431,SEEK_SET)&&fputc(0,f)==0&&fclose(f)==0);
 assert(di_read_fat_image("test.img",readback)&&!memcmp(sector,readback,sizeof sector));
 assert(!remove("test.img"));
 puts("PASS: Home profile isolation, short filenames, FAT image and boot mode");
 return 0;
}
