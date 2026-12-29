/* GPL-3.0-or-later. Workbench browsing of installed raw PC disk images. */
#include <workbench/workbench.h>
#include "startup.h"
#include <dos/dosextens.h>
static Object *disk_choice,*disk_path,*disk_browse,*disk_open,*disk_mount,*disk_eject,*disk_files;
static Object *disk_size,*disk_create,*disk_os;
static const char *disk_os_all[]={"DOSBox DOS 5","MS-DOS 6.22 (installed)",NULL};
static const char *disk_os_builtin[]={"DOSBox DOS 5",NULL};
static const char *disk_sizes[]={"32 MB","64 MB","128 MB","256 MB",NULL};
static char (*disk_paths)[DL_PATH],(*disk_labels)[64];
static const char **disk_names;static unsigned disk_count;
static int disk_choices_init(void){unsigned i,j,n=1;char file[DL_PATH];
 for(i=0;i<library.count;i++)if(library.p[i].system>=2)n++;
 char (*paths)[DL_PATH]=calloc(n,sizeof(*paths)),(*labels)[64]=calloc(n,sizeof(*labels));
 const char **names=calloc(n+2,sizeof(*names));
 if(!paths||!labels||!names){free(paths);free(labels);free(names);return 0;}
 disk_count=1;path(paths[0],"Disks/DOS622.IMG");strcpy(labels[0],"MS-DOS 6.22");names[0]=labels[0];
 for(i=0;i<library.count;i++){struct dl_profile*p=&library.p[i];if(p->system<2||!dl_join(file,sizeof(file),p->drive,p->image))continue;
  for(j=0;j<disk_count;j++)if(!strcmp(file,paths[j]))break;if(j<disk_count)continue;
  strcpy(paths[disk_count],file);snprintf(labels[disk_count],64,"%s",p->title);names[disk_count]=labels[disk_count];disk_count++;
 }
 names[disk_count]="Other image...";names[disk_count+1]=NULL;
 if(disk_choice)SetAttrs(disk_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,0,MUIA_Cycle_Entries,(ULONG)names,TAG_DONE);
 free(disk_names);free(disk_labels);free(disk_paths);
 disk_names=names;disk_labels=labels;disk_paths=paths;return 1;
}
/* A missing/ejected volume must report an error, never an Insert Disk requester. */
static int disk_exists(const char*name){struct Process*self=(struct Process*)FindTask(NULL);APTR old=self->pr_WindowPtr;int ok;
 self->pr_WindowPtr=(APTR)-1;ok=exists(name);self->pr_WindowPtr=old;return ok;
}
static int disk_open_drawer(const char*name){
 struct TagItem tags[]={{WBOPENA_Show,DDFLAGS_SHOWALL},{WBOPENA_ViewBy,DDVM_BYNAME},{TAG_DONE,0}};char err[160];
 if(!disk_exists(name)){note("Drawer unavailable; mount the disk first.");return 0;}
 if(!OpenWorkbenchObjectA((STRPTR)name,WorkbenchBase->lib_Version>=45?tags:NULL)){snprintf(err,sizeof(err),"Workbench could not open the drawer (error %ld).",(long)IoErr());note(err);return 0;}
 note("Opened in Workbench.");return 1;
}
#include "shared_ui.h"
static Object* disk_image_page(void){return VGroup,
 Child,ui_section("Hard disk image",VGroup,UI_CARD,
 Child,ColGroup(2),
  Child,fieldlabel("Image"),Child,HGroup,Child,disk_choice=cycle(disk_names),Child,HSpace(0),End,
  Child,fieldlabel("File"),Child,HGroup,Child,disk_path=str(DL_PATH),Child,disk_browse=ui_button("Browse..."),Child,HSpace(0),End,End,
 Child,HGroup,Child,disk_mount=ui_button("Mount"),Child,disk_open=ui_button("Open contents"),Child,disk_eject=ui_button("Eject"),Child,disk_files=ui_button("Show image files"),Child,HSpace(0),End,
 Child,label(".IMG: raw disk sectors.  .VHD: container; convert to raw .IMG first.\nRenaming a .VHD file does not convert it."),
 End),
 Child,ui_section("New hard disk",VGroup,UI_CARD,
  Child,ColGroup(2),Child,fieldlabel("DOS"),Child,HGroup,Child,disk_os=cycle(disk_os_builtin),Child,HSpace(0),End,
  Child,fieldlabel("Size"),Child,HGroup,Child,disk_size=cycle(disk_sizes),Child,HSpace(0),End,End,
  Child,HGroup,Child,disk_create=ui_button("Create hard disk..."),Child,HSpace(0),End,
  Child,label("Added to OS. DOSBox DOS 5 needs no setup disks."),End),
 Child,VSpace(0),End;}
