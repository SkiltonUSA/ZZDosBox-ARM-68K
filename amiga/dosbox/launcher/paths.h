/* GPL-3.0-or-later. Installed file roles; guest game files stay in their C: drawer. */
#ifndef DL_PATHS_H
#define DL_PATHS_H
#include <string.h>
static const char *dl_folder(const char *name){
 const char *ext=strrchr(name,'.');
 if(!strncmp(name,"Launcher.",9)||!strncmp(name,"dosbox.conf",11)||(ext&&(!strcmp(ext,".cfg")||!strcmp(ext,".conf")||!strcmp(ext,".ini"))))return "Config";
 if(ext&&!strcmp(ext,".log"))return "Logs";
 if(ext&&!strcmp(ext,".session"))return "Cache";
 if(!strncmp(name,"Disks",5)||!strncmp(name,"Snapshots",9)||!*name)return "";
 if(ext&&(!strcmp(ext,".guide")||!strcmp(ext,".md")||!strcmp(ext,".txt")))return "Docs";
 return "Runtime";
}
#endif
