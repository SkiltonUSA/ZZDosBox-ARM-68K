/* GPL-3.0-or-later. Readable documents beside the application icon. */
#include <proto/exec.h>
#include <proto/icon.h>
#include <proto/dos.h>
#include <workbench/workbench.h>
#include <string.h>
struct Library *IconBase;
int main(int argc,char **argv){
 if(argc!=2)return 20;IconBase=OpenLibrary("icon.library",39);if(!IconBase)return 20;
 const char *names[]={"readme.txt","licence.txt"};int ok=1;
 for(unsigned i=0;i<2;i++){char path[512];strcpy(path,argv[1]);
  if(!AddPart(path,(STRPTR)names[i],sizeof path)){ok=0;break;}
  struct DiskObject *d=GetDefDiskObject(WBPROJECT);if(!d){ok=0;break;}
  STRPTR old=d->do_DefaultTool;d->do_DefaultTool=(STRPTR)"SYS:Utilities/MultiView";
  d->do_StackSize=32768;ok=PutDiskObject(path,d)&&ok;d->do_DefaultTool=old;FreeDiskObject(d);
 }CloseLibrary(IconBase);return ok?0:20;
}
