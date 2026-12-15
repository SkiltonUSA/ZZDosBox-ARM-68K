#include <assert.h>
#include <strings.h>
#include "../../../amiga/dosbox/launcher/model.h"
#include "../../../amiga/dosbox/launcher/storage_map.h"
#include "../../../amiga/dosbox/launcher/paths.h"
static struct dl_library original,changed,loaded;
int main(int argc,char **argv){
 char path[512],key[48],line[1024];
 assert(dl_relocate_conf_line(line,sizeof line," path = Work:ZZDosBox/PC/Windows311  \r\n","Work:ZZDosBox")==1);
 assert(!strcmp(line," path = Work:ZZDosBox/Applications/Windows311  \r\n"));
 assert(!dl_relocate_conf_line(line,sizeof line,"# path=Work:ZZDosBox/PC/Windows311\n","Work:ZZDosBox"));
 assert(!strcmp(line,"# path=Work:ZZDosBox/PC/Windows311\n"));
 assert(dl_relocate_conf_line(line,8,"path=Work:ZZDosBox/PC/Windows311\n","Work:ZZDosBox")==-1);
 assert(!strcmp(dl_folder("Launcher.cfg"),"Config"));
 assert(!strcmp(dl_folder("dosbox.conf.bak"),"Config"));
 assert(!strcmp(dl_folder("LastRun.log"),"Logs"));
 assert(!strcmp(dl_folder("Launch.session"),"Cache"));
 assert(!strcmp(dl_folder("ZZDosBox-Expanded"),"Runtime"));
 assert(!strcmp(dl_folder("Disks/DOS622.IMG"),""));
 strcpy(path,"Work:ZZDosBox/Shell/Games/KEEN6");
 assert(dl_relocate(path,sizeof path,"Work:ZZDosBox")==1);
 assert(!strcmp(path,"Work:ZZDosBox/Games/Library/KEEN6"));
 strcpy(path,"Work:ZZDosBox/PC/GamesOther/GAME");assert(!dl_relocate(path,sizeof path,"Work:ZZDosBox"));
 strcpy(path,"Other:Games/KEEN6");assert(!dl_relocate(path,sizeof path,"Work:ZZDosBox"));
 strcpy(path,"Work:ZZDosBox/PC/Applications");assert(dl_relocate(path,8,"Work:ZZDosBox")==-1);
 assert(!strcmp(path,"Work:ZZDosBox/PC/Applications"));
 if(argc==4){
  assert(dl_library_read(argv[1],&original));assert(dl_library_read(argv[1],&changed));
  for(unsigned i=0;i<changed.count;i++){
   struct dl_profile *p=&changed.p[i];char *fields[]={p->drive,p->auto_file,p->config_file,p->cd_path};
   for(unsigned j=0;j<4;j++)assert(dl_relocate(fields[j],DL_PATH,argv[2])>=0);
   dl_snapshot_key(p,key);assert(strlen(key)==20);
  }
  assert(dl_library_write(argv[3],&changed));assert(dl_library_read(argv[3],&loaded));
  snprintf(path,sizeof path,"%s.check",argv[3]);assert(dl_library_write(path,&loaded));
  FILE *a=fopen(argv[3],"rb"),*b=fopen(path,"rb");int c;assert(a&&b);
  do{c=fgetc(a);assert(c==fgetc(b));}while(c!=EOF);fclose(a);fclose(b);remove(path);
  printf("PASS: %u profiles, settings and startup scripts round-trip\n",loaded.count);
 }
 puts("PASS: file roles, bounded path migration, unrelated paths preserved");return 0;
}
