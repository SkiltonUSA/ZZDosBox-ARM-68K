/* GPL-3.0-or-later. Home launches only standalone OS entries, never games. */
#ifndef DL_HOME_H
#define DL_HOME_H
#include "model.h"
#include "image_mount.h"

static int dl_home_prompt(const struct dl_profile *p,unsigned msdos,const char *drive){
 return p->category==DL_OS&&!p->program[0]&&p->system==msdos&&
        (msdos||!stricmp(p->drive,drive));
}

/* Reject long names before copying into the 13-byte session field. */
static int dl_home_filename(const char *name){
 char shortname[13];size_t n=strlen(name);
 if(n<5||n>=sizeof shortname)return 0;
 for(size_t i=0;i<=n;i++){
  char c=name[i];shortname[i]=c>='a'&&c<='z'?c-'a'+'A':c;
 }
 return dl_image_valid(shortname)&&!strcmp(shortname+n-4,".IMG");
}

/* The disk creator marks bootable partitions active. Data images use
 * embedded DOS. Other tools may use different boot conventions. */
static unsigned dl_home_mode(const unsigned char *mbr,unsigned choice){
 if(choice==1)return 2;
 if(choice==2)return 3;
 for(unsigned i=0;i<4;i++)if(mbr[446+i*16]==0x80)return 2;
 return 3;
}
#endif
