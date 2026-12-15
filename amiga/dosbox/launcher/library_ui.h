/* GPL-3.0-or-later. One list and one preview for all library filters. */
enum {ID_ORDER=900,ID_FAV,ID_QUICK,ID_MANAGE,ID_BACK,ID_FORGET,ID_PRESET,ID_RESET,
 ID_QUICK_APPLY,ID_REPORT,ID_SCAN,ID_ADV_NETWORK,ID_ADV_IO,ID_ADV_DEV,ID_QMODE,ID_LAST_LIBRARY};
static Object *sort_choice,*fav,*quick,*manage,*forget,*summary[5],*source_label,*game_title,*command_label;
static Object *q_display,*q_sound,*q_mode,*q_speed,*q_preset,*q_hint;
static const char *orders[]={"Title A-Z","Library order","Favourites","Recently played",NULL};
static const char *presets[]={"Custom","XT pace (1000)","286 pace (3000)","386 (6000)","486 (10000)","Pentium (15000)",NULL};
static char summary_text[5][48],quick_hint[128];
static unsigned recent_sequence;
static int select_row(int row);
/* Sidecar entries use the existing snapshot identity and survive renames. */
struct pick_key {char key[48];unsigned index;};
static int compare_pick(const void *a,const void *b){
 return strcmp(((const struct pick_key*)a)->key,((const struct pick_key*)b)->key);
}
static void picks_load(void){
 char file[DL_PATH],line[96];unsigned fav_flag,serial;struct pick_key query;
 if(!library.count)return;
 path(file,"Launcher.picks");FILE*f=fopen(file,"r");if(!f)return;
 struct pick_key*keys=malloc(library.count*sizeof(*keys));
 if(!keys){fclose(f);note("Insufficient memory to read favourites.");return;}
 for(unsigned i=0;i<library.count;i++){
  dl_snapshot_key(&library.p[i],keys[i].key);keys[i].index=i;
 }
 qsort(keys,library.count,sizeof(*keys),compare_pick);
 while(fgets(line,sizeof(line),f)){
  if(sscanf(line,"%47s %u %u",query.key,&fav_flag,&serial)!=3||fav_flag>1||serial>=INT_MAX)continue;
  struct pick_key *match=bsearch(&query,keys,library.count,sizeof(*keys),compare_pick);
  if(!match)continue;
  struct dl_profile*p=&library.p[match->index];
  p->favourite=fav_flag;p->recent=serial;if(serial>recent_sequence)recent_sequence=serial;
 }
 free(keys);fclose(f);
}
static int picks_save(void){
 char file[DL_PATH],tmp[DL_PATH],bak[DL_PATH],key[48];
 path(file,"Launcher.picks");path(tmp,"Launcher.picks.tmp");path(bak,"Launcher.picks.bak");
 FILE*f=fopen(tmp,"w");if(!f)return 0;
 int ok=1;
 for(unsigned i=0;i<library.count;i++){
  const struct dl_profile*p=&library.p[i];if(!p->favourite&&!p->recent)continue;
  dl_snapshot_key(p,key);
  if(fprintf(f,"%s %u %u\n",key,p->favourite,p->recent)<0){ok=0;break;}
 }
 if(fclose(f)||!ok){DeleteFile(tmp);return 0;}
 if(exists(file)&&((exists(bak)&&!DeleteFile(bak))||!Rename(file,bak)))return 0;
 if(Rename(tmp,file))return 1;
 if(exists(bak))Rename(bak,file);
 return 0;
}
static void update_summary(void){
 int have=selected>=0&&dl_view_row(&visible,selected)>=0;
 const struct dl_profile *p=have?&library.p[selected]:NULL;
 const char *action="Launch";char error[180],rate[32];
 const char*source="";
 memset(summary_text,0,sizeof summary_text);
 if(have){
  if(!*p->program)action=p->system?"Boot disk":"DOS prompt";
  if(!conf_valid)source="Check dosbox.conf";
  else if(!dc_apply(&conf,p,&effective_profile,error,sizeof error))source="Settings conflict";
  else{
   const struct dl_profile*e=&effective_profile;
   if(e->cycle_mode)strcpy(rate,e->cycle_mode==1?"Auto":"Max");
   else snprintf(rate,sizeof rate,"%u",dc_get(&conf,DC_CYCLES,dl_profile_cycles(e)));
   snprintf(summary_text[0],48,"%s%s / %u MB%s",cpu_models[e->cpu_model],conf.set[DC_CPUTYPE]?"*":"",e->memory,conf.set[DC_MEMORY]?"*":"");
   snprintf(summary_text[1],48,"%s%s",rate,conf.set[DC_CYCLES]||conf.set[DC_CYCLE_MODE]?"*":"");
   snprintf(summary_text[2],48,"%s%s",e->display?"Fullscreen":"Window",conf.set[DC_FULLSCREEN]?"*":"");
   snprintf(summary_text[3],48,"%s%s",machines[e->machine],conf.set[DC_MACHINE]?"*":"");
   snprintf(summary_text[4],48,"%s%s",e->sound==1?"SB Pro 2":e->sound==2?"SB16":"Off",conf.set[DC_SOUND]?"*":"");
   for(unsigned i=0;i<5;i++)if(strchr(summary_text[i],'*'))source="* dosbox.conf";
  }
 }
 for(unsigned i=0;i<5;i++)set(summary[i],MUIA_Text_Contents,(ULONG)summary_text[i]);
 set(source_label,MUIA_Text_Contents,(ULONG)source);
 set(game_title,MUIA_Text_Contents,(ULONG)(have?p->title:""));
 set(command_label,MUIA_Text_Contents,(ULONG)(!have?"":*p->program?p->program:*p->image?p->image:systems[p->system]));
 set(launch_button,MUIA_Text_Contents,(ULONG)action);
 set(fav,MUIA_Text_Contents,(ULONG)(have&&p->favourite?"Unfavourite":"Favourite"));
}
static Object *action_button(const char *name,unsigned id){
 Object*b=ui_button(name);set(b,MUIA_UserData,id);return b;
}
static char results_text[48];
static unsigned filter_group;

