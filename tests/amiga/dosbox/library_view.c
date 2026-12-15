/* Portable search tests exercise the saved library limit and filtered row IDs. */
#include <assert.h>
#include "../../../amiga/dosbox/launcher/library_view.h"
static struct dl_library profiles;
int main(void){
 unsigned offsets[240];
 for(unsigned w=1;w<=960;w++)for(unsigned out=112;out<=240;out+=128){
  dl_preview_offsets(offsets,w,out);
  for(unsigned x=0;x<out;x++){
   assert(offsets[x]==(x*w/out)*3);
   assert(offsets[x]+2<w*3);
  }
 }
 struct dl_view v={0};enum {TEST_ROWS=1025};assert(dl_reserve(&profiles,TEST_ROWS));
 dl_filter(&v,&profiles,0,"");
 assert(!v.count&&dl_view_index(&v,0)==-1&&dl_view_row(&v,0)==-1);
 profiles.count=TEST_ROWS;
 for(unsigned i=0;i<TEST_ROWS;i++){
  struct dl_profile *p=&profiles.p[i];dl_profile_default(p);
  snprintf(p->title,sizeof(p->title),"Entry %u",i);
  p->category=i%DL_CATEGORIES;
 }
 strcpy(profiles.p[0].title,"DOOM II");
 strcpy(profiles.p[3].program,"Doom.exe");
 strcpy(profiles.p[5].image,"DOS5.IMG");
 dl_filter(&v,&profiles,0,"dOoM");
 assert(v.count==2&&dl_view_index(&v,1)==3&&dl_view_index(&v,0)==0);
 assert(dl_view_index(&v,-1)==-1&&dl_view_index(&v,2)==-1&&dl_view_row(&v,1)==-1);
 dl_filter(&v,&profiles,DL_OS+1,".img");
 assert(v.count==1&&dl_view_index(&v,0)==5);
 dl_filter(&v,&profiles,DL_APPLICATIONS+1,"Doom");
 assert(!v.count);
 profiles.p[3].category=DL_APPLICATIONS;
 dl_filter(&v,&profiles,DL_APPLICATIONS+1,"doom");
 assert(v.count==1&&dl_view_index(&v,0)==3);
 dl_filter(&v,&profiles,0,"");
 assert(v.count==TEST_ROWS);
 for(unsigned i=0;i<TEST_ROWS;i++)assert(dl_view_index(&v,dl_view_row(&v,i))==(int)i);
 profiles.p[2].favourite=1;profiles.p[4].recent=2;profiles.p[1].recent=3;
 dl_order(&v,&profiles,DL_FAVOURITES);assert(v.count==1&&v.index[0]==2);
 dl_filter(&v,&profiles,0,"");dl_order(&v,&profiles,DL_RECENT);
 assert(v.count==2&&v.index[0]==1&&v.index[1]==4);
 dl_filter(&v,&profiles,0,"");dl_order(&v,&profiles,DL_TITLE);
 assert(v.count==TEST_ROWS&&v.index[0]==0);
 for(unsigned i=0;i<TEST_ROWS;i++)assert(dl_view_index(&v,dl_view_row(&v,i))==(int)i);
 free(v.index);dl_free(&profiles);
 puts("PASS library search, categories, favourites, history, sorting and 1025 profile mappings");
}
