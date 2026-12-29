/* Included only by the diagnostic build. Never changes a screen mode or saves. */
#ifndef ZZ_UI_CAPTURE_TICKS
#define ZZ_UI_CAPTURE_TICKS 3000
#endif
static void layout_pump(void){
 ULONG signals;unsigned i;
 for(i=0;i<12;i++){DoMethod(app,MUIM_Application_NewInput,(ULONG)&signals);shot_poll();ui_scroll_update();Delay(1);}
}
#ifdef ZZ_UI_GALLERY
#include "launcher_gallery.h"
#else
static int layout_probe(void){
 FILE *report=freopen("PROGDIR:layout-report.txt","w",stdout);
 Object *virt;unsigned page=0;int errors=0;
 struct Window *native=(struct Window*)val(win,MUIA_Window_Window);
 if(!report)return 20;
 layout_pump();
 if(active_page!=PAGE_HOME||val(navigation,MUIA_List_Active)!=0||
    !val(ui_scroll_objects[PAGE_HOME].group,MUIA_ShowMe)||
    !!val(home_ms,MUIA_Disabled)==home_installed||val(home_size,MUIA_Cycle_Active)!=1)errors++;
 printf("HOME initial page %u, MS-DOS %s, size %lu\n",active_page,home_installed?"installed":"absent",(unsigned long)val(home_size,MUIA_Cycle_Active));
 fflush(stdout);Delay(ZZ_UI_CAPTURE_TICKS);
 for(unsigned i=0;i<DL_CATEGORIES;i++){
  home_action(ID_HOME_GAMES+i);layout_pump();
  if(active_page!=PAGE_LOAD||filter_group!=i+1||val(navigation,MUIA_List_Active)!=1)errors++;
  navigation_show(PAGE_HOME);
 }
 home_action(ID_HOME_DRIVES);layout_pump();
 if(active_page!=PAGE_DISKS)errors++;
 home_library(0);
 printf("LIMITS %d %d / %d %d\n",native->MinWidth,native->MinHeight,native->MaxWidth,native->MaxHeight);
 printf("LAYOUT screen budget %u x %u compact %d window %u x %u\n",ZZ_UI_TEST_WIDTH,ZZ_UI_TEST_HEIGHT,ui_compact,native->Width,native->Height);
 if(native->Width>ZZ_UI_TEST_WIDTH||native->Height>ZZ_UI_TEST_HEIGHT-20)errors++;
 for(unsigned i=0;i<subpage_count;i++){
  for(unsigned j=0;j<subpages[i].count;j++){
   set(subpages[i].choice,MUIA_Cycle_Active,j);
   if(val(subpages[i].pages,MUIA_Group_ActivePage)!=j)errors++;
   set(subpages[i].pages,MUIA_Group_ActivePage,0);
   if(val(subpages[i].choice,MUIA_Cycle_Active)!=0)errors++;
  }
 }
 printf("SUBPAGES %u selectors: two-way selection checked\n",subpage_count);
 for(page=0;page<PAGE_COUNT;page++){
  navigation_show(page);layout_pump();virt=ui_scroll_objects[page].view;
  for(unsigned i=0;i<PAGE_COUNT;i++)if(!!val(ui_scroll_objects[i].group,MUIA_ShowMe)!=(i==page))errors++;
  if(page==PAGE_CPU&&_mwidth(cpu_model)>260)errors++;
  printf("PAGE %u %s viewport %ld x %ld content %lu x %lu\n",page,sections[page],(long)_mwidth(virt),(long)_mheight(virt),(unsigned long)val(virt,MUIA_Virtgroup_Width),(unsigned long)val(virt,MUIA_Virtgroup_Height));
  if((page==PAGE_HOME||page==PAGE_LOAD)&&((ULONG)_mwidth(virt)<val(virt,MUIA_Virtgroup_Width)||
     (ULONG)_mheight(virt)<val(virt,MUIA_Virtgroup_Height)))errors++;
  if(_mwidth(virt)<180||_mheight(virt)<100)errors++;
  SetAttrs(virt,MUIA_Virtgroup_Left,10000,MUIA_Virtgroup_Top,10000,TAG_DONE);layout_pump();
  printf("SCROLL %lu %lu\n",(unsigned long)val(virt,MUIA_Virtgroup_Left),(unsigned long)val(virt,MUIA_Virtgroup_Top));
  SetAttrs(virt,MUIA_Virtgroup_Left,0,MUIA_Virtgroup_Top,0,TAG_DONE);
  fflush(stdout);
 }
 if(page!=PAGE_COUNT)errors++;
 for(unsigned i=0;i<220;i++)note("Status history capacity check");
 if(loglines!=200||val(loglist,MUIA_List_Entries)!=200)errors++;
 DoMethod(loglist,MUIM_List_Clear);loglines=0;note("All settings pages checked. Ready.");
 printf("STATUS bounded history=%lu\n",(unsigned long)val(loglist,MUIA_List_Entries));
 navigation_show(PAGE_LOAD);
 for(unsigned i=0;i<=DL_CATEGORIES;i++){
  library_filter(i);layout_pump();
  if(visible.count!=val(list,MUIA_List_Entries))errors++;
  if(visible.count&&!select_row(0))errors++;
 }
 SetAttrs(search_box,MUIA_NoNotify,TRUE,MUIA_String_Contents,(ULONG)"zzzz-missing-profile",TAG_DONE);
 library_filter(0);layout_pump();
 if(visible.count||!val(launch_button,MUIA_Disabled)||!val(delete_install,MUIA_Disabled))errors++;
 SetAttrs(search_box,MUIA_NoNotify,TRUE,MUIA_String_Contents,(ULONG)"",TAG_DONE);
 library_filter(0);
 if(visible.count!=library.count)errors++;
 if(library.count&&(!select_row(0)||selected!=dl_view_index(&visible,0)||val(launch_button,MUIA_Disabled)))errors++;
 printf("LIBRARY filters, disabled actions and selection checked (%u profiles)\n",library.count);
 if(library.count){
  int n=selected;
  library_action(ID_QUICK);layout_pump();
  if(active_page!=PAGE_QUICK)errors++;
  SetAttrs(q_preset,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,5,TAG_DONE);
  library_action(ID_PRESET);
  if(val(q_mode,MUIA_Cycle_Active)||dl_speed_id(val(q_speed,MUIA_Cycle_Active))!=7)errors++;
  library_action(ID_BACK);layout_pump();
  if(selected!=n||active_page!=PAGE_LOAD)errors++;
  library_action(ID_MANAGE);layout_pump();
  if(active_page!=PAGE_MANAGE)errors++;
  library_action(ID_BACK);layout_pump();
  if(selected!=n||active_page!=PAGE_LOAD)errors++;
  if(!scan_candidate("RAM:TestFixtures","TEST.EXE")||scan_candidate("RAM:TestFixtures","SETUP.EXE")||
     scan_candidate("RAM:TestFixtures","bad&file.com")||scan_candidate("RAM:TestFixtures","large-name.bat"))errors++;
  printf("LIBRARY quick preset, cancel, manage, scan rules checked\n");
 }
 /* Exercise the actual Home selection without calling the player or saving. */
 navigation_show(PAGE_HOME);
 for(unsigned dos=0;dos<=1;dos++){
  char drive[DL_PATH];path(drive,dos?"Disks":"Drives/C");
  if(!home_select(dos,drive)){errors++;continue;}
  unsigned count=library.count;int first=selected;
  if(!dl_home_prompt(&library.p[first],dos,drive)||!home_select(dos,drive)||
     library.count!=count||selected!=first)errors++;
 }
 printf("HOME standalone DOS profiles selected twice without duplicates\n");
 /* Exercise real MUI resizing, without injecting a held mouse gesture. */
 {const unsigned widths[]={480,608,768};unsigned i;
  for(i=0;i<3;i++){
   ChangeWindowBox(native,native->LeftEdge,native->TopEdge,widths[i],360);layout_pump();
   printf("RESIZE requested %u x 360 actual %u x %u\n",widths[i],native->Width,native->Height);
   /* Intuition clamps to the font-dependent minimum. The full-size
    * font need not shrink to 480px; the supported 640px screen must fit. */
   unsigned expected=widths[i]<(unsigned)native->MinWidth?(unsigned)native->MinWidth:widths[i];
   if(native->MaxWidth>0&&expected>(unsigned)native->MaxWidth)expected=(unsigned)native->MaxWidth;
   if((unsigned)native->Width!=expected||native->Height!=360||native->MinWidth>640)errors++;
  }
  ChangeWindowBox(native,native->LeftEdge,native->TopEdge,ui_layout.width,ui_layout.height);layout_pump();
 }
 /* Keep a real small window available for a screenshot, without mouse drags. */
 navigation_show(PAGE_LOAD);
 for(unsigned i=0;i<visible.count;i++)if(!strcmp(library.p[visible.index[i]].title,"Descent (shareware)")){select_row(i);break;}
 layout_pump();Delay(ZZ_UI_CAPTURE_TICKS);
 navigation_show(PAGE_DISPLAY);layout_pump();Delay(ZZ_UI_CAPTURE_TICKS);
 {struct Window *w=splash_create(1);
  if(!w||w->Width>ZZ_UI_TEST_WIDTH||w->Height>ZZ_UI_TEST_HEIGHT-20)errors++;
  if(w)printf("LOADING %u x %u\n",w->Width,w->Height);
  layout_pump();zz_panel_close();
 }
 printf("LAYOUT %s errors=%d pages=%u\n",errors?"FAIL":"PASS",errors,page);fflush(stdout);
 return errors?20:0;
}

#endif
