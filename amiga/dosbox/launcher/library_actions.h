/* GPL-3.0-or-later. Native library actions, separate from the player. */
static void library_wire(void){
 notify(sort_choice,MUIA_Cycle_Active,MUIV_EveryTime,ID_ORDER);
 notify(q_preset,MUIA_Cycle_Active,MUIV_EveryTime,ID_PRESET);
 notify(q_mode,MUIA_Cycle_Active,MUIV_EveryTime,ID_QMODE);
 set(sort_choice,MUIA_ShortHelp,(ULONG)"Choose an order, favourites or recently played.");
 set(q_preset,MUIA_ShortHelp,(ULONG)"Approximate speeds. XT and 286 presets use the 386 instruction set.");
}
static void quick_load(void){
 if(selected<0)return;
 const struct dl_profile*p=&library.p[selected];
 SetAttrs(q_preset,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,0,TAG_DONE);
 set(q_display,MUIA_Cycle_Active,p->display);set(q_sound,MUIA_Cycle_Active,p->sound);
 set(q_mode,MUIA_Cycle_Active,p->cycle_mode);set(q_speed,MUIA_Cycle_Active,dl_speed_row(p->speed));
 set(q_speed,MUIA_Disabled,p->cycle_mode!=0);
 snprintf(quick_hint,sizeof quick_hint,"%s",
  conf.set[DC_CPUTYPE]||conf.set[DC_CYCLES]||conf.set[DC_CYCLE_MODE]||conf.set[DC_SOUND]||conf.set[DC_FULLSCREEN]?
  "dosbox.conf overrides some settings. See Advanced > Developer.":
  !stricmp(p->title,"Descent (shareware)")?
    (p->sound?"Descent with sound: try 10000 fixed cycles, Adaptive, S3/VESA.":
              "Descent with DOS/32A: try 12000 fixed cycles, Adaptive, S3/VESA."):
  "XT and 286 use a slower 386. Presets approximate speed.");
 set(q_hint,MUIA_Text_Contents,(ULONG)quick_hint);
}
static void library_back(void){
 navigation_show(PAGE_LOAD);program_list_focus();
}
static void apply_quick(void){
 unsigned preset=val(q_preset,MUIA_Cycle_Active);
 if(preset)set(cpu_model,MUIA_Cycle_Active,preset<=3?0:preset-3);
 set(display,MUIA_Cycle_Active,val(q_display,MUIA_Cycle_Active));
 set(soundcard,MUIA_Cycle_Active,val(q_sound,MUIA_Cycle_Active));
 set(cycle_mode,MUIA_Cycle_Active,val(q_mode,MUIA_Cycle_Active));
 set(speed,MUIA_Cycle_Active,val(q_speed,MUIA_Cycle_Active));
 if(!store_selection())return;
 library_back();note(save()?"Program settings saved.":"Could not save. Check the program settings.");
}
static void restore_profile(void){
 APTR args[]={library.p[selected].title};
 if(1!=MUI_RequestA(app,win,0,"Restore defaults","_Restore|*_Cancel",
   "Restore settings for %s?\nKeep its name, program, disk and startup scripts.",args))return;
 struct dl_profile*p=&library.p[selected];static struct dl_profile old;
 old=*p;dl_profile_default(p);
 strcpy(p->title,old.title);strcpy(p->drive,old.drive);strcpy(p->program,old.program);
 p->category=old.category;p->system=old.system;strcpy(p->image,old.image);
 p->edited=old.edited;p->config_mode=old.config_mode;strcpy(p->autoexec,old.autoexec);strcpy(p->configsys,old.configsys);
 strcpy(p->auto_file,old.auto_file);strcpy(p->config_file,old.config_file);
 p->favourite=old.favourite;p->recent=old.recent;p->memory=8;
 if(p->category!=DL_OS)p->ems=p->sound=1;
 dirty=1;refresh();library_back();note(save()?"Defaults restored.":"Could not save defaults.");
}
static void remove_entry(void){
 if(!store_selection()||library.p[selected].category==DL_OS)return;
 APTR args[]={library.p[selected].title};
 if(1!=MUI_RequestA(app,win,0,"Remove from library","_Remove|*_Cancel",
    "Remove %s from the library?\nAll files and saves stay on disk.",args))return;
 unsigned n=selected;
 memmove(library.p+n,library.p+n+1,(--library.count-n)*sizeof(*library.p));
 library.last=n<library.count?n:0;selected=-1;dirty=1;refresh();library_back();
 note(save()&&picks_save()?"Library entry removed. Files retained.":"Could not save the updated library.");
}
static void game_reports(void){
 char text[64];strcpy(text,library.p[selected].title);
 char *suffix=strstr(text," (");if(suffix)*suffix=0;
 navigation_show(PAGE_COMPATIBILITY);
 SetAttrs(compat_letter,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,0,TAG_DONE);
 SetAttrs(compat_query,MUIA_NoNotify,TRUE,MUIA_String_Contents,(ULONG)text,TAG_DONE);
 compat_filter();
 for(unsigned i=0;i<compat_visible_count;i++){
  if(stricmp(compat_entries[compat_visible[i]].title,text))continue;
  SetAttrs(compat_list,MUIA_NoNotify,TRUE,MUIA_List_Active,i,TAG_DONE);
  compat_select();break;
 }
 note(compat_visible_count?"Check the version and user notes before changing settings.":"No exact report. Try a shorter title.");
}
/* Examine only the selected drawer and immediate subdrawers. Never execute
 * a discovered file. Multiple runnable files require an explicit choice. */
