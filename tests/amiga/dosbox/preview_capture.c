/* GPL-3.0-or-later. Run the real screenshot writer with a tiny fake bitmap. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define ZZ_AUTO_PREVIEW
typedef unsigned char UBYTE;
typedef unsigned long ULONG;
typedef long LONG;
typedef int BPTR;
enum {PC_BGRA32=1,ACCESS_READ=1,MEMF_PUBLIC=1,ERROR_OBJECT_NOT_FOUND=205};
static int active,direct_locked,direct_bitmap=1,fullscreen,flow,reads;
static unsigned frames,paint_width=2,paint_height=1,direct_native_format=1,direct_format=1;
static struct {int front;} full_slots;
struct RenderInfo{UBYTE*Memory;int BytesPerRow;int RGBFormat;};
static UBYTE pixels[]={3,2,1,0,6,5,4,0};
static int pc_flow_idle(void*a,void*b){(void)a;(void)b;return 1;}
static void pull(UBYTE*s,unsigned n,void*d){assert(s==pixels&&n==8&&!d);reads++;}
static struct sync {void(*pull)(UBYTE*,unsigned,void*);} io={pull},*syncio=&io;
static LONG p96LockBitMap(int b,UBYTE *data,unsigned n){
 struct RenderInfo *ri=(void*)data;
 assert(b&&n==sizeof(*ri));*ri=(struct RenderInfo){pixels,8,1};return 1;
}
static void p96UnlockBitMap(int b,LONG lock){assert(b&&lock);}
#define AllocVec(n,m) malloc(n)
#define FreeVec(p) free(p)
#define DeleteFile(p) unlink(p)
#define Lock(p,m) (access(p,F_OK)==0)
#define UnLock(lock) ((void)(lock))
#define IoErr() ERROR_OBJECT_NOT_FOUND
#define Rename(a,b) (rename(a,b)==0)
#include "../../../amiga/dosbox/pc/screenshot.h"
int main(void){
 const char *file="test.ppm";
 assert(access(file,F_OK)!=0);
 pc_display_screenshot_path(file);
 frames=299;screenshot_save();assert(!reads);
 frames++;active=1;screenshot_save();assert(!reads);
 active=0;direct_locked=1;screenshot_save();assert(!reads);
 direct_locked=0;screenshot_save();assert(reads==1);
 FILE*f=fopen(file,"rb");UBYTE buf[64];assert(f);
 assert(fread(buf,1,sizeof buf,f)==17);fclose(f);
 assert(!memcmp(buf,"P6\n2 1\n255\n\1\2\3\4\5\6",17));
 frames++;screenshot_save();assert(reads==1);
 preview_tried=0;screenshot_save();assert(reads==1);
 screenshot_pending=1;screenshot_save();assert(reads==2);
 unlink(file);
 preview_tried=0;frames=1;screenshot_pending=1;screenshot_save();
 frames=302;screenshot_save();assert(reads==3);
 unlink(file);puts("PASS snapshot timing, completed frame, no auto overwrite, manual priority");
}
