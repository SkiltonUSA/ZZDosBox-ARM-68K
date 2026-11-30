/* Native startup/loading panels are painted before loading begins. */
#include <devices/timer.h>
#include <intuition/intuitionbase.h>
#include "splash-art.h"
#include "native_splash.h"
static const ULONG splash_colours[]={0,0,0,0,0,0,0xffffffff,0xffffffff,0xffffffff,0,0,0};
static struct Window *loading_window;
static struct Window *splash_create(int loading){
 static const char *const keys[]={"Alt + Return   Fullscreen / window","F10            Exit to launcher","Ctrl + F5      Capture screenshot","Ctrl + =       Faster CPU cycles","Ctrl + -       Slower CPU cycles"};
 static const char *const start[]={"Starting launcher..."};
 return zz_panel_open(loading?"ZZDosBox Loading":"ZZDosBox", "Version " ZZ_LAUNCHER_VERSION,"AmigaOS / ZZ9000",loading?keys:start,loading?5:1,style_body,splash_body,splash_colours,2,!loading);
}
static int startup_splash(void){
 struct MsgPort *port=CreateMsgPort();struct timerequest *timer;ULONG signals,id;int proceed=1;
 if(!port)return 1;timer=(struct timerequest*)CreateIORequest(port,sizeof(*timer));
 if(!timer){DeleteMsgPort(port);return 1;}
 if(OpenDevice(TIMERNAME,UNIT_MICROHZ,(struct IORequest*)timer,0)){DeleteIORequest((struct IORequest*)timer);DeleteMsgPort(port);return 1;}
 if(splash_create(0)){
  timer->tr_node.io_Command=TR_ADDREQUEST;timer->tr_time.tv_secs=2;timer->tr_time.tv_micro=0;SendIO((struct IORequest*)timer);
  for(;;){
   if(zz_panel_poll()||CheckIO((struct IORequest*)timer))break;
   id=DoMethod(app,MUIM_Application_NewInput,(ULONG)&signals);
   if(id==(ULONG)MUIV_Application_ReturnID_Quit){proceed=0;break;}
   if(id||!signals)continue;
   if(Wait(signals|zz_panel_signal()|(1ul<<port->mp_SigBit)|SIGBREAKF_CTRL_C)&SIGBREAKF_CTRL_C){proceed=0;break;}
  }
  if(!CheckIO((struct IORequest*)timer))AbortIO((struct IORequest*)timer);WaitIO((struct IORequest*)timer);
 }
 zz_panel_close();CloseDevice((struct IORequest*)timer);DeleteIORequest((struct IORequest*)timer);DeleteMsgPort(port);return proceed;
}

/* Runtime windows open after allocation/loading; no fixed loading timeout.
 * Hold Intuition's lock only while reading its lists, never across MUI calls. */
static int player_display_open(void){
 struct Screen *screen;struct Window *window;ULONG lock;int found=0;
 lock=LockIBase(0);
 for(screen=IntuitionBase->FirstScreen;screen&&!found;screen=screen->NextScreen)
  for(window=screen->FirstWindow;window;window=window->NextWindow)
   if(window->Title&&!strcmp((char*)window->Title,"ZZDosBox - F10 closes")){found=1;break;}
 UnlockIBase(lock);return found;
}
static void loading_begin(void){set(win,MUIA_Window_Sleep,TRUE);loading_window=splash_create(1);}
static void loading_end(void){zz_panel_close();loading_window=NULL;set(win,MUIA_Window_Sleep,FALSE);}
static int loading_poll(void){zz_panel_poll();if(loading_window&&player_display_open())loading_end();return loading_window!=NULL;}