static int scan_candidate(const char*dir,const char*name){
 const char *dot=strrchr(name,'.');
 if(!dot||(stricmp(dot,".exe")&&stricmp(dot,".com")&&stricmp(dot,".bat")))return 0;
 if(dot==name||dot-name>8||!dl_plain(dir))return 0;
 for(const char*c=name;c<dot;c++)
  if(!strchr("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-~!#$@",*c))return 0;
 size_t len=strlen(dir);if(len&&dir[len-1]=='/')len--;
 static const char*skip[]={"INSTALL","SETUP","SETSOUND","UNINST","UNINSTAL","DOS4GW","DOS32A","LOADFIX","ZZHELLO2","AUTOEXEC","COMMAND",NULL};
 for(unsigned j=0;skip[j];j++)if(strlen(skip[j])==(size_t)(dot-name)&&!strnicmp(name,skip[j],dot-name))return 0;
 for(unsigned i=0;i<library.count;i++){
  const struct dl_profile*p=&library.p[i];
  size_t n=strlen(p->drive);if(n&&p->drive[n-1]=='/')n--;
  if(n==len&&!strnicmp(p->drive,dir,n)&&!strnicmp(p->program,name,strlen(name))&&
     (p->program[strlen(name)]==0||p->program[strlen(name)]==' '))return 0;
 }
 return 1;
}
static int scan_drawer(const char *dir,int children){
 BPTR lock=Lock((STRPTR)dir,ACCESS_READ);if(!lock)return -1;
 struct FileInfoBlock fib;char pathbuf[DL_PATH];int result=0;
 if(!Examine(lock,&fib)||fib.fib_DirEntryType<=0){UnLock(lock);return -1;}
 while(ExNext(lock,&fib)){
  if(children&&fib.fib_DirEntryType==ST_USERDIR){
   strcpy(pathbuf,dir);
   if(!AddPart(pathbuf,fib.fib_FileName,DL_PATH)){result=-1;break;}
   result=scan_drawer(pathbuf,0);if(result)break;
  }
  if(fib.fib_DirEntryType!=ST_FILE||!scan_candidate(dir,fib.fib_FileName))continue;
  APTR args[]={(APTR)dir,fib.fib_FileName};
  LONG choice=MUI_RequestA(app,win,0,"Add program","_Add|*_Skip|_Stop","Drawer  %s\nProgram  %s",args);
  if(choice==0){result=1;break;}if(choice!=1)continue;
  if(!dl_reserve(&library,library.count+1)){result=-1;break;}
  struct dl_profile*p=&library.p[library.count];dl_profile_default(p);
  p->category=filter_group==DL_APPLICATIONS+1?DL_APPLICATIONS:DL_GAMES;
  p->ems=p->sound=1;p->memory=8;
  strcpy(p->drive,dir);strcpy(p->program,fib.fib_FileName);
  strcpy(p->title,p->program);*strrchr(p->title,'.')=0;
  library.last=library.count++;
 }
 if(!result&&IoErr()!=ERROR_NO_MORE_ENTRIES)result=-1;
 UnLock(lock);return result;
}
static void scan_programs(void){
 char dir[DL_PATH],msg[96];unsigned before=library.count;
 if(!browse(dir,1,0,"Scan this drawer and one level below")||!store_selection())return;
 if(!*dir||!dl_plain(dir)){note("Choose a valid drawer.");return;}
 int result=scan_drawer(dir,1);
 if(library.count!=before){refresh();if(!save()){note("Could not save added programs.");return;}}
 snprintf(msg,sizeof msg,"%s. Added %u programs.",result<0?"Scan incomplete. Check memory and folder access":result?"Scan stopped":"Scan complete",library.count-before);
 note(msg);
}
static void library_action(ULONG id){
 switch(id){
 case ID_QMODE:set(q_speed,MUIA_Disabled,val(q_mode,MUIA_Cycle_Active)!=0);return;
 case ID_ADV_NETWORK:navigation_show(PAGE_NETWORK);return;
 case ID_ADV_IO:navigation_show(PAGE_IO);return;
 case ID_ADV_DEV:navigation_show(PAGE_DEVELOPER);return;
 case ID_BACK:library_back();return;
 case ID_SCAN:scan_programs();return;
 case ID_ORDER:order=val(sort_choice,MUIA_Cycle_Active);library_filter(filter_group);return;
 }
 if(selected<0||dl_view_row(&visible,selected)<0)return;
 struct dl_profile*p=&library.p[selected];
 switch(id){
 case ID_FAV:
  p->favourite=!p->favourite;
  if(!picks_save()){p->favourite=!p->favourite;note("Could not save favourites.");return;}
  library_filter(filter_group);note(p->favourite?"Added to favourites.":"Removed from favourites.");break;
 case ID_QUICK:if(store_selection())navigation_show(PAGE_QUICK);break;
 case ID_MANAGE:navigation_show(PAGE_MANAGE);break;
 case ID_FORGET:remove_entry();break;
 case ID_PRESET:{
  unsigned preset=val(q_preset,MUIA_Cycle_Active);
  if(preset){set(q_mode,MUIA_Cycle_Active,0);set(q_speed,MUIA_Cycle_Active,preset==5?5:preset-1);}
  break;
 }
 case ID_RESET:restore_profile();break;
 case ID_QUICK_APPLY:apply_quick();break;
 case ID_REPORT:game_reports();break;
 }
}