static void library_controls(void){
 int row=dl_view_row(&visible,selected);
 int hidden=row<0;
 SetAttrs(list,MUIA_NoNotify,TRUE,MUIA_List_Active,hidden?MUIV_List_Active_Off:row,TAG_DONE);
 set(profile_form,MUIA_Disabled,hidden);
 set(fav,MUIA_Disabled,hidden);set(quick,MUIA_Disabled,hidden);set(manage,MUIA_Disabled,hidden);
 set(forget,MUIA_Disabled,hidden||library.p[selected].category==DL_OS);
 set(rename_button,MUIA_Disabled,hidden);
 set(delete_install,MUIA_Disabled,hidden||library.p[selected].category==DL_OS);
 set(launch_button,MUIA_Disabled,hidden);
 if(snapshot_visible!=!hidden){
  snapshot_visible=!hidden;
  MUI_Redraw(snapshot_view,MADF_DRAWOBJECT);
 }
 update_summary();context_update();
}
static void library_filter(unsigned group){
 const char *query=(const char*)val(search_box,MUIA_String_Contents);
 filter_group=group;
 if(!dl_filter(&visible,&library,group,query?query:""))note("Insufficient memory for list.");
 dl_order(&visible,&library,order);
 for(unsigned i=0;i<=DL_CATEGORIES;i++)
  SetAttrs(filters[i],MUIA_NoNotify,TRUE,MUIA_Text_PreParse,(ULONG)(i==group?"\33c\33b":"\33c"),
    MUIA_Background,i==group?(ULONG)"2:r8b8b8b8b,b0b0b0b0,dddddddd":MUII_ButtonBack,TAG_DONE);
 set(clear_search,MUIA_Disabled,!(query&&*query));
 set(list,MUIA_List_Quiet,TRUE);
 SetAttrs(list,MUIA_NoNotify,TRUE,MUIA_List_Active,MUIV_List_Active_Off,TAG_DONE);
 DoMethod(list,MUIM_List_Clear);
 for(unsigned i=0;i<visible.count;i++){
  DoMethod(list,MUIM_List_InsertSingle,(ULONG)library.p[visible.index[i]].title,MUIV_List_Insert_Bottom);
  if(val(list,MUIA_List_Entries)!=i+1){visible.count=i;note("Insufficient memory for all results.");break;}
 }
 if(visible.count&&dl_view_row(&visible,selected)<0)select_row(0);
 library_controls();
 set(list,MUIA_List_Quiet,FALSE);
 if(!library.count)strcpy(results_text,"Add a program");
 else if(!visible.count)strcpy(results_text,"No matches");
 else snprintf(results_text,sizeof(results_text),"%u of %u",visible.count,library.count);
 set(result_count,MUIA_Text_Contents,(ULONG)results_text);
}
/* Only structural edits need a rebuild. Keep a new or renamed entry visible. */
static void refresh(void){
 busy=1;
 if(library.count){
  if(library.last>=library.count)library.last=0;
  show_selection(library.last);
 }else{selected=-1;snapshot_refresh();}
 if(selected>=0){
  const struct dl_profile *p=&library.p[selected];
  const char *q=(const char*)val(search_box,MUIA_String_Contents);
  if((order==DL_FAVOURITES&&!p->favourite)||(order==DL_RECENT&&!p->recent)){
   order=DL_TITLE;SetAttrs(sort_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,order,TAG_DONE);
  }
  if(filter_group&&p->category!=filter_group-1)filter_group=0;
  if(q&&!dl_contains(p->title,q)&&!dl_contains(p->program,q)&&!dl_contains(p->image,q))
   SetAttrs(search_box,MUIA_NoNotify,TRUE,MUIA_String_Contents,(ULONG)"",TAG_DONE);
 }
 library_filter(filter_group);
 busy=0;
}
static int select_row(int row){
 int n=dl_view_index(&visible,row);
 if(n<0)return 0;
 if(n==selected)return 1;
 if(!store_selection()){library_controls();return 0;}
 busy=1;
 show_selection(n);
 library_controls();
 busy=0;
 note(library.p[n].title);
 return 1;
}
static void library_enter(void){
 if(selected>=0&&dl_view_index(&visible,(LONG)val(list,MUIA_List_Active))==selected)return_launch();
}
static Object *library_field(const char *name){
 return TextObject,MUIA_Font,ui_font(),MUIA_FixWidth,ui_compact?65:90,
  MUIA_HorizWeight,0,MUIA_Text_Contents,(ULONG)name,End;
}
static Object *summary_panel(void){
 static const char *keys[]={"CPU","Cycles","Display","Video","Sound"};
 Object*panel=ColGroup(2),GroupFrame,MUIA_Group_VertSpacing,ui_compact?1:7,
  InnerSpacing(ui_compact?3:8,ui_compact?3:8),End;
 for(unsigned i=0;i<5;i++){
  Object*k=TextObject,MUIA_Font,ui_font(),MUIA_HorizWeight,0,MUIA_Text_Contents,(ULONG)keys[i],End;
  summary[i]=TextObject,MUIA_Font,ui_font(),MUIA_Text_SetMin,FALSE,MUIA_Text_PreParse,(ULONG)"\33r\33b",End;
  DoMethod(panel,OM_ADDMEMBER,(ULONG)k);DoMethod(panel,OM_ADDMEMBER,(ULONG)summary[i]);
 }
 return panel;
}
static Object *library_page(void){
 Object *group=HGroup,MUIA_Group_Spacing,3,End;
 for(unsigned i=0;i<=DL_CATEGORIES;i++){
  filters[i]=ui_button(library_tabs[i]);
  DoMethod(group,OM_ADDMEMBER,(ULONG)filters[i]);
 }
 Object *panel=VGroup,UI_PAGE,
  Child,HGroup,MUIA_VertWeight,0,Child,group,
   Child,TextObject,MUIA_Font,ui_font(),MUIA_Text_SetMax,TRUE,MUIA_HorizWeight,0,MUIA_Text_Contents,(ULONG)"Find",End,Child,search_box=str(64),Child,clear_search=ui_button("Clear"),End,
  Child,HGroup,MUIA_Group_Spacing,6,Child,program_view=program_list_new(&list),
   Child,VGroup,MUIA_FixWidth,ui_compact?156:254,MUIA_Group_Spacing,ui_compact?2:7,
    Child,game_title=TextObject,MUIA_ShowMe,!ui_compact,MUIA_Font,ui_title_font(),MUIA_Text_SetMin,FALSE,MUIA_Text_PreParse,(ULONG)"\33c\33b",End,
    Child,command_label=TextObject,MUIA_Font,ui_font(),MUIA_Text_SetMin,FALSE,MUIA_Text_PreParse,(ULONG)"\33c\33b",End,
    Child,HGroup,MUIA_VertWeight,0,Child,HSpace(0),Child,snapshot_panel(),Child,HSpace(0),End,
    Child,summary_panel(),
    Child,source_label=TextObject,MUIA_Font,ui_font(),MUIA_Text_SetMin,FALSE,MUIA_Text_PreParse,(ULONG)"\33c",End,
    Child,HGroup,Child,quick=action_button(ui_compact?"Quick...":"Quick settings...",ID_QUICK),
     Child,manage=action_button("Manage...",ID_MANAGE),End,
    Child,launch_button=TextObject,ButtonFrame,MUIA_Font,ui_font(),MUIA_CycleChain,TRUE,
     MUIA_InputMode,MUIV_InputMode_RelVerify,MUIA_Background,(ULONG)"2:re0e0e0e0,40404040,40404040",
     MUIA_InnerTop,ui_compact?4:8,MUIA_InnerBottom,ui_compact?4:8,MUIA_Text_PreParse,(ULONG)"\33c\33b",MUIA_Text_Contents,(ULONG)"Launch",End,End,End,
  Child,HGroup,MUIA_VertWeight,0,Child,add_button=ui_button(ui_compact?"Add...":"Add program..."),
   Child,action_button("Scan...",ID_SCAN),Child,fav=action_button("Unfavourite",ID_FAV),
   Child,result_count=TextObject,MUIA_Font,ui_font(),MUIA_Text_SetMin,FALSE,MUIA_Text_PreParse,(ULONG)"\33c",End,
   Child,sort_choice=cycle_width(orders,ui_compact?118:165),End,End;
 set(search_box,MUIA_CycleChain,1);
 set(search_box,MUIA_ShortHelp,(ULONG)"Find a title, executable or disk image. Return launches the selection.");
 set(launch_button,MUIA_ShortHelp,(ULONG)"Launch the highlighted entry. During play use Ctrl+F5 for a screenshot.");
 return panel;
}

