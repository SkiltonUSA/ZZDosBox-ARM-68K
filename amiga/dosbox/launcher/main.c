/* GPL-3.0-or-later. ZZDosBox MUI launcher; Core1 stays owned by the player. */
#include <exec/memory.h>
#include <utility/hooks.h>
#include <libraries/mui.h>
#include <libraries/asl.h>
#include <dos/dostags.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/muimaster.h>
#include <proto/asl.h>
#include <proto/wb.h>
#include <clib/alib_protos.h>
#include "model.h"
#include "developer.h"
#include "conf.h"
#pragma GCC diagnostic ignored "-Wpointer-sign"
#include <intuition/screens.h>
#include "style.h"
#include "version.h"
#ifdef ZZ_UI_LAYOUT_PROBE
#define UI_OWNER "ZZDOS_LAYOUT_TEST"
#define UI_BASE "ZZDOSLAYOUTTEST"
#define UI_TITLE "ZZDosBox layout test"
#else
#define UI_OWNER "ZZDOS_LAUNCHER"
#define UI_BASE "ZZDOSBOX"
#define UI_TITLE "ZZDosBox"
#endif
#include "temperature.h"
#include "program_list.h"
#include "changelog_text.h"
#include "about-art.h"


struct Library *MUIMasterBase,*AslBase,*WorkbenchBase;
static struct dl_library library;
static Object *joy_count,*joy_binding[4];
static void joystick_controls(void);
static void serial_controls(void);
static void cd_controls(void);
static void serial_detect(void);
static void serial_show(const struct db_serial_config*);
static int serial_store(struct db_serial_config*);
static Object *ems,*soundcard,*pcspeaker,*cpu_model,*vcpi,*umb,*joystick,*extra_sound,*cycle_mode,*serial_mode,*serial_host,*serial_port,*paged_jit;
static const char *serial_modes[]={"Disabled","COM1 TCP client","COM1 Hayes modem","Physical serial (Experimental)",NULL};
static const char *cpu_models[]={"386","486","Pentium",NULL},*cycle_modes[]={"Fixed","Auto (up to 10000)","Max (up to 100000)",NULL},*extra_sounds[]={"Off","Gravis Ultrasound","Game Blaster / CMS","Tandy",NULL};
static const char *soundcards[]={"Off","Sound Blaster 8-bit (Pro 2)","Sound Blaster 16-bit",NULL};
static Object *app,*win,*list,*title,*drawer,*program,*helper,*memory,*machine,*speed,*fg,*bg,*live,*status,*command,*bootdisk,*display,*window_size,*fps,*system_choice,*browse_button,*open_drawer,*terminal_reg,*cd_mode,*cd_path,*cd_browse;
static Object *program_views[DL_CATEGORIES+1];
static Object *editor_pages[2],*program_tabs,*disk_image,*category,*category_lists[DL_CATEGORIES],*category_run[DL_CATEGORIES],*category_edit[DL_CATEGORIES],*category_rename[DL_CATEGORIES],*category_delete[DL_CATEGORIES];
static const char *categories[]={"Games","Applications","OS",NULL};
enum {PAGE_LOAD,PAGE_TERMINAL,PAGE_CPU,PAGE_DISPLAY,PAGE_AUDIO,PAGE_NETWORK,PAGE_IO,PAGE_JOYSTICK,PAGE_DISKS,PAGE_DEVELOPER,PAGE_COMPATIBILITY,PAGE_ABOUT,PAGE_SETTINGS,PAGE_COUNT};
static Object *midi,*midi_port,*scanlines,*presentation,*monochrome,*renderer,*scanline_help;
static Object *dev_trace,*dev_profile,*dev_break,*dev_frame,*dev_handoff,*dev_poll;
static char dev_arguments[192];
static const char *last_log="LastRun.log";
static const char *developer_tabs[]={"Diagnostics","Memory","dosbox.conf",NULL};
static struct dc_config conf;
static struct dl_profile effective_profile;
static const char *active_runtime;
static unsigned active_trace,active_break;
static const char *break_choices[]={"Off","Before frame","After frame",NULL};
static const char *handoff_choices[]={"Default","Serial","Pipelined",NULL};
static const char *poll_choices[]={"Default","1 ms","4 ms","20 ms",NULL};
static const char *renderer_choices[]={"Direct","OpenGL (experimental)",NULL};
static const char *mono_choices[]={"White","Amber","Green","Paperwhite",NULL};
static const char *presentation_choices[]={"Normal","Adaptive",NULL};
static const char *scanline_choices[]={"Off","Classic","Soft","Gradient",NULL};
static const char *midi_choices[]={"Off","Roland MT-32 (external)","General MIDI (external)",NULL};
static Object *startup_mode[2],*startup_file[2];
struct editor {Object *list,*line;char rows[128][256];unsigned count;};
static struct editor editors[3];
static int selected=-1,busy;
static char installroot[DL_PATH];
static int organised;
static char appdir[DL_PATH],configpath[DL_PATH],message[256];
static const char *sections[]={"Load program","DOS terminal","CPU & memory","Display","Audio","Network","I/O","Joystick","Disks","Developer","Compatibility","About","Settings",NULL};
static Object *navigation,*navigation_view,*page_heading,*page_context,*main_pages;
static unsigned active_page;
static void ui_page_select(unsigned page);
enum {ID_NAVIGATE=43,ID_PROGRAM_TAB=44,ID_JOY_COUNT=45};
static char context_text[96];

static const char *library_tabs[]={"All programs","Games","Applications","OS",NULL};
static const char *top_tabs[]={"Library","DOS","CPU","Display","Sound","Ports","Disks","Tools","Settings"};
static const unsigned top_pages[]={PAGE_LOAD,PAGE_TERMINAL,PAGE_CPU,PAGE_DISPLAY,PAGE_AUDIO,PAGE_NETWORK,PAGE_DISKS,PAGE_DEVELOPER,PAGE_SETTINGS};
static const char *port_tabs[]={"Network","Serial I/O","Joystick",NULL};
static const char *tool_tabs[]={"Developer","Compatibility",NULL};
static Object *tab_buttons[9],*tab_row,*port_row,*tool_row,*port_choice,*tool_choice,*loglist;
static unsigned loglines;
enum {ID_TOP_TAB=800,ID_PORT_TAB=809,ID_TOOL_TAB,ID_ABOUT,ID_LOG_CLEAR};
static const char *terminal_tabs[]={"Terminal","AUTOEXEC.BAT","CONFIG.SYS","CD-ROM",NULL};
static const char *startup_choices[]={"Default","Edited","File",NULL},*cd_choices[]={"None","ISO image","Amiga CD-ROM (IDE / SCSI / USB)",NULL};
static const char *sizes[]={"320 x 240","640 x 480","960 x 720",NULL};
static const char *displays[]={"Workbench window","Fullscreen",NULL},*systems[]={"DOSBox DOS 5","MS-DOS 6.22","Disk image (DOS / Windows)","DOSBox DOS 5 + image",NULL};
static const char *memories[]={"1 MB","2 MB","4 MB","8 MB","16 MB","32 MB",NULL},*machines[]={"VGA","EGA","CGA","S3 / VESA","Tandy","PCjr","Hercules",NULL},*speeds[]={"1000","3000","6000","10000","60000","100000",NULL},*colours[]={"Black","Red","Green","Yellow","Blue","Magenta","Cyan","White",NULL},*lengths[]={"Startup test (8 seconds)","Until closed",NULL};
enum {ID_SELECT=1,ID_ADD,ID_REMOVE,ID_SAVE,ID_RUN,ID_TERM,ID_COMMAND,ID_AUTO,ID_SCRIPT,ID_BROWSE_DRAWER,ID_OPEN_DRAWER,ID_DISKS,ID_MOUNT_DISKS,ID_EJECT_DISKS,ID_BOOT_DISK,ID_MOUNT_HD,ID_EJECT_HD,ID_OPEN_HD,ID_SYSTEM,ID_DISPLAY,ID_STARTMODE,ID_CD_MODE,ID_CD_BROWSE,ID_CD_CHECK,ID_TERMPAGE,ID_AUDIO_CHECK,ID_DEV_CHANGE,ID_DEV_LOG,ID_CATEGORY,ID_CONF_VALIDATE,ID_DISK_SELECT,ID_DISK_BROWSE,ID_DISK_CREATE,ID_CAT_SELECT=50,ID_CAT_RUN=60,ID_CAT_EDIT=70,ID_CAT_RENAME=80,ID_CAT_DELETE=85,ID_RENAME=90,ID_EDITOR=100};
static ULONG val(Object*o,ULONG a){ULONG v=0;get(o,a,&v);return v;}
static void program_list_focus(void){
 unsigned page=val(program_tabs,MUIA_Group_ActivePage);
 if(active_page==PAGE_LOAD&&page<=DL_CATEGORIES)
  set(win,MUIA_Window_ActiveObject,(ULONG)program_views[page]);
}
#include "hover_help.h"
static void note(const char*s){
 if(!*s)return;
 snprintf(message,sizeof(message),"%s",s);
 if(!loglist)return;
 if(loglines==200){DoMethod(loglist,MUIM_List_Remove,MUIV_List_Remove_First);loglines--;}
 DoMethod(loglist,MUIM_List_InsertSingle,(ULONG)message,MUIV_List_Insert_Bottom);loglines++;
 set(loglist,MUIA_List_Active,MUIV_List_Active_Bottom);
}
/* Navigation changes only the visible page. Unsaved controls remain alive. */
static void joystick_test_active(int active);
static void navigation_show(unsigned page){
 if(page>=PAGE_COUNT)page=active_page;
 unsigned active=9;
 for(unsigned i=0;i<9;i++)if(top_pages[i]==page)active=i;
 if(page>=PAGE_NETWORK&&page<=PAGE_JOYSTICK)active=5;
 if(page==PAGE_COMPATIBILITY)active=7;
 for(unsigned i=0;i<9;i++)set(tab_buttons[i],MUIA_Selected,i==active);
 DoMethod(port_row,MUIM_Group_InitChange);set(port_row,MUIA_ShowMe,active==5);DoMethod(port_row,MUIM_Group_ExitChange);
 DoMethod(tool_row,MUIM_Group_InitChange);set(tool_row,MUIA_ShowMe,active==7);DoMethod(tool_row,MUIM_Group_ExitChange);
 if(active==5)SetAttrs(port_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,page-PAGE_NETWORK,TAG_DONE);
 if(active==7)SetAttrs(tool_choice,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,page==PAGE_COMPATIBILITY,TAG_DONE);
 active_page=page;ui_page_select(page);
 joystick_test_active(page==PAGE_JOYSTICK);if(page==PAGE_IO)serial_detect();
 set(page_heading,MUIA_Text_Contents,(ULONG)sections[page]);
 snprintf(context_text,sizeof(context_text),"Program: %s",selected>=0?(char*)val(title,MUIA_String_Contents):"No program selected");
 set(page_context,MUIA_Text_Contents,(ULONG)context_text);
}
static void display_help_update(void){const char *text;
 if(!scanline_help)return;
 if(val(system_choice,MUIA_Cycle_Active)==2)text="Scanlines\nUnavailable for disk-image / Windows\nsessions in the current runtime.";
 else if(!val(display,MUIA_Cycle_Active))text="Scanlines\nDisabled in windowed mode.\nUse Fullscreen with Show FPS off.";
 else if(val(fps,MUIA_Selected))text="Scanlines\nDisabled while Show FPS is on.\nTurn Show FPS off to choose a style.";
 else text="Scanlines\nClassic: black alternate lines.\nSoft: dim lines. Gradient: blended bands.";
 set(scanline_help,MUIA_Text_Contents,(ULONG)text);
}
static void display_controls(void){set(monochrome,MUIA_Disabled,val(machine,MUIA_Cycle_Active)!=PC_ADAPTER_HERCULES);set(window_size,MUIA_Disabled,val(display,MUIA_Cycle_Active)!=0);set(scanlines,MUIA_Disabled,val(system_choice,MUIA_Cycle_Active)==2||!dl_scanlines_available(val(display,MUIA_Cycle_Active),val(fps,MUIA_Selected)));display_help_update();}
static void system_controls(void){ULONG kind=val(system_choice,MUIA_Cycle_Active),booted=kind==1||kind==2;
 set(disk_image,MUIA_Disabled,kind<2);
 set(renderer,MUIA_Disabled,kind==2);set(presentation,MUIA_Disabled,kind==2);set(scanlines,MUIA_Disabled,kind==2||!dl_scanlines_available(val(display,MUIA_Cycle_Active),val(fps,MUIA_Selected)));
 set(scanlines,MUIA_ShortHelp,(ULONG)(kind==2?"Not supported by the disk-image / Windows runtime.":"Requires fullscreen with Show FPS off."));
 set(editor_pages[0],MUIA_Disabled,kind==2);set(editor_pages[1],MUIA_Disabled,kind==2);
 set(fg,MUIA_Disabled,booted);set(bg,MUIA_Disabled,booted);set(startup_mode[1],MUIA_Disabled,!booted);
 set(drawer,MUIA_Disabled,kind==1);set(browse_button,MUIA_Disabled,kind==1);set(open_drawer,MUIA_Disabled,kind==1);set(live,MUIA_Disabled,booted);display_help_update();
}
static Object *label(const char*s){return TextObject,MUIA_Text_Contents,(ULONG)s,End;}
static Object *fieldlabel(const char*s){return TextObject,MUIA_Font,ui_font(),MUIA_Text_PreParse,(ULONG)"\33r",MUIA_Text_Contents,(ULONG)s,MUIA_FixWidth,ui_compact?142:172,MUIA_HorizWeight,0,End;}
/* Equal text columns across both Display panels, scaled with the UI font. */
static Object *displaylabel(const char*s){return TextObject,MUIA_Font,ui_font(),MUIA_Text_Contents,(ULONG)s,MUIA_Text_PreParse,(ULONG)"\33r",MUIA_FixWidth,ui_compact?142:172,MUIA_HorizWeight,0,End;}
static Object *str(unsigned n){return StringObject,StringFrame,MUIA_Font,ui_font(),MUIA_String_MaxLen,n,End;}
static Object *cycle(const char**s){return CycleObject,MUIA_CycleChain,1,MUIA_Font,ui_font(),MUIA_Cycle_Entries,(ULONG)s,MUIA_HorizWeight,0,MUIA_FixWidth,ui_compact?190:240,End;}
/* Native register captions can clip with per-application fonts on MUI 3.8.
 * A compact selector drives the same page object and preserves its notifications. */
