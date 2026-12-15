/* GPL-3.0-or-later. Local per-program PPM previews, no network or datatypes. */
#include <proto/Picasso96.h>
struct Library *P96Base;
#define SNAP_W (ui_compact?112u:240u)
#define SNAP_H (ui_compact?84u:180u)
#define SNAP_BYTES (240*180*3)
static struct MUI_CustomClass *snapshot_class;
static Object *snapshot_view;
static UBYTE snapshot_pixels[SNAP_BYTES];
static int snapshot_valid,snapshot_visible;
#include "profile_key.h"
static int snapshot_path(const struct dl_profile *p,char *out){
 char name[48];dl_snapshot_key(p,name);
 path(out,"Snapshots");return AddPart(out,name,DL_PATH-4);
}
/* Only retain downscaled pixels. Defer repeated arrow-key reads until idle. */
static struct {char key[48];int valid;UBYTE *pixels;} shots[4];
static unsigned next_shot;
static int pending_shot;
static struct MsgPort *shot_port;
static struct timerequest *shot_timer;
static void snapshot_load(void){
 char file[DL_PATH],line[64];FILE *f=NULL;unsigned w,h,x,y,next=0;UBYTE *row=NULL;
 snapshot_valid=0;
 char key[48]="";
 if(selected>=0)dl_snapshot_key(&library.p[selected],key);
 for(unsigned i=0;i<4;i++)if(*key&&!strcmp(key,shots[i].key)){
  snapshot_valid=shots[i].valid;
  if(snapshot_valid)memcpy(snapshot_pixels,shots[i].pixels,SNAP_W*SNAP_H*3);
  MUI_Redraw(snapshot_view,MADF_DRAWOBJECT);return;
 }
 if(selected>=0&&snapshot_path(&library.p[selected],file))f=fopen(file,"rb");
 if(f&&fgets(line,sizeof(line),f)&&!strcmp(line,"P6\n")&&fgets(line,sizeof(line),f)&&
    sscanf(line,"%u %u",&w,&h)==2&&w&&h&&w<=960&&h<=720&&
    fgets(line,sizeof(line),f)&&!strcmp(line,"255\n")){
  row=AllocVec(w*3,MEMF_PUBLIC);
  if(row){
   unsigned offsets[240];
   dl_preview_offsets(offsets,w,SNAP_W);
   for(y=0;y<h;y++){
    if(fread(row,3,w,f)!=w)break;
    while(next<SNAP_H&&next*h/SNAP_H==y){
     for(x=0;x<SNAP_W;x++)memcpy(snapshot_pixels+(next*SNAP_W+x)*3,row+offsets[x],3);
     next++;
    }
   }
   snapshot_valid=y==h&&next==SNAP_H&&fgetc(f)==EOF&&!ferror(f);FreeVec(row);
  }
 }
 if(f)fclose(f);
 if(*key){
  unsigned i=next_shot++%4;
  if(snapshot_valid&&!shots[i].pixels)shots[i].pixels=AllocVec(SNAP_W*SNAP_H*3,MEMF_PUBLIC);
  if(!snapshot_valid||shots[i].pixels){
   strcpy(shots[i].key,key);shots[i].valid=snapshot_valid;
   if(snapshot_valid)memcpy(shots[i].pixels,snapshot_pixels,SNAP_W*SNAP_H*3);
  }
 }
 if(snapshot_view)MUI_Redraw(snapshot_view,MADF_DRAWOBJECT);
}
static void shot_cancel(void){
 if(!pending_shot)return;
 if(!CheckIO((struct IORequest*)shot_timer))AbortIO((struct IORequest*)shot_timer);
 WaitIO((struct IORequest*)shot_timer);pending_shot=0;
}
static void shot_close(void){
 shot_cancel();
 if(shot_timer){CloseDevice((struct IORequest*)shot_timer);DeleteIORequest((struct IORequest*)shot_timer);}
 if(shot_port)DeleteMsgPort(shot_port);
 for(unsigned i=0;i<4;i++)if(shots[i].pixels)FreeVec(shots[i].pixels);
}
static void shot_init(void){
 shot_port=CreateMsgPort();if(!shot_port)return;
 shot_timer=(struct timerequest*)CreateIORequest(shot_port,sizeof(*shot_timer));
 if(shot_timer&&OpenDevice(TIMERNAME,UNIT_MICROHZ,(struct IORequest*)shot_timer,0)){
  DeleteIORequest((struct IORequest*)shot_timer);shot_timer=NULL;
 }
}
static void snapshot_schedule(void){
 shot_cancel();snapshot_valid=0;
 if(!shot_timer||selected<0){snapshot_load();return;}
 MUI_Redraw(snapshot_view,MADF_DRAWOBJECT);
 shot_timer->tr_node.io_Command=TR_ADDREQUEST;
 shot_timer->tr_time.tv_secs=0;shot_timer->tr_time.tv_micro=120000;
 SendIO((struct IORequest*)shot_timer);pending_shot=1;
}
static void snapshot_refresh(void){
 shot_cancel();
 for(unsigned i=0;i<4;i++)shots[i].key[0]=0;
 snapshot_load();
}
static void shot_poll(void){
 if(pending_shot&&CheckIO((struct IORequest*)shot_timer)){shot_cancel();snapshot_load();}
}
static ULONG snapshot_dispatch(struct IClass *cl __asm("a0"),Object *obj __asm("a2"),Msg msg __asm("a1")){
 ULONG result; (void)cl;
 switch(msg->MethodID){
 case MUIM_AskMinMax:{struct MUIP_AskMinMax *m=(struct MUIP_AskMinMax*)msg;result=DoSuperMethodA(cl,obj,msg);
  m->MinMaxInfo->MinWidth+=SNAP_W;m->MinMaxInfo->DefWidth+=SNAP_W;m->MinMaxInfo->MaxWidth+=SNAP_W;
  m->MinMaxInfo->MinHeight+=SNAP_H;m->MinMaxInfo->DefHeight+=SNAP_H;m->MinMaxInfo->MaxHeight+=SNAP_H;return result;}
 case MUIM_Draw:
  result=DoSuperMethodA(cl,obj,msg);
  if(((struct MUIP_Draw*)msg)->flags&(MADF_DRAWOBJECT|MADF_DRAWUPDATE)){

   SetAPen(_rp(obj),_pens(obj)[MPEN_BACKGROUND]);RectFill(_rp(obj),_mleft(obj),_mtop(obj),_mright(obj),_mbottom(obj));
   if(snapshot_valid&&snapshot_visible&&selected>=0){struct RenderInfo ri;memset(&ri,0,sizeof(ri));ri.Memory=snapshot_pixels;ri.BytesPerRow=SNAP_W*3;ri.RGBFormat=RGBFB_R8G8B8;
    p96WritePixelArray(&ri,0,0,_rp(obj),_mleft(obj),_mtop(obj),SNAP_W,SNAP_H);
   }else{const char *s=snapshot_visible?(pending_shot?"...":"No screenshot"):"Select a program";SetAPen(_rp(obj),_pens(obj)[MPEN_TEXT]);Move(_rp(obj),_mleft(obj)+(SNAP_W-TextLength(_rp(obj),s,strlen(s)))/2,_mtop(obj)+SNAP_H/2);Text(_rp(obj),s,strlen(s));}
  }return result;
 }
 return DoSuperMethodA(cl,obj,msg);
}
static Object *snapshot_panel(void){
 return VGroup,MUIA_HorizWeight,0,
  Child,snapshot_view=NewObject(snapshot_class->mcc_Class,NULL,MUIA_Frame,MUIV_Frame_Text,TAG_DONE),
  Child,TextObject,MUIA_Font,ui_font(),MUIA_Text_PreParse,(ULONG)"\33c",
   MUIA_Text_Contents,(ULONG)"Ctrl+F5 in game",End,End;
}