static void disk_ui_wire(void){
 shared_wire();
 notify(disk_create,MUIA_Pressed,FALSE,ID_DISK_CREATE);
 set(disk_size,MUIA_Cycle_Active,1);
 set(disk_path,MUIA_String_Contents,(ULONG)disk_paths[0]);
 set(disk_path,MUIA_ShortHelp,(ULONG)"Raw FAT .IMG disks, 32-256 MB. Eject before running DOSBox.");
 notify(disk_choice,MUIA_Cycle_Active,MUIV_EveryTime,ID_DISK_SELECT);notify(disk_browse,MUIA_Pressed,FALSE,ID_DISK_BROWSE);
 notify(disk_mount,MUIA_Pressed,FALSE,ID_MOUNT_HD);notify(disk_eject,MUIA_Pressed,FALSE,ID_EJECT_HD);notify(disk_open,MUIA_Pressed,FALSE,ID_OPEN_HD);notify(disk_files,MUIA_Pressed,FALSE,ID_DISKS);
}
static int disk_image_control(const char*action,const char*image){
 char tool[DL_PATH],qt[DL_PATH*2+3],qi[DL_PATH*2+3],cmd[DL_PATH*4+80];LONG rc;
 if(FindPort("Sixies.ARM.Debug.Owner")||FindPort("ZZDOS_DISK_CREATE"))return 0;
 path(tool,"ZZDosDisk");if(!dl_quote(qt,sizeof(qt),tool)||!dl_quote(qi,sizeof(qi),image))return 0;
 snprintf(cmd,sizeof(cmd),"%s %s %s",qt,action,qi);set(app,MUIA_Application_Sleep,TRUE);
 rc=SystemTags(cmd,SYS_Input,0,SYS_Asynch,FALSE,NP_StackSize,32768,TAG_DONE);set(app,MUIA_Application_Sleep,FALSE);return rc==0;
}
static int disk_browse_image(char *file,int saving){
 char folder[DL_PATH];path(folder,"Disks");
 return browse_from(file,0,saving,saving?"New hard disk - choose an 8.3 name ending .IMG":
  "Choose a raw hard disk image",disk_exists(folder)?folder:installroot);
}
static int disk_create_image(unsigned size,unsigned msdos){
 static char dest[DL_PATH],tool[DL_PATH],source[DL_PATH],qt[DL_PATH*2+3],qd[DL_PATH*2+3],qs[DL_PATH*2+3],cmd[DL_PATH*6+128];
 struct dl_profile*p;unsigned mb,i;LONG rc;BPTR console;
 if(size>=4||msdos>1){note("Choose a valid disk size and DOS version.");return 0;}
 mb=32u<<size;
 if(FindPort("Sixies.ARM.Debug.Owner")||FindPort("ZZDOS_DISK_CREATE")){note("Close DOSBox before creating a disk.");return 0;}
 if(!dl_reserve(&library,library.count+1)){note("Program list needs more memory.");return 0;}
 if(!store_selection()||!disk_browse_image(dest,1))return 0;
 {char*n=FilePart(dest);for(i=0;n[i];i++)if(n[i]>='a'&&n[i]<='z')n[i]-=32;
 if(!dl_image_valid(n)||strlen(n)<5||strcmp(n+strlen(n)-4,".IMG")){note("Use a short image name, such as DOSNEW.IMG (up to 8 letters).");return 0;}}
 if(disk_exists(dest)){note("That file already exists. Choose a new name.");return 0;}
 path(source,"Disks/DOS622.IMG");path(tool,"ZZDosCreate");if((msdos&&!disk_exists(source))||!disk_exists(tool)){note("Disk creation helper or selected DOS source is missing.");return 0;}
 if(!dl_quote(qt,sizeof(qt),tool)||!dl_quote(qd,sizeof(qd),dest)||!dl_quote(qs,sizeof(qs),source))return 0;
 snprintf(cmd,sizeof(cmd),"%s %s %u%s%s%s",qt,qd,mb,msdos?" ":"",msdos?qs:"","");
 console=Open("CON:180/150/620/240/Creating hard disk - Ctrl-C cancels/AUTO/CLOSE",MODE_NEWFILE);
 if(!console){note("Cannot open progress window.");rc=20;}else{
  note("Creating hard disk...");set(app,MUIA_Application_Sleep,TRUE);
  rc=SystemTags(cmd,SYS_Asynch,FALSE,SYS_Input,console,SYS_Output,console,NP_StackSize,65536,TAG_DONE);
  Close(console);set(app,MUIA_Application_Sleep,FALSE);
 }
 if(rc){note("Disk not created. Check free space and the selected DOS source.");return 0;}
 p=&library.p[library.count];dl_profile_default(p);snprintf(p->title,sizeof(p->title),"%s - %s",msdos?"MS-DOS 6.22":"DOSBox DOS 5",FilePart(dest));strcpy(p->image,FilePart(dest));strcpy(p->drive,dest);*PathPart(p->drive)=0;p->system=msdos?2:3;p->category=DL_OS;p->memory=8;p->display=0;
 library.last=library.count++;refresh();
 if(!disk_choices_init())note("Out of memory refreshing disk list.");
 for(i=0;i<disk_count;i++)if(!strcmp(disk_paths[i],dest))break;
 SetAttrs(disk_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,i<disk_count?i:disk_count,TAG_DONE);set(disk_path,MUIA_String_Contents,(ULONG)dest);
 if(!save()){note("Disk created; profile could not be saved. Use Save settings.");return 0;}
 note("Hard disk ready. Launch it from Library > OS.");return 1;
}
/* A successful Workbench mount also creates a persistent OS library entry.
 * Preserve existing per-image choices (notably DOSBox DOS 5 + image). */