static struct {Object *choice,*pages;unsigned count;} subpages[8];
static unsigned subpage_count;
static Object *ui_pages(const char **titles,Object *pages){
 Object *choice=cycle(titles);unsigned n=0;while(titles[n])n++;
 DoMethod(choice,MUIM_Notify,MUIA_Cycle_Active,MUIV_EveryTime,pages,3,MUIM_Set,MUIA_Group_ActivePage,MUIV_TriggerValue);
 DoMethod(pages,MUIM_Notify,MUIA_Group_ActivePage,MUIV_EveryTime,choice,3,MUIM_NoNotifySet,MUIA_Cycle_Active,MUIV_TriggerValue);
 subpages[subpage_count].choice=choice;subpages[subpage_count].pages=pages;subpages[subpage_count++].count=n;
 return VGroup,MUIA_Group_Spacing,5,MUIA_Background,MUII_GroupBack,
  Child,HGroup,MUIA_VertWeight,0,Child,choice,Child,HSpace(0),End,
  Child,pages,End;
}
/* A fixed-size checkmark must not cap its whole form column's width. */
static Object *check_cell(Object **control){
 *control=CheckMark(FALSE);return HGroup,Child,*control,Child,HSpace(0),End;
}
static void notify(Object*o,ULONG attr,ULONG trigger,unsigned id){DoMethod(o,MUIM_Notify,attr,trigger,(ULONG)app,2,MUIM_Application_ReturnID,id);}
#include "paths.h"
static void path(char*out,const char*name){
 const char *folder=organised?dl_folder(name):NULL;
 strcpy(out,folder?installroot:appdir);
 if(folder&&*folder)AddPart(out,(STRPTR)folder,DL_PATH);
 AddPart(out,(STRPTR)name,DL_PATH);
}
static int paths_open(void){
 char runtime[DL_PATH];BPTR lock;
 if(!NameFromLock(GetProgramDir(),appdir,sizeof(appdir)))return 0;
 strcpy(installroot,appdir);strcpy(runtime,appdir);AddPart(runtime,"Runtime",sizeof(runtime));
 lock=Lock(runtime,ACCESS_READ);
 if(lock){UnLock(lock);strcpy(appdir,runtime);organised=1;}
 else if(!stricmp(FilePart(appdir),"Runtime")){*PathPart(installroot)=0;organised=2;}
 if(organised){const char *dirs[]={"Config","Logs","Cache","Snapshots"};
  for(unsigned i=0;i<4;i++){strcpy(runtime,installroot);AddPart(runtime,(STRPTR)dirs[i],sizeof(runtime));lock=Lock(runtime,ACCESS_READ);if(!lock)lock=CreateDir(runtime);if(!lock)return 0;UnLock(lock);}
 }
 return 1;
}
static int same_dir(const char*a,const char*b){BPTR x=Lock((STRPTR)a,ACCESS_READ),y=Lock((STRPTR)b,ACCESS_READ);int same=x&&y&&SameLock(x,y)==LOCK_SAME;if(x)UnLock(x);if(y)UnLock(y);return same;}
static int exists(const char*p){BPTR l=Lock((STRPTR)p,ACCESS_READ);if(l)UnLock(l);return !!l;}
static int save(void){char tmp[DL_PATH],bak[DL_PATH];path(tmp,"Launcher.tmp");path(bak,"Launcher.bak");if(!dl_library_write(tmp,&library))return 0;if(exists(configpath)){if(exists(bak)&&!DeleteFile(bak))return 0;if(!Rename(configpath,bak))return 0;}if(Rename(tmp,configpath))return 1;if(exists(bak))Rename(bak,configpath);return 0;}
static void editor_show(unsigned n,const char*s){struct editor*e=&editors[n];e->count=0;DoMethod(e->list,MUIM_List_Clear);while(*s&&e->count<128){unsigned j=0;while(*s&&*s!='\n'){if(*s!='\r'&&j<255)e->rows[e->count][j++]=*s;s++;}if(*s=='\n')s++;e->rows[e->count][j]=0;DoMethod(e->list,MUIM_List_InsertSingle,(ULONG)e->rows[e->count],MUIV_List_Insert_Bottom);e->count++;}set(e->line,MUIA_String_Contents,(ULONG)"");}
static int editor_read(unsigned n,char*out){struct editor*e=&editors[n];unsigned i;size_t used=0;for(i=0;i<e->count;i++){size_t len=strlen(e->rows[i]);if(used+len+2>=DL_TEXT)return 0;memcpy(out+used,e->rows[i],len);used+=len;out[used++]='\n';}out[used]=0;return 1;}
static int dl_read_text(const char*,char*);
static int conf_parse_editor(void){char text[DL_TEXT],error[160];
 if(!editor_read(2,text)){note("dosbox.conf is too large.");return 0;}
 if(!dc_parse(text,&conf,error,sizeof(error))){note(error);return 0;}return 1;
}
static int conf_save(void){char text[DL_TEXT],file[DL_PATH],tmp[DL_PATH],bak[DL_PATH];FILE*f;int ok;
 if(!conf_parse_editor()||!editor_read(2,text))return 0;
 path(file,"dosbox.conf");path(tmp,"dosbox.conf.tmp");path(bak,"dosbox.conf.bak");
 f=fopen(tmp,"wb");if(!f){note("Cannot write dosbox.conf.");return 0;}ok=fputs(text,f)!=EOF;if(fclose(f))ok=0;
 if(!ok){DeleteFile(tmp);note("Cannot write dosbox.conf.");return 0;}
 if(exists(file)){if(exists(bak)&&!DeleteFile(bak)){note("Cannot replace dosbox.conf backup.");return 0;}if(!Rename(file,bak)){note("Cannot back up dosbox.conf.");return 0;}}
 if(!Rename(tmp,file)){if(exists(bak))Rename(bak,file);note("Cannot save dosbox.conf.");return 0;}return 1;
}
static int conf_load(void){char text[DL_TEXT],file[DL_PATH];path(file,"dosbox.conf");
 if(exists(file)){if(!dl_read_text(file,text)){note("Cannot read dosbox.conf (maximum 4095 bytes).");return 0;}}
 else if(!dc_template(text,sizeof(text)))return 0;
 editor_show(2,text);return 1;
}
static int network_store(struct dn_config*);
static void network_show(const struct dn_config*);
static int network_options(const struct dl_profile*);
#include "snapshot_ui.h"
static int store_selection(void){char a[DL_TEXT],c[DL_TEXT];struct dl_profile*p;if(selected<0)return 1;if(!editor_read(0,a)||!editor_read(1,c)||!dl_text_valid(a)||!dl_text_valid(c)){note("Startup file is too long.");return 0;}p=&library.p[selected];if(!network_store(&p->network))return 0;p->category=val(category,MUIA_Cycle_Active);snprintf(p->title,sizeof(p->title),"%s",(char*)val(title,MUIA_String_Contents));snprintf(p->drive,sizeof(p->drive),"%s",(char*)val(drawer,MUIA_String_Contents));snprintf(p->program,sizeof(p->program),"%s",(char*)val(program,MUIA_String_Contents));p->paged_jit=val(paged_jit,MUIA_Selected);p->serial_mode=val(serial_mode,MUIA_Cycle_Active);snprintf(p->serial_host,sizeof(p->serial_host),"%s",(char*)val(serial_host,MUIA_String_Contents));p->serial_port=val(serial_port,MUIA_String_Integer);if(!serial_store(&p->serial))return 0;p->cpu_model=val(cpu_model,MUIA_Cycle_Active);p->vcpi=val(vcpi,MUIA_Selected);p->umb=val(umb,MUIA_Selected);p->joystick=val(joystick,MUIA_Selected);p->joy_buttons=val(joy_count,MUIA_Cycle_Active)+1;{unsigned j;for(j=0;j<4;j++)p->joy_keys[j]=val(joy_binding[j],MUIA_Cycle_Active);}p->extra_sound=val(extra_sound,MUIA_Cycle_Active);p->cycle_mode=val(cycle_mode,MUIA_Cycle_Active);p->ems=val(ems,MUIA_Selected);p->sound=val(soundcard,MUIA_Cycle_Active);p->speaker=val(pcspeaker,MUIA_Selected);p->helper=val(helper,MUIA_Selected);p->edited=val(startup_mode[0],MUIA_Cycle_Active);p->config_mode=val(startup_mode[1],MUIA_Cycle_Active);
 snprintf(p->auto_file,sizeof(p->auto_file),"%s",(char*)val(startup_file[0],MUIA_String_Contents));snprintf(p->config_file,sizeof(p->config_file),"%s",(char*)val(startup_file[1],MUIA_String_Contents));snprintf(p->cd_path,sizeof(p->cd_path),"%s",(char*)val(cd_path,MUIA_String_Contents));p->cd_mode=val(cd_mode,MUIA_Cycle_Active);p->midi=val(midi,MUIA_Cycle_Active);snprintf(p->midi_port,sizeof(p->midi_port),"%s",(char*)val(midi_port,MUIA_String_Contents));p->memory=1u<<val(memory,MUIA_Cycle_Active);p->machine=val(machine,MUIA_Cycle_Active);p->speed=val(speed,MUIA_Cycle_Active);p->fg=val(fg,MUIA_Cycle_Active);p->bg=val(bg,MUIA_Cycle_Active);p->live=val(live,MUIA_Cycle_Active);p->display=val(display,MUIA_Cycle_Active);p->size=val(window_size,MUIA_Cycle_Active);p->fps=val(fps,MUIA_Selected);p->scanlines=val(scanlines,MUIA_Cycle_Active);p->presentation=val(presentation,MUIA_Cycle_Active);p->monochrome=val(monochrome,MUIA_Cycle_Active);p->renderer=val(renderer,MUIA_Cycle_Active);p->system=val(system_choice,MUIA_Cycle_Active);snprintf(p->image,sizeof(p->image),"%s",p->system>=2?(char*)val(disk_image,MUIA_String_Contents):"");strcpy(p->autoexec,a);strcpy(p->configsys,c);return 1;}
