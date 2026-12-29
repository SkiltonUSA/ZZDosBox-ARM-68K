/* GPL-3.0-or-later. Quick start uses the same profiles and launch paths as Library. */
enum {ID_HOME_DOS=940,ID_HOME_MSDOS,ID_HOME_CREATE,ID_HOME_ATTACH,
      ID_HOME_GAMES,ID_HOME_APPS,ID_HOME_OS,ID_HOME_DRIVES,ID_HOME_END};
static Object *home_dos,*home_ms,*home_ms_status,*home_os,*home_size,*home_mode;
static const char *home_modes[]={"Automatic","Boot from image","Use as DOSBox C:",NULL};
static const char *home_systems[]={"DOSBox DOS 5","MS-DOS 6.22",NULL};

static Object *home_button(const char *text,unsigned id,int primary){
 return TextObject,ButtonFrame,MUIA_UserData,id,MUIA_Font,ui_font(),MUIA_CycleChain,TRUE,
  MUIA_InputMode,MUIV_InputMode_RelVerify,
  MUIA_Background,primary?(ULONG)"2:re0e0e0e0,40404040,40404040":MUII_ButtonBack,
  MUIA_InnerTop,ui_compact?4:8,MUIA_InnerBottom,ui_compact?4:8,
  MUIA_Text_PreParse,(ULONG)"\33c\33b",MUIA_Text_Contents,(ULONG)text,End;
}
static Object *home_heading(const char *text){
 return TextObject,MUIA_Font,ui_title_font(),MUIA_Text_PreParse,(ULONG)"\33b",
  MUIA_Text_Contents,(ULONG)text,End;
}
static Object *home_page(void){
 unsigned width=ui_compact?144:192;
 return VGroup,UI_PAGE,MUIA_Group_Spacing,ui_compact?5:12,
  Child,HGroup,MUIA_Group_SameWidth,TRUE,MUIA_Group_Spacing,ui_compact?5:12,
   Child,VGroup,UI_CARD,
    Child,VSpace(0),
    Child,home_heading("DOSBox DOS 5"),
    Child,label("Open the built-in DOS prompt."),
    Child,label("C: uses the Drives/C drawer."),
    Child,VSpace(0),
    Child,home_dos=home_button("Launch DOS",ID_HOME_DOS,1),End,
   Child,VGroup,UI_CARD,
    Child,VSpace(0),
    Child,home_heading("MS-DOS 6.22"),
    Child,home_ms_status=label("Checking installation..."),
    Child,label("Disks/DOS622.IMG"),
    Child,VSpace(0),
    Child,home_ms=home_button("Boot MS-DOS",ID_HOME_MSDOS,0),End,End,
  Child,HGroup,MUIA_Group_SameWidth,TRUE,MUIA_Group_Spacing,ui_compact?5:12,
   Child,VGroup,UI_CARD,
    Child,VSpace(0),
    Child,home_heading("New hard drive"),
    Child,label("Create a formatted FAT16 image."),
    Child,ColGroup(2),Child,label("DOS"),Child,home_os=cycle_width(home_systems,width),
     Child,label("Size"),Child,home_size=cycle_width(disk_sizes,width),End,
    Child,VSpace(0),
    Child,home_button("Create drive...",ID_HOME_CREATE,0),End,
   Child,VGroup,UI_CARD,
    Child,VSpace(0),
    Child,home_heading("Existing hard drive"),
    Child,label("Attach a raw FAT image (.IMG)."),
    Child,ColGroup(2),MUIA_Group_SameHeight,TRUE,Child,label("Use"),Child,home_mode=cycle_width(home_modes,width),
     Child,label("Size"),Child,label("32 to 256 MB"),End,
    Child,VSpace(0),
    Child,home_button("Attach drive...",ID_HOME_ATTACH,0),End,End,
  Child,ui_section("Library",HGroup,MUIA_Group_SameWidth,TRUE,
   Child,home_button("Games",ID_HOME_GAMES,0),
   Child,home_button("Applications",ID_HOME_APPS,0),
   Child,home_button("OS & drives",ID_HOME_OS,0),
   Child,home_button("Drives & media",ID_HOME_DRIVES,0),End),End;
}
static int home_installed;
static void home_refresh(void){
 unsigned char sector[512];
 int installed=di_read_fat_image(disk_paths[0],sector);
 if(!installed)set(home_os,MUIA_Cycle_Active,0);
 set(home_os,MUIA_Disabled,!installed);
 set(home_ms,MUIA_Disabled,!installed);
 set(home_ms_status,MUIA_Text_Contents,(ULONG)(installed?"Installed disk image":"Image unavailable"));
 if(installed!=home_installed){
  SetAttrs(disk_os,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,0,
   MUIA_Cycle_Entries,(ULONG)(installed?disk_os_all:disk_os_builtin),TAG_DONE);
  home_installed=installed;
 }
}
static int home_directory(const char *name){
 if(shared_directory(name))return 1;
 BPTR lock=CreateDir((STRPTR)name);
 if(!lock)return 0;
 UnLock(lock);return 1;
}
static int home_select(unsigned msdos,const char *drive){
 unsigned i;
 for(i=0;i<library.count;i++)if(dl_home_prompt(&library.p[i],msdos,drive))break;
 if(i==library.count){
  if(!dl_reserve(&library,i+1)){note("Not enough memory for the DOS drive.");return 0;}
  struct dl_profile *p=&library.p[i];
  if(msdos){
   dl_profile_default(p);strcpy(p->title,"MS-DOS 6.22");strcpy(p->drive,drive);
   p->category=DL_OS;p->system=1;p->memory=8;
  }else if(!dl_shared_profile(p,drive,"DOS hard drive")){
   note("Invalid DOS drive path.");return 0;
  }
  library.count++;
 }
 library.last=i;refresh();
 return selected==(int)i;
}
static void home_start(unsigned msdos){
 char drive[DL_PATH];
 if(!store_selection())return;
 if(msdos){
  home_refresh();
  if(!home_installed){note("MS-DOS needs Disks/DOS622.IMG.");return;}
  path(drive,"Disks");
 }else{
  strcpy(drive,installroot);
  if(!AddPart(drive,"Drives",sizeof drive)||!home_directory(drive)||
     !AddPart(drive,"C",sizeof drive)||!home_directory(drive)){
   note("Cannot open Drives/C. Check the install drawer is writable.");return;
  }
 }
 if(home_select(msdos,drive))launch(1,NULL);
}
static void home_library(unsigned group){
 SetAttrs(search_box,MUIA_NoNotify,TRUE,MUIA_String_Contents,(ULONG)"",TAG_DONE);
 if(order==DL_FAVOURITES||order==DL_RECENT){
  order=DL_TITLE;SetAttrs(sort_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,order,TAG_DONE);
 }
 library_filter(group);
 navigation_show(PAGE_LOAD);program_list_focus();
}
static void home_attach(void){
 char image[DL_PATH];unsigned char mbr[512];
 if(!store_selection()||!disk_browse_image(image,0))return;
 if(!dl_home_filename(FilePart(image))){note("Use an 8.3 filename such as GAMES.IMG. Convert VHD files first.");return;}
 if(!di_read_fat_image(image,mbr)){note("Choose a raw FAT .IMG file, 32 to 256 MB.");return;}
 int normal=same_dir(image,disk_paths[0]);
 unsigned mode=normal?1:dl_home_mode(mbr,val(home_mode,MUIA_Cycle_Active));
 if(!disk_register_os(image,normal,mode))return;
 set(disk_path,MUIA_String_Contents,(ULONG)image);
 home_library(DL_OS+1);
 note("Drive attached. Choose Launch to start it.");
}
static void home_action(unsigned id){
 switch(id){
 case ID_HOME_DOS:case ID_HOME_MSDOS:home_start(id==ID_HOME_MSDOS);break;
 case ID_HOME_CREATE:
  if(disk_create_image(val(home_size,MUIA_Cycle_Active),val(home_os,MUIA_Cycle_Active)))home_library(DL_OS+1);
  break;
 case ID_HOME_ATTACH:home_attach();break;
 case ID_HOME_GAMES:case ID_HOME_APPS:case ID_HOME_OS:
  if(store_selection())home_library(1+id-ID_HOME_GAMES);
  break;
 case ID_HOME_DRIVES:
  if(!store_selection())return;
  if(selected>=0&&dl_view_row(&visible,selected)<0)home_library(0);
  navigation_show(PAGE_DISKS);break;
 }
}
