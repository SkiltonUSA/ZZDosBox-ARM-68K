/* GPL-3.0-or-later. Ordered legacy-to-organised path mappings. */
#ifndef DL_STORAGE_MAP_H
#define DL_STORAGE_MAP_H
struct dl_move {const char *old,*new;};
static const struct dl_move dl_media_moves[]={
 {"Shell/Games","Games/Library"},{"Shell/CDrive","Drives/ShellC"},
 {"PC/Games","Games/Demos"},{"PC/CDrive","Drives/CDrive"},
 {"PC/Applications","Applications/DiskImages"},{"PC/Windows311","Applications/Windows311"},
 {"PC/Disks","Disks"},{"PC/Snapshots","Snapshots"},{"PC/Network","Runtime/Network"}
};
/* Match whole drawer names, never unrelated names with the same prefix. */
static int dl_relocate(char *value,size_t cap,const char *root){
 char old[512],replacement[512];size_t n;
 for(unsigned i=0;i<sizeof(dl_media_moves)/sizeof(*dl_media_moves);i++){
  snprintf(old,sizeof old,"%s%s%s",root,root[strlen(root)-1]==':'?"":"/",dl_media_moves[i].old);n=strlen(old);
  if(!strncasecmp(value,old,n)&&(!value[n]||value[n]=='/')){
   int len=snprintf(replacement,sizeof replacement,"%s%s%s%s",root,root[strlen(root)-1]==':'?"":"/",dl_media_moves[i].new,value+n);
   if(len<0||(size_t)len>=cap||(size_t)len>=sizeof replacement)return -1;
   strcpy(value,replacement);return 1;
  }
 }
 return 0;
}
/* Rewrite host-path overrides while retaining comments and unrelated settings. */
static int dl_relocate_conf_line(char *out,size_t cap,const char *line,const char *root){
 const char *start=line,*eq,*value,*end;char key[32],path[512];size_t n;int changed;
 while(*start==' '||*start=='\t')start++;
 eq=strchr(start,'=');
 if(*start=='#'||*start==';'||!eq)goto unchanged;
 end=eq;while(end>start&&(end[-1]==' '||end[-1]=='\t'))end--;n=end-start;
 if(n>=sizeof key)goto unchanged;memcpy(key,start,n);key[n]=0;
 if(strcasecmp(key,"autoexec_file")&&strcasecmp(key,"configsys_file")&&strcasecmp(key,"path"))goto unchanged;
 value=eq+1;while(*value==' '||*value=='\t')value++;
 end=value+strlen(value);while(end>value&&(end[-1]=='\r'||end[-1]=='\n'||end[-1]==' '||end[-1]=='\t'))end--;
 n=end-value;if(n>=sizeof path)return -1;memcpy(path,value,n);path[n]=0;
 changed=dl_relocate(path,sizeof path,root);if(changed<0)return -1;if(!changed)goto unchanged;
 int len=snprintf(out,cap,"%.*s%s%s",(int)(value-line),line,path,end);
 return len<0||(size_t)len>=cap?-1:1;
unchanged:
 if(strlen(line)>=cap)return -1;strcpy(out,line);return 0;
}
static void dl_snapshot_key(const struct dl_profile *p,char *out){
 const char *parts[]={p->drive,p->program,p->image};uint32_t a=2166136261u,b=5381u;
 for(unsigned i=0;i<3;i++){const unsigned char *s=(const unsigned char*)parts[i];unsigned c;
  do{c=*s++;if(c>='A'&&c<='Z')c+='a'-'A';a=(a^c)*16777619u;b=(b*33u)^c;}while(c);
 }
 a=(a^p->system)*16777619u;b=(b*33u)^p->system;
 snprintf(out,48,"%08lx%08lx.ppm",(unsigned long)a,(unsigned long)b);
}
#endif