static void show_selection(int n){struct dl_profile*p;if(n<0||(unsigned)n>=library.count)return;selected=n;library.last=n;snapshot_refresh();p=&library.p[n];SetAttrs(category,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,p->category,TAG_DONE);set(title,MUIA_String_Contents,(ULONG)p->title);set(drawer,MUIA_String_Contents,(ULONG)p->drive);set(program,MUIA_String_Contents,(ULONG)p->program);set(paged_jit,MUIA_Selected,p->paged_jit);set(serial_mode,MUIA_Cycle_Active,p->serial_mode);set(serial_host,MUIA_String_Contents,(ULONG)p->serial_host);set(serial_port,MUIA_String_Integer,p->serial_port);serial_show(&p->serial);set(cpu_model,MUIA_Cycle_Active,p->cpu_model);set(vcpi,MUIA_Selected,p->vcpi);set(umb,MUIA_Selected,p->umb);set(joystick,MUIA_Selected,p->joystick);set(joy_count,MUIA_Cycle_Active,p->joy_buttons-1);{unsigned j;for(j=0;j<4;j++)set(joy_binding[j],MUIA_Cycle_Active,p->joy_keys[j]);}joystick_controls();set(extra_sound,MUIA_Cycle_Active,p->extra_sound);set(cycle_mode,MUIA_Cycle_Active,p->cycle_mode);set(ems,MUIA_Selected,p->ems);set(soundcard,MUIA_Cycle_Active,p->sound);set(pcspeaker,MUIA_Selected,p->speaker);set(helper,MUIA_Selected,p->helper);set(startup_mode[0],MUIA_Cycle_Active,p->edited);set(startup_mode[1],MUIA_Cycle_Active,p->config_mode);set(startup_file[0],MUIA_String_Contents,(ULONG)p->auto_file);set(startup_file[1],MUIA_String_Contents,(ULONG)p->config_file);set(cd_mode,MUIA_Cycle_Active,p->cd_mode);set(cd_path,MUIA_String_Contents,(ULONG)p->cd_path);cd_controls();set(midi,MUIA_Cycle_Active,p->midi);set(midi_port,MUIA_String_Contents,(ULONG)p->midi_port);set(memory,MUIA_Cycle_Active,p->memory==32?5:p->memory==16?4:p->memory==8?3:p->memory==4?2:p->memory==2?1:0);set(machine,MUIA_Cycle_Active,p->machine);set(speed,MUIA_Cycle_Active,p->speed);set(fg,MUIA_Cycle_Active,p->fg);set(bg,MUIA_Cycle_Active,p->bg);set(live,MUIA_Cycle_Active,p->live);set(display,MUIA_Cycle_Active,p->display);set(window_size,MUIA_Cycle_Active,p->size);set(fps,MUIA_Selected,p->fps);SetAttrs(scanlines,MUIA_NoNotify,TRUE,MUIA_Cycle_Active,p->scanlines,TAG_DONE);set(presentation,MUIA_Cycle_Active,p->presentation);set(monochrome,MUIA_Cycle_Active,p->monochrome);set(renderer,MUIA_Cycle_Active,p->renderer);display_controls();set(disk_image,MUIA_String_Contents,(ULONG)p->image);set(system_choice,MUIA_Cycle_Active,p->system);editor_show(0,p->autoexec);editor_show(1,p->configsys);network_show(&p->network);system_controls();navigation_show(active_page);}
static void category_refresh(void){unsigned c,i;int row;
 set(snapshot_capture[0],MUIA_Disabled,selected<0);
 for(c=0;c<DL_CATEGORIES;c++){
  SetAttrs(category_lists[c],MUIA_NoNotify,TRUE,MUIA_List_Active,MUIV_List_Active_Off,TAG_DONE);
  DoMethod(category_lists[c],MUIM_List_Clear);row=0;
  for(i=0;i<library.count;i++)if(library.p[i].category==c){
   DoMethod(category_lists[c],MUIM_List_InsertSingle,(ULONG)library.p[i].title,MUIV_List_Insert_Bottom);
   if((int)i==selected)SetAttrs(category_lists[c],MUIA_NoNotify,TRUE,MUIA_List_Active,row,TAG_DONE);
   row++;
  }
  set(snapshot_capture[c+1],MUIA_Disabled,selected<0||library.p[selected].category!=c);
  set(category_run[c],MUIA_Disabled,selected<0||library.p[selected].category!=c);
  set(category_edit[c],MUIA_Disabled,selected<0||library.p[selected].category!=c);
  set(category_rename[c],MUIA_Disabled,selected<0||library.p[selected].category!=c);
  set(category_delete[c],MUIA_Disabled,c==DL_OS||selected<0||library.p[selected].category!=c);
 }
}
static void refresh(void){unsigned i;busy=1;DoMethod(list,MUIM_List_Clear);for(i=0;i<library.count;i++)DoMethod(list,MUIM_List_InsertSingle,(ULONG)library.p[i].title,MUIV_List_Insert_Bottom);if(library.count){if(library.last>=library.count)library.last=0;SetAttrs(list,MUIA_NoNotify,TRUE,MUIA_List_Active,library.last,TAG_DONE);show_selection(library.last);}else{selected=-1;snapshot_refresh();}category_refresh();navigation_show(active_page);busy=0;}
static int select_profile(int n){if(n<0||(unsigned)n>=library.count)return 0;if(n==selected)return 1;if(!store_selection())return 0;show_selection(n);note(library.p[n].title);SetAttrs(list,MUIA_NoNotify,TRUE,MUIA_List_Active,n,TAG_DONE);category_refresh();return 1;}
static Object *category_page(unsigned c){return VGroup,UI_PAGE,
 Child,HGroup,Child,program_views[c+1]=program_list_new(&category_lists[c]),Child,snapshot_panel(c+1),End,
 Child,HGroup,Child,category_run[c]=ui_button("\33bLaunch"),Child,category_edit[c]=ui_button("Edit"),Child,category_rename[c]=ui_button("Rename..."),Child,category_delete[c]=delete_button(),Child,HSpace(0),End,End;}
