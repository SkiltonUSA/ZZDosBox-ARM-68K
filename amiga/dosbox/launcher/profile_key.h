/* GPL-3.0-or-later. Stable key for profile-specific files. */
#ifndef DL_PROFILE_KEY_H
#define DL_PROFILE_KEY_H
static void dl_snapshot_key(const struct dl_profile *p,char *out){
 const char *parts[]={p->drive,p->program,p->image};uint32_t a=2166136261u,b=5381u;
 for(unsigned i=0;i<3;i++){const unsigned char *s=(const unsigned char*)parts[i];unsigned c;
  do{c=*s++;if(c>='A'&&c<='Z')c+='a'-'A';a=(a^c)*16777619u;b=(b*33u)^c;}while(c);
 }
 a=(a^p->system)*16777619u;b=(b*33u)^p->system;
 snprintf(out,48,"%08lx%08lx.ppm",(unsigned long)a,(unsigned long)b);
}
#endif
