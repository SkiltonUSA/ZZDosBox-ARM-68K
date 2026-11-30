/* GPL-3.0-or-later. Reversible, same-volume upgrade to the organised layout.
 * Refuse collisions before renaming; never copy/delete a game's contents. */
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dosextens.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "../launcher/model.h"
#include "../launcher/paths.h"
#include "../launcher/storage_map.h"
struct move {char from[DL_PATH],to[DL_PATH];};
static struct move moves[256];static unsigned count,done;static int conf_changed;
static struct dl_library library,verify;
static int present(const char *p){BPTR l=Lock((STRPTR)p,ACCESS_READ);if(l)UnLock(l);return !!l;}
static int join(char *p,const char *base,const char *name){strcpy(p,base);return AddPart(p,(STRPTR)name,DL_PATH);}
static int parents(char *p){
 char *part=(char*)PathPart(p);BPTR l;int ok;
 if(part==p||*part!='/'||!part[1])return 1;
 *part=0;
 if(present(p))ok=1;
 else{ok=parents(p);l=ok?CreateDir(p):0;ok=!!l;if(l)UnLock(l);}
 *part='/';return ok;
}
static int plan(const char *base,const char *from,const char *to){
 struct move *m;if(count==256)return 0;m=&moves[count];
 if(!join(m->from,base,from)||!join(m->to,base,to))return 0;
 if(!present(m->from))return 1;
 for(unsigned i=0;i<count;i++){if(!stricmp(moves[i].from,m->from))return 1;if(!stricmp(moves[i].to,m->to)){printf("Two sources target %s. No files moved.\n",m->to);return 0;}}
 if(present(m->to)){printf("Conflict: %s already exists. No files moved.\n",m->to);return 0;}
 count++;return 1;
}
static int pc_files(const char *base){
 char pc[DL_PATH],from[DL_PATH],to[DL_PATH];struct FileInfoBlock fib;BPTR l;int ok=1;
 join(pc,base,"PC");l=Lock(pc,ACCESS_READ);if(!l)return 1;
 if(!Examine(l,&fib)){UnLock(l);return 0;}
 while(ExNext(l,&fib)){
  const char *name=(const char*)fib.fib_FileName,*folder;size_t len=strlen(name);
  if(fib.fib_DirEntryType>0)continue;
  if(!strnicmp(name,"Launcher.",9)||!stricmp(name,"ZZDosBox-Launcher")||(conf_changed&&!stricmp(name,"dosbox.conf")))folder="Backup/Layout-v1";
  else if(len>5&&!stricmp(name+len-5,".info"))folder="Backup/Layout-v1/Icons";
  else if(!strnicmp(name,"LICENSE",7))folder="Licenses";
  else if(!stricmp(name,"MakeLauncherIcon"))folder="PackageManager";
  else if(!stricmp(name,"Expanded.txt"))folder="Docs";
  else folder=dl_folder(name);
  snprintf(from,sizeof from,"PC/%s",name);snprintf(to,sizeof to,"%s/%s",folder,name);
  if(!plan(base,from,to)){ok=0;break;}
 }
 if(ok&&IoErr()!=ERROR_NO_MORE_ENTRIES)ok=0;UnLock(l);return ok;
}
static int profile_paths(const char *base){
 for(unsigned i=0;i<library.count;i++){
  struct dl_profile *p=&library.p[i];char *fields[]={p->drive,p->auto_file,p->config_file,p->cd_path};
  for(unsigned j=0;j<4;j++)if(dl_relocate(fields[j],DL_PATH,base)<0)return 0;
 }
 return 1;
}
static int snapshot_moves(const char *base,const struct dl_library *old){
 /* Plan against the old drawer; apply key changes before moving its parent. */
 for(unsigned i=0;i<library.count;i++){
  char a[48],b[48],from[96],to[96];dl_snapshot_key(&old->p[i],a);dl_snapshot_key(&library.p[i],b);
  if(!strcmp(a,b))continue;
  snprintf(from,sizeof from,"PC/Snapshots/%s",a);snprintf(to,sizeof to,"PC/Snapshots/%s",b);
  if(!plan(base,from,to))return 0;
 }
 return 1;
}
static int prepare_conf(const char *base,const char *tmp){
 char src[512],line[1024],out[1536];FILE *in,*dest=NULL;int ok=1;conf_changed=0;
 join(src,base,"PC/dosbox.conf");if(!present(src))return 1;
 in=fopen(src,"rb");if(!in)return 0;
 if(tmp){if(!parents((char*)tmp)){fclose(in);return 0;}dest=fopen(tmp,"wb");if(!dest){fclose(in);return 0;}}
 while(fgets(line,sizeof line,in)){
  int changed=dl_relocate_conf_line(out,sizeof out,line,base);if(changed<0||(dest&&fputs(out,dest)==EOF)){ok=0;break;}
  conf_changed|=changed;
 }
 if(ferror(in))ok=0;fclose(in);if(dest&&fclose(dest))ok=0;
 if(tmp&&(!ok||!conf_changed))DeleteFile((STRPTR)tmp);return ok;
}
int main(int argc,char **argv){
 char root[DL_PATH],cfg[DL_PATH],tmp[DL_PATH],newcfg[DL_PATH],marker[DL_PATH],conftmp[DL_PATH],confnew[DL_PATH];BPTR l;int have=0,rc=20,cfg_installed=0,conf_installed=0;
 const struct dl_move documents[]={
  {"ZZDosBox","Backup/Layout-v1/ZZDosBox"},{"ZZDosBox.info","Backup/Layout-v1/ZZDosBox.info"},
  {"README.md","Docs/README.md"},{"LICENSE","licence.txt"},
  {"Changelog.md","Docs/Changelog.md"},{"Clock-settings.md","Docs/Clock-settings.md"},
  {"Release-builds.json","Docs/Release-builds.json"},{"Release-notes.md","Docs/Release-notes.md"},
  {"ZZInstall","Backup/Layout-v1/ZZInstall"},{"PC.info","Backup/Layout-v1/PC.info"}
 };
 if(argc!=2&&argc!=3){puts("ZZOrganize destination [CHECK]");return 20;}
 if(FindPort("ZZDOS_LAUNCHER")||FindPort("Sixies.ARM.Debug.Owner")){puts("Close the emulator and launcher first.");return 10;}
 l=Lock(argv[1],ACCESS_READ);if(!l)return 20;int named=NameFromLock(l,root,sizeof root);UnLock(l);if(!named)return 20;
 join(marker,root,"Config/Layout-v2");if(present(marker)){puts("Organised layout already installed.");return 0;}
 join(cfg,root,"PC/Launcher.cfg");join(tmp,root,"Config/Launcher.new");join(newcfg,root,"Config/Launcher.cfg");
 join(conftmp,root,"Config/dosbox.new");join(confnew,root,"Config/dosbox.conf");
 if(!prepare_conf(root,NULL))return 20;
 if(conf_changed&&present(confnew)){puts("Configuration destination already exists.");return 10;}
 have=present(cfg);
 if(have){
  if(present(newcfg)||!dl_library_read(cfg,&library)){puts("Existing library conflicts or is invalid. No files moved.");return 10;}
  verify=library;if(!profile_paths(root)||!snapshot_moves(root,&verify))return 10;
 }
 for(unsigned i=0;i<sizeof dl_media_moves/sizeof *dl_media_moves;i++)if(!plan(root,dl_media_moves[i].old,dl_media_moves[i].new))return 10;
 if(!pc_files(root))return 10;
 for(unsigned i=0;i<sizeof documents/sizeof *documents;i++)if(!plan(root,documents[i].old,documents[i].new))return 10;
 for(unsigned i=0;i<count;i++)printf("%s -> %s\n",moves[i].from,moves[i].to);
 if(argc==3)return strcmp(argv[2],"CHECK")?20:0;
 if(!parents(tmp))return 20;
 if(!prepare_conf(root,conftmp))return 20;
 if(have&&(!dl_library_write(tmp,&library)||!dl_library_read(tmp,&verify))){DeleteFile(tmp);DeleteFile(conftmp);return 20;}
 for(done=0;done<count;done++)if(!parents(moves[done].to)||!Rename(moves[done].from,moves[done].to))goto rollback;
 if(have){if(!Rename(tmp,newcfg))goto rollback;cfg_installed=1;}
 if(conf_changed){if(!Rename(conftmp,confnew))goto rollback;conf_installed=1;}
 {FILE *f=fopen(marker,"w");if(!f){goto rollback;}int ok=fputs("2\n",f)>=0;if(fclose(f))ok=0;if(!ok){DeleteFile(marker);goto rollback;}}
 /* Delete only empty obsolete containers. Unrecognised user files stay intact. */
 join(cfg,root,"PC");DeleteFile(cfg);join(cfg,root,"Shell");DeleteFile(cfg);
 printf("Layout updated; %u profiles retained. Original library: Backup/Layout-v1/Launcher.cfg\n",library.count);return 0;
rollback:
 puts("Move failed; restoring previous paths.");
 if(conf_installed)Rename(confnew,conftmp);if(cfg_installed)Rename(newcfg,tmp);
 while(done){--done;if(!Rename(moves[done].to,moves[done].from))printf("RESTORE MANUALLY: %s -> %s\n",moves[done].to,moves[done].from);}
 DeleteFile(tmp);DeleteFile(conftmp);return rc;
}