static int disk_register_os(const char *image,int normal,unsigned mode){
 unsigned i;char file[DL_PATH],name[13];struct dl_profile *p;
 for(i=0;i<library.count;i++){
  p=&library.p[i];
  /* Mount keeps the saved mode. Home needs a bare drive of the requested kind. */
  if(mode&&(*p->program||p->category!=DL_OS||p->system!=mode))continue;
  if(normal&&p->system==1)break;
  if(p->system>=2&&dl_join(file,sizeof(file),p->drive,p->image)&&(!stricmp(file,image)||same_dir(file,image)))break;
 }
 if(i==library.count){
  if(!dl_reserve(&library,library.count+1)){note("Program list needs more memory.");return 0;}
  snprintf(name,sizeof(name),"%s",FilePart((STRPTR)image));
  {unsigned j;for(j=0;name[j];j++)if(name[j]>='a'&&name[j]<='z')name[j]-=32;}
  if(!normal&&(strlen(FilePart((STRPTR)image))>=sizeof(name)||!dl_image_valid(name))){note("Use an 8.3 image filename for the OS library.");return 0;}
  p=&library.p[i];dl_profile_default(p);p->memory=8;
  snprintf(p->title,sizeof(p->title),"%s",normal?"MS-DOS 6.22":(char*)FilePart((STRPTR)image));
  strcpy(p->drive,image);*PathPart(p->drive)=0;p->system=normal?1:mode?mode:2;
  if(!normal)strcpy(p->image,name);
  library.count++;
 }
 library.p[i].category=DL_OS;library.last=i;refresh();
 if(!disk_choices_init())note("Out of memory refreshing disk list.");
 for(i=0;i<disk_count;i++)if(!stricmp(disk_paths[i],image)||same_dir(disk_paths[i],image))break;
 SetAttrs(disk_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,i<disk_count?i:disk_count,TAG_DONE);
 if(!save()){note("OS entry could not be saved. Use Save settings.");return 0;}
 return 1;
}
static void disk_action(unsigned id){
 char image[DL_PATH],tool[DL_PATH],qt[DL_PATH*2+3],qi[DL_PATH*2+3],cmd[DL_PATH*4+64];const char*root;LONG rc;int normal;
 if(id==ID_DISK_CREATE){disk_create_image(val(disk_size,MUIA_Cycle_Active),val(disk_os,MUIA_Cycle_Active));return;}
 if(id==ID_DISK_SELECT){unsigned n=val(disk_choice,MUIA_Cycle_Active);if(n<disk_count){set(disk_path,MUIA_String_Contents,(ULONG)disk_paths[n]);return;}id=ID_DISK_BROWSE;}
 if(id==ID_DISK_BROWSE){if(disk_browse_image(image,0)){set(disk_path,MUIA_String_Contents,(ULONG)image);SetAttrs(disk_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,disk_count,TAG_DONE);}return;}
 snprintf(image,sizeof(image),"%s",(char*)val(disk_path,MUIA_String_Contents));if(!*image){note("Choose a disk image.");return;}
 if(id==ID_DISKS){*PathPart(image)=0;disk_open_drawer(image);return;}
 if(FindPort("Sixies.ARM.Debug.Owner")){note("Close DOSBox before mounting or ejecting an image.");return;}
 if(id!=ID_EJECT_HD&&!store_selection())return;
 {struct Process*self=(struct Process*)FindTask(NULL);APTR old=self->pr_WindowPtr;self->pr_WindowPtr=(APTR)-1;normal=same_dir(image,disk_paths[0]);self->pr_WindowPtr=old;}root=normal?"DOSHD:":"ZZIMAGE:";
 if(normal&&id!=ID_EJECT_HD&&disk_exists(root)){if(!disk_register_os(image,normal,0))return;if(id==ID_OPEN_HD)disk_open_drawer(root);else note("MS-DOS disk is already mounted.");return;}
 path(tool,"ZZDosDisk");if(!dl_quote(qt,sizeof(qt),tool)||!dl_quote(qi,sizeof(qi),image))return;
 snprintf(cmd,sizeof(cmd),"%s %s%s%s",qt,id==ID_EJECT_HD?"eject":"mount",normal?"":" ",normal?"":qi);
 set(app,MUIA_Application_Sleep,TRUE);rc=SystemTags(cmd,SYS_Input,0,SYS_Asynch,FALSE,NP_StackSize,32768,TAG_DONE);set(app,MUIA_Application_Sleep,FALSE);
 if(rc){note(rc==10?"Use a raw FAT .IMG disk (32-256 MB), not a VHD container.":"Disk unavailable; close DOSBox and any open disk files.");return;}
 if(id!=ID_EJECT_HD&&!disk_register_os(image,normal,0))return;
 if(id==ID_OPEN_HD)disk_open_drawer(root);else note(id==ID_EJECT_HD?"Disk ejected.":"Disk mounted. Available under OS; eject before booting.");
}