static Object *manage_page(void){
 return VGroup,UI_PAGE,
  Child,HGroup,Child,action_button("Back to library",ID_BACK),Child,rename_button=ui_button("Rename..."),Child,HSpace(0),End,
  Child,profile_form=VGroup,UI_CARD,MUIA_VertWeight,0,
   Child,ColGroup(2),
    Child,library_field("Category"),Child,HGroup,Child,category=cycle(categories),Child,HSpace(0),End,
    Child,library_field("C: folder"),Child,HGroup,Child,drawer=str(DL_PATH),Child,browse_button=ui_button("Browse..."),Child,open_drawer=ui_button("Open"),End,
    Child,library_field("Program"),Child,program=str(128),End,
   Child,HGroup,Child,helper=CheckMark(FALSE),Child,label("Reserve low memory (LOADFIX)"),Child,HSpace(0),End,End,
  Child,ui_section("Library entry",VGroup,UI_CARD,
   Child,HGroup,Child,forget=action_button("Remove from library...",ID_FORGET),Child,label("Keep files and saves."),Child,HSpace(0),End,
   Child,HGroup,Child,delete_install=delete_button(),Child,label("Delete the installation and saves."),Child,HSpace(0),End,End),
  Child,VSpace(0),End;
}
static Object *quick_page(void){
 return VGroup,UI_PAGE,
  Child,HGroup,Child,action_button("Cancel",ID_BACK),Child,action_button("Apply",ID_QUICK_APPLY),
   Child,action_button("Restore defaults...",ID_RESET),Child,HSpace(0),End,
  Child,ui_section("Program settings",ColGroup(2),UI_CARD,
   Child,fieldlabel("Speed preset"),Child,q_preset=cycle(presets),
   Child,fieldlabel("Cycle mode"),Child,q_mode=cycle(cycle_modes),
   Child,fieldlabel("Fixed cycles"),Child,q_speed=cycle(speeds),
   Child,fieldlabel("Display"),Child,q_display=cycle(displays),
   Child,fieldlabel("Sound card"),Child,q_sound=cycle(soundcards),End),
  Child,q_hint=TextObject,MUIA_Font,ui_font(),MUIA_Text_SetMin,FALSE,End,
  Child,HGroup,Child,action_button("Compatibility reports...",ID_REPORT),Child,HSpace(0),End,
  Child,VSpace(0),End;
}
static Object *advanced_page(void){
 return VGroup,UI_PAGE,
  Child,HGroup,Child,action_button("Network",ID_ADV_NETWORK),Child,label("TCP/IP and IPX"),Child,HSpace(0),End,
  Child,HGroup,Child,action_button("Serial I/O",ID_ADV_IO),Child,label("COM ports and modem"),Child,HSpace(0),End,
  Child,HGroup,Child,action_button("Developer",ID_ADV_DEV),Child,label("dosbox.conf, diagnostics and memory"),Child,HSpace(0),End,
  Child,VSpace(0),End;
}