#include "delete_ui.h"
/* Rename only the library label; executables, images and save data stay put. */
static void rename_profile(void){
 enum {ID_RENAME_OK=710,ID_RENAME_CANCEL};
 Object *dialog,*name,*ok,*cancel;ULONG signals,id;int finished=0;
 char text[64];
 if(selected<0||!store_selection())return;
 dialog=WindowObject,MUIA_Window_Title,(ULONG)"Rename",MUIA_Window_CloseGadget,TRUE,MUIA_Window_Activate,TRUE,
  MUIA_Window_SizeGadget,FALSE,MUIA_Window_Width,360,
  WindowContents,VGroup,UI_PAGE,
   Child,name=str(sizeof(text)),
   Child,HGroup,Child,ok=ui_button("Rename"),Child,cancel=ui_button("Cancel"),Child,HSpace(0),End,End,End;
 if(!dialog){note("Cannot open Rename.");return;}
 DoMethod(app,OM_ADDMEMBER,(ULONG)dialog);
 SetAttrs(name,MUIA_CycleChain,1,MUIA_String_Contents,(ULONG)library.p[selected].title,TAG_DONE);
 notify(ok,MUIA_Pressed,FALSE,ID_RENAME_OK);notify(name,MUIA_String_Acknowledge,MUIV_EveryTime,ID_RENAME_OK);
 notify(cancel,MUIA_Pressed,FALSE,ID_RENAME_CANCEL);notify(dialog,MUIA_Window_CloseRequest,TRUE,ID_RENAME_CANCEL);
 set(win,MUIA_Window_Sleep,TRUE);set(dialog,MUIA_Window_Open,TRUE);set(dialog,MUIA_Window_ActiveObject,(ULONG)name);
 if(val(dialog,MUIA_Window_Open))ActivateWindow((struct Window*)val(dialog,MUIA_Window_Window));
 while(!finished&&val(dialog,MUIA_Window_Open)){
  id=DoMethod(app,MUIM_Application_NewInput,(ULONG)&signals);
  if(id==ID_RENAME_OK){
   char *end;snprintf(text,sizeof(text),"%s",(char*)val(name,MUIA_String_Contents));
   end=text+strlen(text);while(end>text&&end[-1]==' ')*--end=0;
   if(*text&&strspn(text," ")<strlen(text)&&dl_plain(text)){
    strcpy(library.p[selected].title,text);refresh();
    note(save()?"Renamed.":"Could not save name. Use Save settings.");finished=1;
   }else MUI_RequestA(app,dialog,0,"Rename","OK","Enter a name.",NULL);
  }else if(id==ID_RENAME_CANCEL||id==(ULONG)MUIV_Application_ReturnID_Quit)finished=1;
  if(!finished&&!id&&signals&&(Wait(signals|SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C))finished=1;
 }
 set(dialog,MUIA_Window_Open,FALSE);DoMethod(app,OM_REMMEMBER,(ULONG)dialog);MUI_DisposeObject(dialog);set(win,MUIA_Window_Sleep,FALSE);program_list_focus();
}
static int browse(char*out,int onlydrawer,int saving,const char*caption){struct FileRequester*r;int ok=0;set(app,MUIA_Application_Sleep,TRUE);r=AllocAslRequestTags(ASL_FileRequest,ASLFR_TitleText,(ULONG)caption,ASLFR_InitialDrawer,(ULONG)(selected>=0?library.p[selected].drive:appdir),ASLFR_DrawersOnly,onlydrawer,ASLFR_DoSaveMode,saving,TAG_DONE);if(r){if(AslRequestTags(r,TAG_DONE)&&strlen(r->fr_Drawer)<DL_PATH){strcpy(out,r->fr_Drawer);ok=onlydrawer||AddPart(out,r->fr_File,DL_PATH);}FreeAslRequest(r);}set(app,MUIA_Application_Sleep,FALSE);return ok;}
static void add(void){char p[DL_PATH];struct dl_profile*x;if(library.count==DL_MAX){note("Program list is full.");return;}if(!browse(p,0,0,"Add DOS program"))return;if(!store_selection())return;x=&library.p[library.count];dl_profile_default(x);x->ems=x->sound=1;x->memory=8;snprintf(x->program,sizeof(x->program),"%s",FilePart(p));snprintf(x->title,sizeof(x->title),"%s",FilePart(p));*PathPart(p)=0;strcpy(x->drive,p);library.last=library.count++;refresh();note(save()?"Program added.":"Could not save program list.");}
static int copy_helper(const char*drive){char source[DL_PATH],dest[DL_PATH];FILE*a,*b;unsigned char data[1024];size_t n;int ok=1;path(source,"LOADFIX.COM");strcpy(dest,drive);if(!AddPart(dest,"LOADFIX.COM",sizeof(dest)))return 0;if(exists(dest))return 1;a=fopen(source,"rb");if(!a)return 0;b=fopen(dest,"wb");if(!b){fclose(a);return 0;}while((n=fread(data,1,sizeof(data),a))>0)if(fwrite(data,1,n,b)!=n){ok=0;break;}if(ferror(a))ok=0;fclose(a);if(fclose(b))ok=0;if(!ok)DeleteFile(dest);return ok;}
#include "cd_ui.h"
#include "disk_ui.h"
static int hdd_available(void){char image[DL_PATH];BPTR lock;
 path(image,"Disks/DOS622.IMG");lock=Lock(image,EXCLUSIVE_LOCK);
 if(!lock){note("MS-DOS disk unavailable; eject it from Workbench first.");return 0;}
 UnLock(lock);return 1;
}
#include "startup_ui.h"
static unsigned network_requested,network_running,network_busy;
static void network_poll(void);
static void network_live_event(unsigned);
static int network_live_begin(void);
static void network_live_end(void);
static void loading_begin(void);
static void loading_end(void);
static int loading_poll(void);
#include "memory_ui.h"
static int developer_options(void){char frame[24];unsigned profile,handoff,poll;
 active_runtime=NULL;if(!conf_save())return 0;
 active_trace=dc_get(&conf,DC_TRACE,val(dev_trace,MUIA_Selected));active_break=dc_get(&conf,DC_BREAK,val(dev_break,MUIA_Cycle_Active));
 profile=dc_get(&conf,DC_PROFILE,val(dev_profile,MUIA_Selected));handoff=dc_get(&conf,DC_HANDOFF,val(dev_handoff,MUIA_Cycle_Active));poll=dc_get(&conf,DC_POLL,val(dev_poll,MUIA_Cycle_Active));
 if(conf.set[DC_FRAME])snprintf(frame,sizeof(frame),"%u",conf.value[DC_FRAME]);else snprintf(frame,sizeof(frame),"%s",(char*)val(dev_frame,MUIA_String_Contents));
 if(!dl_dev_tools(dev_arguments,sizeof(dev_arguments),active_trace,active_break,frame,profile,handoff,poll)){note("Breakpoint frame must be 1 to 10000000.");return 0;}return 1;
}
static int conf_profile(const struct dl_profile*p){char error[180];
 if(!dc_apply(&conf,p,&effective_profile,error,sizeof(error))){note(error);return 0;}
 active_runtime=dc_runtime(&conf,&effective_profile,active_trace,active_break,val(mem_enabled,MUIA_Selected),error,sizeof(error));
 if(!active_runtime){note(error);return 0;}return network_options(&effective_profile);
}
static const char *developer_runtime(const char *normal){return active_runtime?active_runtime:normal;}
static void conf_log(BPTR log,const struct dl_session*s){
 static const char*cores[]={"auto","normal","dynamic"};
 FPrintf(log,"CONFIG core=%s runtime=%s cycles=%lu memory=%lu\n",cores[dc_get(&conf,DC_CORE,0)],active_runtime?active_runtime:"default",s->cycles,s->memory);Flush(log);
}
static void open_document(const char *name,const char *missing){
 char p[DL_PATH],q[DL_PATH*2+3],cmd[DL_PATH*2+64];const char *viewer;
 path(p,name);
 if(!exists(p)){note(missing);return;}
 viewer=exists("SYS:Utilities/MultiView")?"SYS:Utilities/MultiView":
        exists("C:MultiView")?"C:MultiView":
        exists("SYS:System/MultiView")?"SYS:System/MultiView":NULL;
 if(!viewer){note("MultiView is required to open this document.");return;}
 if(dl_quote(q,sizeof(q),p)){snprintf(cmd,sizeof(cmd),"%s %s",viewer,q);if(SystemTags(cmd,SYS_Asynch,TRUE,NP_StackSize,16384,TAG_DONE)<0)note("Could not open the document viewer.");}
}
static void developer_log(void){open_document(last_log,"No completed log yet.");}
#include "network_ui.h"
static void launch_msdos(const struct dl_profile*p,unsigned mode,const char*doscommand){
 struct dl_session s;char session[DL_PATH],player[DL_PATH],qp[DL_PATH*2+3],qs[DL_PATH*2+3],cmd[DL_PATH*6+1200];BPTR log;LONG rc=20;int changed=0;
 if(mode==4){note("Use Run command with the batch file's DOS path.");return;}
 {char runtime[DL_PATH];path(runtime,developer_runtime(dl_profile_player(p)));if(!exists(runtime)){note("Selected DOSBox runtime is missing.");return;}}
 if(!hdd_available())return;
 dl_defaults(&s);path(s.drive,"Disks");s.system=1;s.terminal=1;s.live=1;
 s.memory=p->memory;s.machine=p->machine;s.cycles=dc_get(&conf,DC_CYCLES,dl_profile_cycles(p));
 s.fg=p->fg;s.bg=p->bg;s.display=p->display;s.size=p->size;s.fps=p->fps;s.midi=p->midi;strcpy(s.midi_port,p->midi_port);s.cd_mode=p->cd_mode;strcpy(s.cd_path,p->cd_path);
 if(!startup_prepare(p,&changed))return;
 if(mode==0||mode==2)snprintf(s.command,sizeof(s.command),"%s%s",mode==0&&p->helper?"LOADFIX ":"",doscommand);
 path(session,"Launch.session");path(player,developer_runtime(dl_profile_player(p)));
 if(!save()||!dl_session_write(session,&s)||!dl_quote(qp,sizeof(qp),player)||!dl_quote(qs,sizeof(qs),session)){note("Could not save launch settings.");goto finish;}
 snprintf(cmd,sizeof(cmd),"%s --session %s%s%s%s%s%s%s%s",qp,qs,dl_hardware_args(p),dl_compat_args(p),dl_scanline_args(p),dl_presentation_args(p->presentation),dl_mono_args(p->monochrome),dev_arguments,net_arguments);last_log="LastRun.log";path(player,last_log);log=Open(player,MODE_NEWFILE);
 if(!log){note("Cannot open session log.");goto finish;}
 conf_log(log,&s);rc=player_run(cmd,log);Close(log);DeleteFile(session);set(win,MUIA_Window_Open,TRUE);note(rc==0?"Session finished.":"MS-DOS failed; see LastRun.log.");
finish:if(changed&&!startup_finish())note("Startup restore failed; originals remain in the DOS disk backups.");
}
static void launch_image(const struct dl_profile*p,unsigned mode,const char*command){
 struct dl_session s;char file[DL_PATH],session[DL_PATH],player[DL_PATH],qp[DL_PATH*2+3],qs[DL_PATH*2+3],cmd[DL_PATH*6+1200];BPTR lock,log;LONG rc;
 if(mode==3||mode==4){note("Disk startup files run from the image.");return;}
 if(!dl_join(file,sizeof(file),p->drive,p->image))return;lock=Lock(file,EXCLUSIVE_LOCK);
 if(!lock){note("Disk image unavailable; eject it from Workbench first.");return;}UnLock(lock);
 path(player,developer_runtime("ZZDosBox-Windows"));if(!exists(player)){note("ZZDosBox-Windows runtime is missing.");return;}
 dl_defaults(&s);strcpy(s.drive,p->drive);strcpy(s.image,p->image);s.system=2;s.terminal=s.live=1;
 s.memory=p->memory;s.machine=p->machine;s.cycles=dc_get(&conf,DC_CYCLES,dl_profile_cycles(p));
 s.fg=p->fg;s.bg=p->bg;s.display=p->display;s.size=p->size;s.fps=p->fps;s.midi=p->midi;strcpy(s.midi_port,p->midi_port);
 s.cd_mode=p->cd_mode;strcpy(s.cd_path,p->cd_path);if(mode==0||mode==2)snprintf(s.command,sizeof(s.command),"%s%s",mode==0&&p->helper?"LOADFIX ":"",command);
 path(session,"Launch.session");if(!save()||!dl_session_write(session,&s)||!dl_quote(qp,sizeof(qp),player)||!dl_quote(qs,sizeof(qs),session)){note("Cannot save image session.");return;}
 snprintf(cmd,sizeof(cmd),"%s --session %s%s%s%s%s",qp,qs,dl_hardware_args(p),dl_compat_args(p),dl_mono_args(p->monochrome),dev_arguments);last_log="LastImage.log";path(file,last_log);log=Open(file,MODE_NEWFILE);if(!log){DeleteFile(session);note("Cannot open session log.");return;}
 conf_log(log,&s);rc=player_run(cmd,log);Close(log);DeleteFile(session);set(win,MUIA_Window_Open,TRUE);note(rc==0?"Session finished.":"Image session failed; see LastImage.log.");
}
static void launch_embedded(struct dl_profile*p,unsigned mode,const char*script){
 struct dl_session s;char boot[DL_PATH],bootname[16],session[DL_PATH],player[DL_PATH],qp[DL_PATH*2+3],qs[DL_PATH*2+3],cmd[DL_PATH*6+1200];FILE*f;unsigned i;LONG rc;BPTR log;const char*doscommand=mode==0?p->program:mode==2?(char*)val(command,MUIA_String_Contents):mode==4?script:"";int withhelper=mode==0&&p->helper;
 {char runtime[DL_PATH];path(runtime,developer_runtime(dl_profile_player(p)));if(!exists(runtime)){note("Selected DOSBox runtime is missing.");return;}}
 if(!shared_directory(p->drive)){note("DOS drive unavailable. Insert and mount its card or select another folder.");return;}
 if(p->network.enabled&&!network_prepare(p->drive,&p->network))return;
 if(!welcome_support(p->drive)){note("Cannot install ZZHELLO2.COM; check for a conflicting file.");return;}
 if(p->edited==2&&!dl_read_text(p->auto_file,p->autoexec)){note("Cannot read selected AUTOEXEC.BAT.");return;}
 if(withhelper&&(strchr(doscommand,' ')||strchr(doscommand,'\t'))){note("LOADFIX currently accepts one program filename.");return;}
 if(withhelper&&!copy_helper(p->drive)){note("Could not install LOADFIX.COM in the program drawer.");return;}
 for(i=0;i<1000;i++){snprintf(bootname,sizeof(bootname),"ZZL%04u.BAT",i);strcpy(boot,p->drive);if(!AddPart(boot,bootname,sizeof(boot)))return;if(!exists(boot))break;}
 if(i==1000){note("No free startup filename.");return;}
 f=fopen(boot,"wb");if(!f){note("Program drawer must be writable.");return;}
 {int ok=fputs("@echo off\r\nZZHELLO2.COM\r\n",f)!=EOF;
 if(ok&&p->network.enabled)ok=dn_start(f,&p->network);
 if(ok)ok=dl_boot(f,p,doscommand,1,withhelper);
 if(ok&&p->network.enabled)ok=fputs("goto ZZNETEND\r\n:ZZNETFAIL\r\necho Network setup failed\r\n:ZZNETEND\r\n",f)!=EOF;
 if(fclose(f))ok=0;if(!ok){DeleteFile(boot);note("Invalid or oversized startup command.");return;}}
 dl_defaults(&s);strcpy(s.drive,p->drive);strcpy(s.command,bootname);s.memory=p->memory;s.machine=p->machine;s.cycles=dc_get(&conf,DC_CYCLES,dl_profile_cycles(p));s.fg=p->fg;s.bg=p->bg;s.live=p->live;s.display=p->display;s.size=p->size;s.fps=p->fps;s.midi=p->midi;strcpy(s.midi_port,p->midi_port);s.cd_mode=p->cd_mode;strcpy(s.cd_path,p->cd_path);s.terminal=mode!=0||!*doscommand;
 path(session,"Launch.session");path(player,developer_runtime(dl_profile_player(p)));if(!save()||!dl_session_write(session,&s)||!dl_quote(qp,sizeof(qp),player)||!dl_quote(qs,sizeof(qs),session)){DeleteFile(boot);note("Could not save launch settings.");return;}
 snprintf(cmd,sizeof(cmd),"%s --session %s%s%s%s%s%s%s%s",qp,qs,dl_hardware_args(p),dl_compat_args(p),dl_scanline_args(p),dl_presentation_args(p->presentation),dl_mono_args(p->monochrome),dev_arguments,net_arguments);last_log="LastRun.log";path(player,last_log);log=Open(player,MODE_NEWFILE);if(!log){DeleteFile(boot);note("Cannot open session log.");return;}
 conf_log(log,&s);rc=player_run(cmd,log);Close(log);DeleteFile(boot);DeleteFile(session);set(win,MUIA_Window_Open,TRUE);note(rc==0?"Session finished.":"Session failed; see LastRun.log.");
}
static void launch(unsigned mode,const char*script){struct dl_profile*p;const char*doscommand;
 if(!developer_options())return;
 if(selected<0){note("Add a program first.");return;}if(!store_selection())return;p=&library.p[selected];if(!dl_profile_valid(p)){note("Check settings; text and background must differ.");return;}if(!conf_profile(p))return;p=&effective_profile;
 if(FindPort("Sixies.ARM.Debug.Owner")||FindPort("ZZDOS_DISK_CREATE")){note("Another ARM application or disk creator is running.");return;}
 {char text[128];snprintf(text,sizeof(text),"Launching: %s",p->title);note(text);}
 doscommand=mode==0?p->program:mode==2?(char*)val(command,MUIA_String_Contents):mode==4?script:"";
 if(p->system==2){launch_image(p,mode,doscommand);return;}
 if(p->system==1){launch_msdos(p,mode,doscommand);return;}
 if(p->system==3){char image[DL_PATH];static struct dl_profile mounted;
  if(!dl_join(image,sizeof(image),p->drive,p->image)||!disk_image_control("mount",image)){note("Cannot mount the DOSBox C: image. Close its files first.");return;}
  mounted=*p;mounted.system=0;*mounted.image=0;strcpy(mounted.drive,"ZZIMAGE:");
  if(!mounted.edited){if(!dl_read_text("ZZIMAGE:AUTOEXEC.BAT",mounted.autoexec)){disk_image_control("eject",image);note("Cannot read the image AUTOEXEC.BAT.");return;}mounted.edited=1;}
  launch_embedded(&mounted,mode,script);
  if(!disk_image_control("eject",image))note("Session ended; eject the image from Disks before moving it.");return;
 }
 launch_embedded(p,mode,script);
}

static Object *conf_page(void){Object *add,*replace,*remove,*up,*down,*load,*export,*reset,*check;struct editor*e=&editors[2];Object*o=VGroup,
 Child,ListviewObject,MUIA_Listview_List,e->list=ListObject,MUIA_Font,ui_code_font(),InputListFrame,MUIA_List_ConstructHook,MUIV_List_ConstructHook_String,MUIA_List_DestructHook,MUIV_List_DestructHook_String,End,End,
 Child,e->line=str(256),Child,HGroup,Child,add=ui_button("Add"),Child,replace=ui_button("Replace"),Child,remove=ui_button("Delete"),Child,up=ui_button("Up"),Child,down=ui_button("Down"),Child,HSpace(0),End,
 Child,HGroup,Child,load=ui_button("Open..."),Child,export=ui_button("Save as..."),Child,reset=ui_button("Defaults"),Child,check=ui_button("Validate"),Child,HSpace(0),End,End;
 set(add,MUIA_UserData,ID_EDITOR+33);set(replace,MUIA_UserData,ID_EDITOR+34);set(remove,MUIA_UserData,ID_EDITOR+35);set(up,MUIA_UserData,ID_EDITOR+36);set(down,MUIA_UserData,ID_EDITOR+37);set(load,MUIA_UserData,ID_EDITOR+38);set(export,MUIA_UserData,ID_EDITOR+39);set(reset,MUIA_UserData,ID_EDITOR+40);set(check,MUIA_UserData,ID_CONF_VALIDATE);return o;
}
static Object *editor_page(unsigned n){Object *add,*replace,*remove,*up,*down,*load,*export,*reset,*view;struct editor*e=&editors[n];Object*o=VGroup,
 Child,ColGroup(2),Child,fieldlabel("Use"),Child,HGroup,Child,startup_mode[n]=cycle(startup_choices),Child,HSpace(0),End,Child,fieldlabel("File"),Child,startup_file[n]=str(DL_PATH),End,
 Child,view=ListviewObject,MUIA_Listview_List,e->list=ListObject,MUIA_Font,ui_code_font(),InputListFrame,MUIA_List_ConstructHook,MUIV_List_ConstructHook_String,MUIA_List_DestructHook,MUIV_List_DestructHook_String,End,End,
 Child,e->line=str(256),Child,HGroup,Child,add=ui_button("Add"),Child,replace=ui_button("Replace"),Child,remove=ui_button("Delete"),Child,up=ui_button("Up"),Child,down=ui_button("Down"),Child,HSpace(0),End,
 Child,HGroup,Child,load=ui_button("Choose file..."),Child,export=ui_button("Save as..."),Child,reset=ui_button("Default"),Child,HSpace(0),End,End;
 /* Notifications are installed after the Application object exists. */
 set(add,MUIA_UserData,ID_EDITOR+n*16+1);set(replace,MUIA_UserData,ID_EDITOR+n*16+2);set(remove,MUIA_UserData,ID_EDITOR+n*16+3);set(up,MUIA_UserData,ID_EDITOR+n*16+4);set(down,MUIA_UserData,ID_EDITOR+n*16+5);set(load,MUIA_UserData,ID_EDITOR+n*16+6);set(export,MUIA_UserData,ID_EDITOR+n*16+7);set(reset,MUIA_UserData,ID_EDITOR+n*16+8);
 (void)view;return o;
}
static void editor_action(unsigned n,unsigned action){struct editor*e=&editors[n];LONG at=(LONG)val(e->list,MUIA_List_Active);char text[DL_TEXT],p[DL_PATH];const char*line=(char*)val(e->line,MUIA_String_Contents);unsigned i;FILE*f;
 if(action==0){if(at>=0&&(unsigned)at<e->count)set(e->line,MUIA_String_Contents,(ULONG)e->rows[at]);return;}
 if(action==1){if(e->count>=128){note("Too many lines.");return;}snprintf(e->rows[e->count++],256,"%s",line);at=e->count-1;}
 if(action==2&&at>=0&&(unsigned)at<e->count)snprintf(e->rows[at],256,"%s",line);
 if(action==3&&at>=0&&(unsigned)at<e->count){memmove(e->rows[at],e->rows[at+1],(--e->count-at)*256);at=-1;}
 if((action==4||action==5)&&at>=0&&(unsigned)at<e->count){int to=at+(action==4?-1:1);if(to>=0&&(unsigned)to<e->count){char temp[256];strcpy(temp,e->rows[at]);strcpy(e->rows[at],e->rows[to]);strcpy(e->rows[to],temp);at=to;}}
 if(action==6){if(!browse(p,0,0,n==2?"Open dosbox.conf":n?"Choose CONFIG.SYS":"Choose AUTOEXEC.BAT"))return;if(!dl_read_text(p,text)){note("Cannot read a plain ASCII startup file (maximum 4095 bytes).");return;}editor_show(n,text);if(n==2)return;set(startup_file[n],MUIA_String_Contents,(ULONG)p);set(startup_mode[n],MUIA_Cycle_Active,2);return;}
 if(action==7){int ok;if(!editor_read(n,text)||!browse(p,0,1,n==2?"Export dosbox.conf":n?"Export CONFIG.SYS":"Export AUTOEXEC.BAT"))return;if(exists(p)&&!MUI_Request(app,win,0,"Replace file?","_Replace|_Cancel","%s",p))return;f=fopen(p,"wb");if(!f){note("Cannot write file.");return;}ok=dl_dos_text(f,text);if(fclose(f))ok=0;note(ok?"File exported.":"Write failed.");return;}
 if(action==8){if(n==2){if(dc_template(text,sizeof(text)))editor_show(2,text);return;}if(startup_read_default(n,text)){editor_show(n,text);set(startup_mode[n],MUIA_Cycle_Active,0);}else note("Cannot read default startup file.");return;}
 if(n<2&&action>=1&&action<=5)set(startup_mode[n],MUIA_Cycle_Active,1);
 DoMethod(e->list,MUIM_List_Clear);for(i=0;i<e->count;i++)DoMethod(e->list,MUIM_List_InsertSingle,(ULONG)e->rows[i],MUIV_List_Insert_Bottom);if(at>=0)set(e->list,MUIA_List_Active,at);
}
/* Find action buttons through group children, without allocating hook state. */
static void wire(Object*o){struct List*children=NULL;Object*child;APTR state;ULONG id=val(o,MUIA_UserData);if(id)notify(o,MUIA_Pressed,FALSE,id);get(o,MUIA_Group_ChildList,&children);if(children){state=children->lh_Head;while((child=NextObject(&state)))wire(child);}}
static const char *disk_tabs[]={"Disk images","Shared folders / CD-ROM","Floppies",NULL};
static const char *bootlabels[]={"MS-DOS hard disk","DOS boot disk","Setup disk 1","Setup disk 2","Setup disk 3","Supplemental tools",NULL};
static const char *bootfiles[]={"DOS622.IMG","DOSBOOT.IMG","DISK1.IMG","DISK2.IMG","DISK3.IMG","SUPPDISK.IMG"};
static void boot_disk(void){
 struct dl_session s;struct dl_profile base;const struct dl_profile*p;char player[DL_PATH],session[DL_PATH],qp[DL_PATH*2+3],qs[DL_PATH*2+3],cmd[DL_PATH*6+1200];unsigned n=val(bootdisk,MUIA_Cycle_Active);BPTR log;LONG rc;
 if(n>=6||!store_selection()||!developer_options())return;
 if(FindPort("Sixies.ARM.Debug.Owner")||FindPort("ZZDOS_DISK_CREATE")){note("Another ARM application or disk creator is running.");return;}
 if(selected>=0)base=library.p[selected];else{dl_profile_default(&base);strcpy(base.title,"Boot disk");path(base.drive,"Disks");}
 base.system=1;*base.image=0;if(!conf_profile(&base))return;p=&effective_profile;
 if(!n){launch_msdos(p,1,"");return;}
 if(conf.set[DC_AUTO_MODE]||conf.set[DC_AUTO_FILE]||conf.set[DC_CONFIG_MODE]||conf.set[DC_CONFIG_FILE]||(conf.set[DC_LOADFIX]&&p->helper)){note("Floppy boots use startup files stored on the floppy.");return;}
 path(player,developer_runtime(dl_profile_player(p)));if(!exists(player)){note("Selected DOSBox runtime is missing.");return;}
 dl_defaults(&s);path(s.drive,"Disks");s.memory=p->memory;s.machine=p->machine;s.cycles=dc_get(&conf,DC_CYCLES,dl_profile_cycles(p));s.display=p->display;s.size=p->size;s.fps=p->fps;s.fg=p->fg;s.bg=p->bg;s.midi=p->midi;strcpy(s.midi_port,p->midi_port);s.cd_mode=p->cd_mode;strcpy(s.cd_path,p->cd_path);
 path(session,"Launch.session");if(!dl_session_write(session,&s)||!dl_quote(qp,sizeof(qp),player)||!dl_quote(qs,sizeof(qs),session)){note("Cannot save boot session.");return;}
 snprintf(cmd,sizeof(cmd),"%s --session %s --boot %s%s%s%s%s%s%s",qp,qs,bootfiles[n],dl_hardware_args(p),dl_compat_args(p),dl_scanline_args(p),dl_presentation_args(p->presentation),dl_mono_args(p->monochrome),dev_arguments);last_log="LastBoot.log";path(player,last_log);log=Open(player,MODE_NEWFILE);if(!log){DeleteFile(session);note("Cannot open boot log.");return;}
 conf_log(log,&s);rc=player_run(cmd,log);Close(log);DeleteFile(session);set(win,MUIA_Window_Open,TRUE);note(rc==0?"Session finished.":"Boot failed; see LastBoot.log.");
}
#include "io_ui.h"
#include "audio_detect.h"
#define ZZCLOCK_PATH (organised==1?"Runtime/ZZClock":"ZZClock")
#include "../../common/zzclock/mui.h"
#include "compatibility_ui.h"
#include "scroll_pages.h"
static int build(void){Object *about_button,*changelog_panel,*log_clear,*add,*remove,*rename,*save_button,*run,*term,*execute,*auto_run,*script,*mount_disks,*eject_disks,*boot_button,*cd_check,*cd_workbench_button,*audio_check,*dev_log,*root;
 style_open();
 tab_row=HGroup,MUIA_Group_Spacing,2,MUIA_VertWeight,0,End;
 for(unsigned i=0;i<9;i++){tab_buttons[i]=ui_button(top_tabs[i]);DoMethod(tab_row,OM_ADDMEMBER,(ULONG)tab_buttons[i]);}
 DoMethod(tab_row,OM_ADDMEMBER,(ULONG)HSpace(0));
 viewport_class=MUI_CreateCustomClass(NULL,MUIC_Virtgroup,NULL,0,(APTR)viewport_dispatch);if(!viewport_class)return 0;
 joy_diagram_class=MUI_CreateCustomClass(NULL,MUIC_Area,NULL,sizeof(struct joy_diagram_data),(APTR)joy_diagram_dispatch);if(!joy_diagram_class)return 0;
 P96Base=OpenLibrary("Picasso96API.library",2);if(!P96Base)return 0;
 snapshot_class=MUI_CreateCustomClass(NULL,MUIC_Area,NULL,0,(APTR)snapshot_dispatch);if(!snapshot_class)return 0;
 hover_help_class=MUI_CreateCustomClass(NULL,MUIC_Text,NULL,sizeof(struct hover_help_data),(APTR)hover_help_dispatch);if(!hover_help_class)return 0;
 program_list_class=MUI_CreateCustomClass(NULL,MUIC_Listview,NULL,sizeof(struct program_list_data),(APTR)program_list_dispatch);if(!program_list_class)return 0;
 app=ApplicationObject,MUIA_Application_Title,(ULONG)"ZZDosBox",MUIA_Application_Base,(ULONG)UI_BASE,MUIA_Application_Version,(ULONG)"$VER: ZZDosBox Launcher " ZZ_LAUNCHER_VERSION " (" ZZ_LAUNCHER_DATE ")",
 SubWindow,win=WindowObject,MUIA_Window_Title,(ULONG)UI_TITLE,MUIA_Window_ID,ui_compact?0x5a444c36:0x5a444c35,MUIA_Window_Width,ui_layout.width,MUIA_Window_Height,ui_layout.height,
 MUIA_Window_LeftEdge,MUIV_Window_LeftEdge_Centered,MUIA_Window_TopEdge,MUIV_Window_TopEdge_Centered,
 WindowContents,root=VGroup,MUIA_Font,ui_font(),MUIA_Background,(ULONG)UI_LIGHT_BACKGROUND,MUIA_Group_Spacing,4,InnerSpacing(4,4),
 Child,HGroup,
 Child,VGroup,MUIA_FixWidth,ui_compact?104:128,MUIA_Group_Spacing,6,
  Child,VGroup,GroupFrame,MUIA_VertWeight,0,
  Child,label("Library"),
  Child,navigation_view=ListviewObject,MUIA_CycleChain,1,MUIA_FixHeight,100,MUIA_Listview_ScrollerPos,MUIV_Listview_ScrollerPos_None,
   MUIA_Listview_List,navigation=ListObject,MUIA_Font,ui_font(),InputListFrame,
    MUIA_List_MinLineHeight,20,MUIA_List_SourceArray,(ULONG)library_tabs,End,End,
  Child,save_button=ui_button("Save settings"),End,Child,VSpace(0),End,
 Child,VGroup,MUIA_Group_Spacing,4,
  Child,HGroup,MUIA_VertWeight,0,
   Child,page_heading=TextObject,MUIA_Font,ui_title_font(),MUIA_Text_SetMin,FALSE,MUIA_Text_PreParse,(ULONG)"\33b",MUIA_Text_Contents,(ULONG)"Library",End,
   Child,page_context=TextObject,MUIA_Font,ui_font(),MUIA_Text_PreParse,(ULONG)"\33r",MUIA_Text_SetMin,FALSE,MUIA_Text_Contents,(ULONG)"",End,
   Child,about_button=BodychunkObject,MUIA_FixWidth,ABOUT_WIDTH,MUIA_FixHeight,ABOUT_HEIGHT,
    InnerSpacing(0,0),MUIA_InputMode,MUIV_InputMode_RelVerify,MUIA_CycleChain,TRUE,
    MUIA_Bitmap_Width,ABOUT_WIDTH,MUIA_Bitmap_Height,ABOUT_HEIGHT,MUIA_Bodychunk_Depth,4,
    MUIA_Bodychunk_Body,(ULONG)about_body,MUIA_Bodychunk_Compression,0,MUIA_Bodychunk_Masking,0,
    MUIA_Bitmap_SourceColors,(ULONG)about_colours,MUIA_Bitmap_Transparent,0,End,End,
  Child,tab_row,
  Child,port_row=HGroup,MUIA_ShowMe,FALSE,MUIA_VertWeight,0,Child,label("Ports"),Child,HGroup,Child,port_choice=cycle(port_tabs),Child,HSpace(0),End,Child,HSpace(0),End,
  Child,tool_row=HGroup,MUIA_ShowMe,FALSE,MUIA_VertWeight,0,Child,label("Tools"),Child,HGroup,Child,tool_choice=cycle(tool_tabs),Child,HSpace(0),End,Child,HSpace(0),End,
  Child,main_pages=VGroup,GroupFrame,MUIA_Background,MUII_GroupBack,MUIA_FillArea,TRUE,InnerSpacing(ui_compact?2:10,ui_compact?2:10),
 Child,program_tabs=PageGroup,MUIA_Font,ui_font(),
 Child,VGroup,UI_PAGE,
  Child,HGroup,Child,program_views[0]=program_list_new(&list),Child,snapshot_panel(0),End,
  Child,HGroup,Child,add=ui_button("Add program..."),Child,rename=ui_button("Rename..."),Child,remove=delete_button(),Child,HSpace(0),End,
  Child,ui_section("Program",ColGroup(2),UI_CARD,Child,fieldlabel("Name"),Child,title=str(64),Child,fieldlabel("Category"),Child,HGroup,Child,category=cycle(categories),Child,HSpace(0),End,Child,fieldlabel("DOSBox C:"),Child,HGroup,Child,drawer=str(DL_PATH),Child,browse_button=ui_button("Browse..."),Child,HSpace(0),End,Child,fieldlabel("Program"),Child,program=str(128),End),
  Child,HGroup,Child,helper=CheckMark(FALSE),Child,label("Low-memory compatibility (LOADFIX)"),End,
  Child,HGroup,Child,run=ui_button("\33bLaunch"),Child,open_drawer=ui_button("Open C: drawer"),Child,HSpace(0),End,End,
 Child,category_page(DL_GAMES),Child,category_page(DL_APPLICATIONS),Child,category_page(DL_OS),End,
 Child,ui_pages(terminal_tabs,terminal_reg=PageGroup,
 Child,VGroup,UI_PAGE,Child,ui_section("DOS session",ColGroup(2),UI_CARD,Child,fieldlabel("DOS"),Child,HGroup,Child,system_choice=cycle(systems),Child,HSpace(0),End,Child,fieldlabel("Disk image"),Child,disk_image=str(13),Child,fieldlabel("Text"),Child,HGroup,Child,fg=cycle(colours),Child,HSpace(0),End,Child,fieldlabel("Background"),Child,HGroup,Child,bg=cycle(colours),Child,HSpace(0),End,End),
  Child,HGroup,Child,command=str(128),Child,execute=ui_button("Run command"),Child,HSpace(0),End,
  Child,HGroup,Child,term=ui_button("Open terminal"),Child,auto_run=ui_button("Run AUTOEXEC"),Child,script=ui_button("Run script..."),Child,HSpace(0),End,
  Child,VSpace(0),End,
 Child,editor_pages[0]=editor_page(0),
 Child,VGroup,Child,label("CONFIG.SYS applies to MS-DOS 6.22."),Child,editor_pages[1]=editor_page(1),End,
 Child,VGroup,Child,ColGroup(2),Child,fieldlabel("Source"),Child,HGroup,Child,cd_mode=cycle(cd_choices),Child,HSpace(0),End,Child,fieldlabel("Path / device"),Child,HGroup,Child,cd_path=str(DL_PATH),Child,cd_browse=ui_button("Browse..."),Child,HSpace(0),End,End,
  Child,label("D: - read-only ISO9660 data CD"),
  Child,HGroup,Child,cd_workbench_button=ui_button("Use Workbench CD..."),Child,cd_check=ui_button("Check CD-ROM"),Child,HSpace(0),End,
  Child,label("IDE, SCSI and USB: mount the disc in Workbench first.\nSelect the program, choose its CD, then launch. Keep the disc inserted."),Child,VSpace(0),End,
 End),
 Child,VGroup,
  Child,ui_section("Emulated PC",ColGroup(2),UI_CARD,Child,fieldlabel("CPU model"),Child,HGroup,Child,cpu_model=cycle(cpu_models),Child,HSpace(0),End,Child,fieldlabel("Paged JIT (experimental)"),Child,check_cell(&paged_jit),Child,fieldlabel("Guest RAM"),Child,HGroup,Child,memory=cycle(memories),Child,HSpace(0),End,Child,fieldlabel("EMS expanded RAM"),Child,check_cell(&ems),Child,fieldlabel("VCPI services"),Child,check_cell(&vcpi),Child,fieldlabel("Upper memory (UMB)"),Child,check_cell(&umb),Child,fieldlabel("Cycle control"),Child,HGroup,Child,cycle_mode=cycle(cycle_modes),Child,HSpace(0),End,Child,fieldlabel("CPU cycles"),Child,HGroup,Child,speed=cycle(speeds),Child,HSpace(0),End,Child,fieldlabel("Session"),Child,HGroup,Child,live=cycle(lengths),Child,HSpace(0),End,End),Child,VSpace(0),End,
 Child,VGroup,UI_PAGE,
  Child,ui_section("Screen",ColGroup(2),UI_CARD,MUIA_VertWeight,0,
   Child,displaylabel("Display"),Child,HGroup,Child,display=cycle(displays),Child,HSpace(0),End,
   Child,displaylabel("Window size"),Child,HGroup,Child,window_size=cycle(sizes),Child,HSpace(0),End,
   Child,displaylabel("Video adapter"),Child,HGroup,Child,machine=cycle(machines),Child,HSpace(0),End,End),
  Child,ui_section("Rendering",ColGroup(2),UI_CARD,MUIA_VertWeight,0,
   Child,displaylabel("Renderer"),Child,HGroup,Child,renderer=cycle(renderer_choices),Child,HSpace(0),End,
   Child,displaylabel("Presentation"),Child,HGroup,Child,presentation=cycle(presentation_choices),Child,HSpace(0),End,
   Child,displaylabel("Monochrome colour"),Child,HGroup,Child,monochrome=cycle(mono_choices),Child,HSpace(0),End,
   Child,displaylabel("Scanlines"),Child,HGroup,Child,scanlines=cycle(scanline_choices),Child,HSpace(0),End,
   Child,displaylabel("Show FPS"),Child,check_cell(&fps),End),
  Child,scanline_help=label("Scanlines require fullscreen with Show FPS off."),Child,VSpace(0),End,
 Child,VGroup,
  Child,ui_section("PC sound card",ColGroup(2),UI_CARD,Child,fieldlabel("Sound card"),Child,HGroup,Child,soundcard=cycle(soundcards),Child,HSpace(0),End,Child,fieldlabel("Additional card"),Child,HGroup,Child,extra_sound=cycle(extra_sounds),Child,HSpace(0),End,Child,fieldlabel("PC speaker / beep"),Child,check_cell(&pcspeaker),Child,fieldlabel("Resources"),Child,label("220h / IRQ 7 / DMA 1; 16-bit DMA 5"),Child,fieldlabel("Output"),Child,label("AHI unit 0 - 32 kHz stereo"),End),
  Child,ui_section("MIDI output",ColGroup(2),UI_CARD,Child,fieldlabel("MIDI"),Child,HGroup,Child,midi=cycle(midi_choices),Child,HSpace(0),End,Child,fieldlabel("CAMD output"),Child,midi_port=str(64),End),
  Child,ui_section("Drivers",VGroup,UI_CARD,Child,audio_camd=label("CAMD: unchecked"),Child,audio_ahi=label("AHI: unchecked"),Child,audio_ax=label("ZZ9000AX: unchecked"),Child,HGroup,Child,audio_check=ui_button("Check audio drivers"),Child,HSpace(0),End,End),Child,VSpace(0),End,
 Child,network_page(),
 Child,io_page(),
 Child,joystick_page(),
 Child,ui_pages(disk_tabs,PageGroup,
  Child,disk_image_page(),
  Child,VGroup,UI_PAGE,Child,shared_page(),
   Child,ui_section("CD-ROM",HGroup,UI_CARD,Child,disk_cd_settings=ui_button("CD-ROM settings..."),Child,label("Use a Workbench disc or ISO as D:"),End),Child,VSpace(0),End,
  Child,VGroup,UI_PAGE,
   Child,ui_section("Boot image",HGroup,UI_CARD,Child,HGroup,Child,bootdisk=cycle(bootlabels),Child,HSpace(0),End,Child,boot_button=ui_button("Boot"),Child,HSpace(0),End),
   Child,ui_section("Floppy disks",HGroup,UI_CARD,Child,mount_disks=ui_button("Mount floppies"),Child,eject_disks=ui_button("Eject floppies"),Child,HSpace(0),End),Child,VSpace(0),End,
 End),
 Child,VGroup,
  Child,label("Development only: diagnostics affect performance."),
  Child,HGroup,Child,mem_enabled=CheckMark(FALSE),Child,label("Memory tools (experimental)"),End,
  Child,ui_pages(developer_tabs,PageGroup,Child,VGroup,UI_PAGE,
  Child,ColGroup(2),
  Child,fieldlabel("Trace logging"),Child,check_cell(&dev_trace),
  Child,fieldlabel("CPU / video profiling"),Child,check_cell(&dev_profile),
  Child,fieldlabel("Frame breakpoint"),Child,HGroup,Child,dev_break=cycle(break_choices),Child,HSpace(0),End,
  Child,fieldlabel("Frame number"),Child,dev_frame=str(9),
  Child,fieldlabel("Display handoff"),Child,HGroup,Child,dev_handoff=cycle(handoff_choices),Child,HSpace(0),End,
  Child,fieldlabel("Host polling"),Child,HGroup,Child,dev_poll=cycle(poll_choices),Child,HSpace(0),End,End,
  Child,HGroup,Child,dev_log=ui_button("Open log"),Child,HSpace(0),End,Child,VSpace(0),End,
  Child,memory_page(),Child,conf_page(),End),End,
 Child,compat_page(),
 Child,VGroup,UI_PAGE,Child,label("DosBox ZZ9000 project"),Child,label(ZZ_LAUNCHER_VERSION " - AmigaOS - 32-bit"),Child,label("DOSBox / libretro contributors"),Child,label("XACP / Xanxi - ZZ9000 Cortex-A9"),Child,label("MUI - Stefan Stuntz"),Child,label("TinyGL - Fabrice Bellard and contributors"),Child,label("Development: Codex assisted, Amiga-Bridge MCP"),
  Child,changelog_panel=ui_section("Changelog",VGroup,UI_CARD,Child,ListviewObject,MUIA_CycleChain,1,MUIA_Listview_Input,FALSE,
   MUIA_Listview_List,FloattextObject,ReadListFrame,MUIA_Font,ui_font(),
    MUIA_Floattext_Text,(ULONG)dl_changelog_text,End,End,End),End,
 Child,VGroup,Child,zzclock_panel(),Child,VSpace(0),End,
 End,End,End,
 Child,VGroup,GroupFrame,MUIA_VertWeight,0,MUIA_Group_Spacing,2,
  Child,ListviewObject,MUIA_Listview_Input,FALSE,MUIA_FixHeight,ui_compact?40:48,
   MUIA_Listview_List,loglist=ListObject,ReadListFrame,MUIA_Font,ui_code_font(),
    MUIA_List_ConstructHook,MUIV_List_ConstructHook_String,MUIA_List_DestructHook,MUIV_List_DestructHook_String,End,End,
  Child,HGroup,Child,log_clear=ui_button("Clear"),Child,HSpace(0),End,End,
 Child,HGroup,InnerSpacing(2,0),
  Child,status=TextObject,MUIA_Text_SetMin,FALSE,MUIA_Text_Contents,(ULONG)"",End,
  Child,TextObject,MUIA_HorizWeight,0,MUIA_Text_SetMax,TRUE,MUIA_Text_PreParse,(ULONG)"\33r",MUIA_Text_Contents,(ULONG)"Rev " ZZ_LAUNCHER_VERSION,End,
  Child,temperature_text=TextObject,MUIA_HorizWeight,0,MUIA_FixWidthTxt,(ULONG)"ZZ9000: 150.0 C",MUIA_Text_PreParse,(ULONG)"\33r",MUIA_Text_Contents,(ULONG)"ZZ9000: n/a",MUIA_ShortHelp,(ULONG)"ZZ9000 Zynq chip temperature. Updates every two seconds while the launcher is active.",End,End,End,End,End;
 if(changelog_panel)set(changelog_panel,MUIA_VertWeight,100);
 if(!app)return 0;
 zzclock_wire(app);
 if(!ui_scroll_pages(main_pages))return 0;
 set(about_button,MUIA_ShortHelp,(ULONG)"About ZZDosBox");
 set(log_clear,MUIA_FixWidth,52);
 for(unsigned i=0;i<9;i++)notify(tab_buttons[i],MUIA_Pressed,FALSE,ID_TOP_TAB+i);
 notify(port_choice,MUIA_Cycle_Active,MUIV_EveryTime,ID_PORT_TAB);
 notify(tool_choice,MUIA_Cycle_Active,MUIV_EveryTime,ID_TOOL_TAB);
 notify(about_button,MUIA_Pressed,FALSE,ID_ABOUT);
 notify(log_clear,MUIA_Pressed,FALSE,ID_LOG_CLEAR);
 SetAttrs(navigation,MUIA_NoNotify,TRUE,MUIA_List_Active,0,TAG_DONE);
 set(port_choice,MUIA_MaxWidth,280);set(tool_choice,MUIA_MaxWidth,280);
 notify(navigation,MUIA_List_Active,MUIV_EveryTime,ID_NAVIGATE);
 notify(serial_mode,MUIA_Cycle_Active,MUIV_EveryTime,ID_SERIAL_CHANGE);
 notify(serial_baud,MUIA_String_Acknowledge,MUIV_EveryTime,ID_SERIAL_CHANGE);
 for(unsigned i=0;i<4;i++)set(joy_binding[i],MUIA_FixWidth,110);
 notify(joy_count,MUIA_Cycle_Active,MUIV_EveryTime,ID_JOY_COUNT);
 notify(program_tabs,MUIA_Group_ActivePage,MUIV_EveryTime,ID_PROGRAM_TAB);
 memory_ui_init();compat_init();network_init();
 set(cpu_model,MUIA_ShortHelp,(ULONG)"Guest CPU instruction model; not a physical-PC speed rating.");
 set(memory,MUIA_ShortHelp,(ULONG)"16/32 MB guest RAM selects Expanded, which owns 64 MB of ZZ9000 RAM.");
 set(paged_jit,MUIA_ShortHelp,(ULONG)"Experimental register-only paging JIT. Memory, stack and x87 instructions still use the interpreter.");
 set(vcpi,MUIA_ShortHelp,(ULONG)"Embedded-DOS VCPI services; requires EMS. Booted DOS uses its own drivers.");
 set(umb,MUIA_ShortHelp,(ULONG)"Upper-memory allocation for embedded DOS; does not install EMM386 or enable DOS=HIGH.");
 set(joystick,MUIA_ShortHelp,(ULONG)"Maps physical Amiga port 2 (lowlevel index 1) to a DOS two-axis, two-button gameport.");
 set(speed,MUIA_ShortHelp,(ULONG)"Fixed cycles per emulated millisecond. High values can slow game timing and disrupt sound. dosbox.conf overrides this choice.");
 set(cycle_mode,MUIA_ShortHelp,(ULONG)"Auto adjusts up to 10000; Max up to 100000. Manual cycle keys take over for this session.");
 set(extra_sound,MUIA_ShortHelp,(ULONG)"GUS: 240h IRQ5 DMA3. CMS/Tandy require Sound Blaster off. Output uses AHI.");
 set(serial_mode,MUIA_ShortHelp,(ULONG)"COM1 TCP, basic TCP modem or experimental physical Amiga serial driver. Embedded DOS only; NE2000/IPX must be off.");
 {unsigned c;for(c=0;c<DL_CATEGORIES+1;c++)notify(snapshot_capture[c],MUIA_Pressed,FALSE,ID_CAPTURE);}
 {unsigned c;for(c=0;c<DL_CATEGORIES;c++){notify(category_lists[c],MUIA_List_Active,MUIV_EveryTime,ID_CAT_SELECT+c);notify(category_run[c],MUIA_Pressed,FALSE,ID_CAT_RUN+c);notify(category_edit[c],MUIA_Pressed,FALSE,ID_CAT_EDIT+c);notify(category_rename[c],MUIA_Pressed,FALSE,ID_CAT_RENAME+c);notify(category_delete[c],MUIA_Pressed,FALSE,ID_CAT_DELETE+c);}}
 notify(category,MUIA_Cycle_Active,MUIV_EveryTime,ID_CATEGORY);
 set(dev_frame,MUIA_String_Contents,(ULONG)"1");set(dev_frame,MUIA_Disabled,TRUE);
 set(dev_break,MUIA_ShortHelp,(ULONG)"Cooperative presentation checkpoints, not instruction breakpoints. Continue, Next frame or Stop when paused.");
 set(dev_trace,MUIA_ShortHelp,(ULONG)"Requires the matching Trace runtime. Developer options reset when the launcher closes.");
 set(dev_frame,MUIA_ShortHelp,(ULONG)"Presented frames, counted from 1. Adaptive skipped frames are excluded.");
 notify(dev_break,MUIA_Cycle_Active,MUIV_EveryTime,ID_DEV_CHANGE);
 notify(dev_log,MUIA_Pressed,FALSE,ID_DEV_LOG);
 set(disk_image,MUIA_ShortHelp,(ULONG)"Image filename inside the selected C: drawer. Edit its startup files from DOS.");
 set(renderer,MUIA_ShortHelp,(ULONG)"A9 software OpenGL subset. No GLSL shaders.");

 notify(win,MUIA_Window_CloseRequest,TRUE,MUIV_Application_ReturnID_Quit);notify(list,MUIA_List_Active,MUIV_EveryTime,ID_SELECT);
 notify(rename,MUIA_Pressed,FALSE,ID_RENAME);notify(add,MUIA_Pressed,FALSE,ID_ADD);notify(remove,MUIA_Pressed,FALSE,ID_REMOVE);notify(run,MUIA_Pressed,FALSE,ID_RUN);notify(save_button,MUIA_Pressed,FALSE,ID_SAVE);notify(term,MUIA_Pressed,FALSE,ID_TERM);notify(execute,MUIA_Pressed,FALSE,ID_COMMAND);notify(auto_run,MUIA_Pressed,FALSE,ID_AUTO);notify(script,MUIA_Pressed,FALSE,ID_SCRIPT);notify(browse_button,MUIA_Pressed,FALSE,ID_BROWSE_DRAWER);
 disk_ui_wire();
 notify(boot_button,MUIA_Pressed,FALSE,ID_BOOT_DISK);
 notify(audio_check,MUIA_Pressed,FALSE,ID_AUDIO_CHECK);
 notify(cd_workbench_button,MUIA_Pressed,FALSE,ID_CD_WORKBENCH);
 notify(cd_mode,MUIA_Cycle_Active,MUIV_EveryTime,ID_CD_MODE);notify(cd_browse,MUIA_Pressed,FALSE,ID_CD_BROWSE);notify(cd_check,MUIA_Pressed,FALSE,ID_CD_CHECK);
 notify(terminal_reg,MUIA_Group_ActivePage,MUIV_EveryTime,ID_TERMPAGE);
 notify(startup_mode[0],MUIA_Cycle_Active,MUIV_EveryTime,ID_STARTMODE);notify(startup_mode[1],MUIA_Cycle_Active,MUIV_EveryTime,ID_STARTMODE);
 notify(display,MUIA_Cycle_Active,MUIV_EveryTime,ID_DISPLAY);notify(machine,MUIA_Cycle_Active,MUIV_EveryTime,ID_DISPLAY);notify(fps,MUIA_Selected,MUIV_EveryTime,ID_DISPLAY);
 notify(system_choice,MUIA_Cycle_Active,MUIV_EveryTime,ID_SYSTEM);
 notify(open_drawer,MUIA_Pressed,FALSE,ID_OPEN_DRAWER);notify(mount_disks,MUIA_Pressed,FALSE,ID_MOUNT_DISKS);notify(eject_disks,MUIA_Pressed,FALSE,ID_EJECT_DISKS);
 wire(root);notify(editors[2].line,MUIA_String_Acknowledge,MUIV_EveryTime,ID_EDITOR+34);notify(editors[2].list,MUIA_List_Active,MUIV_EveryTime,ID_EDITOR+32);notify(editors[0].list,MUIA_List_Active,MUIV_EveryTime,ID_EDITOR);notify(editors[1].list,MUIA_List_Active,MUIV_EveryTime,ID_EDITOR+16);return 1;
}
#include "splash.h"
static void seed(void){const char*dirs[]={"KEEN6","VETTE","ELITE"},*titles[]={"Commander Keen 6","Vette","Elite"},*programs[]={"KEEN6C.EXE","VETTE.EXE","ELITE.EXE"};char parent[DL_PATH];unsigned i;strcpy(parent,appdir);*PathPart(parent)=0;
 {struct dl_profile*p=&library.p[library.count];dl_profile_default(p);p->category=DL_OS;strcpy(p->title,"DOS hard drive");strcpy(p->drive,parent);AddPart(p->drive,"Drives/C",DL_PATH);if(exists(p->drive))library.count++;}
 for(i=0;i<3;i++){struct dl_profile*p=&library.p[library.count];dl_profile_default(p);p->category=DL_GAMES;strcpy(p->title,titles[i]);strcpy(p->drive,parent);AddPart(p->drive,organised?"Games/Library":"Shell/Games",DL_PATH);AddPart(p->drive,(STRPTR)dirs[i],DL_PATH);strcpy(p->program,programs[i]);p->helper=i!=0;if(exists(p->drive))library.count++;}}
#ifdef ZZ_UI_LAYOUT_PROBE
#include "../../../tests/amiga/dosbox/launcher_layout_probe.h"
#endif
static int __attribute__((noinline)) launcher_main(void){ULONG signals,id;int running=1,rc=20;struct MsgPort*owner=NULL;char p[DL_PATH];
 if(FindPort(UI_OWNER))return 0;owner=CreateMsgPort();if(!owner)return 20;owner->mp_Node.ln_Name=UI_OWNER;AddPort(owner);
 if(!paths_open())goto done;path(configpath,"Launcher.cfg");
 if(exists(configpath)){if(!dl_library_read(configpath,&library)){puts("Invalid Launcher.cfg; restore Launcher.bak. No changes made.");goto done;}}else seed();
 {unsigned i;int found=0;path(p,"Disks/DOS622.IMG");
  for(i=0;i<library.count;i++)if(library.p[i].system)found=1;
  if(!found&&library.count<DL_MAX&&exists(p)){struct dl_profile*q=&library.p[library.count];dl_profile_default(q);strcpy(q->title,"MS-DOS 6.22");path(q->drive,"Disks");q->system=1;q->category=DL_OS;q->memory=8;library.last=library.count++;}
 }
 MUIMasterBase=OpenLibrary("muimaster.library",15);AslBase=OpenLibrary("asl.library",38);WorkbenchBase=OpenLibrary("workbench.library",44);KeymapBase=OpenLibrary("keymap.library",37);if(!MUIMasterBase||!AslBase||!WorkbenchBase||!KeymapBase){puts("MUI 3.8 or later is required.");goto done;}
 disk_choices_init();if(!build())goto done;temperature_init();if(!conf_load())goto done;refresh();if(!startup_splash()){rc=0;goto done;}SetAttrs(win,MUIA_Window_Width,ui_layout.width,MUIA_Window_Height,ui_layout.height,MUIA_Window_Open,TRUE,TAG_DONE);if(!val(win,MUIA_Window_Open))goto done;program_list_focus();note("ZZDosBox " ZZ_LAUNCHER_VERSION);note("Library loaded. Ready.");
#ifdef ZZ_UI_LAYOUT_PROBE
 rc=layout_probe();goto done;
#endif
 while(running){ui_scroll_update();temperature_poll();joystick_test_poll();mem_poll();id=DoMethod(app,MUIM_Application_NewInput,(ULONG)&signals);
  {const char *msg=zzclock_event(id,mem_busy);if(msg){note(msg);id=0;}}
  switch(id){case (ULONG)MUIV_Application_ReturnID_Quit:if(mem_busy){note("Wait for the pending memory request.");break;}if(!store_selection())break;if(!conf_save())break;if(!save()){note("Cannot save settings.");break;}running=0;break;
  case ID_SERIAL_CHANGE:serial_controls();break;
  case ID_SERIAL_INTERNAL:set(serial_device,MUIA_String_Contents,(ULONG)"serial.device");set(serial_unit,MUIA_String_Integer,0);set(serial_mode,MUIA_Cycle_Active,3);serial_controls();break;
  case ID_SERIAL_USB:serial_detect();if(*serial_usb_name){set(serial_device,MUIA_String_Contents,(ULONG)serial_usb_name);set(serial_unit,MUIA_String_Integer,0);set(serial_mode,MUIA_Cycle_Active,3);serial_controls();}break;
  case ID_SERIAL_DETECT:serial_detect();break;
  case ID_NAVIGATE:{unsigned n=val(navigation,MUIA_List_Active);if(n<=DL_CATEGORIES){set(program_tabs,MUIA_Group_ActivePage,n);navigation_show(PAGE_LOAD);note(library_tabs[n]);}break;}
  case ID_PORT_TAB:navigation_show(PAGE_NETWORK+val(port_choice,MUIA_Cycle_Active));note(sections[active_page]);break;
  case ID_TOOL_TAB:navigation_show(val(tool_choice,MUIA_Cycle_Active)?PAGE_COMPATIBILITY:PAGE_DEVELOPER);note(sections[active_page]);break;
  case ID_ABOUT:navigation_show(PAGE_ABOUT);break;
  case ID_LOG_CLEAR:DoMethod(loglist,MUIM_List_Clear);loglines=0;break;
  case ID_JOY_COUNT:joystick_controls();break;
  case ID_PROGRAM_TAB:SetAttrs(navigation,MUIA_NoNotify,TRUE,MUIA_List_Active,val(program_tabs,MUIA_Group_ActivePage),TAG_DONE);program_list_focus();break;
  case ID_SELECT:if(!busy){int n=(LONG)val(list,MUIA_List_Active);if(n!=selected&&!select_profile(n))SetAttrs(list,MUIA_NoNotify,TRUE,MUIA_List_Active,selected,TAG_DONE);}break;
  case ID_CATEGORY:if(!busy&&selected>=0&&library.p[selected].category!=val(category,MUIA_Cycle_Active)){if(store_selection()){refresh();note(save()?"":"Could not save category.");}}break;
  case ID_RENAME:rename_profile();break;
  case ID_ADD:add();break;case ID_REMOVE:delete_profile();break;
  case ID_SAVE:if(!store_selection()||!conf_save())break;note(save()?"Settings saved.":"Could not save settings.");refresh();break;
  case ID_CAPTURE:case ID_RUN:launch(0,NULL);break;case ID_TERM:launch(1,NULL);break;case ID_COMMAND:launch(2,NULL);break;case ID_AUTO:launch(3,NULL);break;
  case ID_SCRIPT:if(browse(p,0,0,"Select DOS batch file")){char dir[DL_PATH];strcpy(dir,p);*PathPart(dir)=0;store_selection();if(selected>=0&&same_dir(dir,library.p[selected].drive))launch(4,FilePart(p));else note("Choose a batch file inside the selected C: drawer.");}break;
  case ID_DEV_CHANGE:set(dev_frame,MUIA_Disabled,!val(dev_break,MUIA_Cycle_Active));break;
  case ID_DEV_LOG:developer_log();break;
  case ID_COMPAT_FILTER:compat_filter();break;
  case ID_COMPAT_SELECT:compat_select();break;
  case ID_COMPAT_REPORT:compat_open();break;
  case ID_CONF_VALIDATE:if(conf_parse_editor())note("dosbox.conf is valid.");break;
  case ID_DISPLAY:display_controls();system_controls();break;
  case ID_STARTMODE:{unsigned i;for(i=0;i<2;i++)set(startup_file[i],MUIA_Disabled,val(startup_mode[i],MUIA_Cycle_Active)!=2);}break;
  case ID_TERMPAGE:{unsigned n=val(terminal_reg,MUIA_Group_ActivePage);if((n==1||n==2)&&val(system_choice,MUIA_Cycle_Active)!=2&&!val(startup_mode[n-1],MUIA_Cycle_Active)){char text[DL_TEXT];if(startup_read_default(n-1,text))editor_show(n-1,text);else note("Cannot read default startup file.");}}break;
  case ID_CD_WORKBENCH:cd_workbench();break;
  case ID_CD_SETTINGS:navigation_show(PAGE_TERMINAL);set(terminal_reg,MUIA_Group_ActivePage,3);break;
  case ID_CD_MODE:cd_controls();break;
  case ID_CD_BROWSE:if(val(cd_mode,MUIA_Cycle_Active)==2)cd_workbench();else if(browse(p,0,0,"Choose ISO image"))set(cd_path,MUIA_String_Contents,(ULONG)p);break;
  case ID_CD_CHECK:{unsigned n=val(cd_mode,MUIA_Cycle_Active);ULONG count;if(!n){note("Choose a CD-ROM source.");break;}set(app,MUIA_Application_Sleep,TRUE);count=db_cd_host_open(n,(char*)val(cd_path,MUIA_String_Contents));db_cd_host_close();set(app,MUIA_Application_Sleep,FALSE);note(count?"CD-ROM ready.":"Cannot read an ISO9660 data CD from that source.");}break;
  case ID_AUDIO_CHECK:audio_detect();break;
  case ID_SYSTEM:system_controls();break;
  case ID_OPEN_DRAWER:if(selected>=0)disk_open_drawer((STRPTR)val(drawer,MUIA_String_Contents));break;
  case ID_SHARED_BROWSE:case ID_SHARED_CREATE:case ID_SHARED_USE:case ID_SHARED_OPEN:shared_action(id);break;
  case ID_MOUNT_HD:case ID_EJECT_HD:case ID_OPEN_HD:case ID_DISKS:case ID_DISK_SELECT:case ID_DISK_BROWSE:case ID_DISK_CREATE:disk_action(id);break;
  case ID_BOOT_DISK:boot_disk();break;
  case ID_MOUNT_DISKS:case ID_EJECT_DISKS:{char quoted[DL_PATH*2+3],cmd[DL_PATH*2+32];path(p,id==ID_MOUNT_DISKS?"Disks/Mount-DOS-Disks":"Disks/Eject-DOS-Disks");if(dl_quote(quoted,sizeof(quoted),p)){LONG result;snprintf(cmd,sizeof(cmd),"Execute %s",quoted);set(app,MUIA_Application_Sleep,TRUE);result=SystemTags(cmd,SYS_Input,0,SYS_Asynch,FALSE,NP_StackSize,16384,TAG_DONE);set(app,MUIA_Application_Sleep,FALSE);note(result==0?(id==ID_MOUNT_DISKS?"Disks mounted in Workbench.":"Disks ejected."):"Disk action failed.");}break;}
  case ID_BROWSE_DRAWER:if(browse(p,1,0,"Select C: drawer"))set(drawer,MUIA_String_Contents,(ULONG)p);break;
  default:if(id>=ID_TOP_TAB&&id<ID_TOP_TAB+9){navigation_show(top_pages[id-ID_TOP_TAB]);note(sections[active_page]);break;}if(id>=ID_NET_MODE&&id<=ID_NET_GUIDE){network_action(id);break;}if(id>=ID_CAT_SELECT&&id<ID_CAT_SELECT+DL_CATEGORIES){unsigned c=id-ID_CAT_SELECT;if(!busy)select_profile(dl_category_index(&library,c,(LONG)val(category_lists[c],MUIA_List_Active)));break;}
  if(id>=ID_CAT_DELETE&&id<ID_CAT_DELETE+DL_CATEGORIES){unsigned c=id-ID_CAT_DELETE;if(select_profile(dl_category_index(&library,c,(LONG)val(category_lists[c],MUIA_List_Active))))delete_profile();break;}
  if(id>=ID_CAT_RENAME&&id<ID_CAT_RENAME+DL_CATEGORIES){unsigned c=id-ID_CAT_RENAME;if(select_profile(dl_category_index(&library,c,(LONG)val(category_lists[c],MUIA_List_Active))))rename_profile();break;}
  if((id>=ID_CAT_RUN&&id<ID_CAT_RUN+DL_CATEGORIES)||(id>=ID_CAT_EDIT&&id<ID_CAT_EDIT+DL_CATEGORIES)){unsigned c=id>=(unsigned)ID_CAT_EDIT?id-ID_CAT_EDIT:id-ID_CAT_RUN;int n=dl_category_index(&library,c,(LONG)val(category_lists[c],MUIA_List_Active));if(select_profile(n)){if(id>=ID_CAT_EDIT){navigation_show(PAGE_LOAD);set(program_tabs,MUIA_Group_ActivePage,0);}else launch(0,NULL);}break;}
  if(id>=ID_MEM_PAUSE&&id<=ID_MEM_STOP){mem_action(id);break;}if(id>=ID_EDITOR&&id<ID_EDITOR+48)editor_action((id-ID_EDITOR)/16,(id-ID_EDITOR)%16);break;}
  if(running&&!id&&signals){if(Wait(signals|temperature_signal()|joystick_test_signal()|SIGBREAKF_CTRL_C|(mem_replies?1ul<<mem_replies->mp_SigBit:0))&SIGBREAKF_CTRL_C){if(!mem_busy&&store_selection()&&conf_save()&&save())running=0;}}
 }rc=0;
done:temperature_close();joystick_test_active(0);compat_store_close(&compat_database);if(mem_replies)DeleteMsgPort(mem_replies);if(app)MUI_DisposeObject(app);if(viewport_class)MUI_DeleteCustomClass(viewport_class);if(joy_diagram_class)MUI_DeleteCustomClass(joy_diagram_class);if(program_list_class)MUI_DeleteCustomClass(program_list_class);if(hover_help_class)MUI_DeleteCustomClass(hover_help_class);if(snapshot_class)MUI_DeleteCustomClass(snapshot_class);if(P96Base)CloseLibrary(P96Base);if(KeymapBase)CloseLibrary(KeymapBase);style_close();if(WorkbenchBase)CloseLibrary(WorkbenchBase);if(AslBase)CloseLibrary(AslBase);if(MUIMasterBase)CloseLibrary(MUIMasterBase);if(owner){RemPort(owner);DeleteMsgPort(owner);}return rc;
}

/* Keep the entry frame small: reject undersized CLI stacks before entering
 * the MUI code, whose nested launch/save frames need more than 16 KiB. */
int main(void){
 struct Task*t=FindTask(NULL);
 if((ULONG)t->tc_SPUpper-(ULONG)t->tc_SPLower<65536){puts("ZZDosBox Launcher requires Stack 65536.");return 20;}
 return launcher_main();
}
