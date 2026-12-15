/* GPL-3.0-or-later. Library positions are independent of displayed rows. */
#ifndef DL_LIBRARY_VIEW_H
#define DL_LIBRARY_VIEW_H
#include "model.h"
struct dl_view {
 unsigned count, capacity, *index;
};
static unsigned dl_fold(unsigned c){
 return c>='A' && c<='Z' ? c+'a'-'A' : c;
}
static int dl_contains(const char *text,const char *query){
 if(!*query)return 1;
 for(;*text;text++){
  unsigned i=0;
  while(query[i]&&dl_fold((unsigned char)query[i])==dl_fold((unsigned char)text[i]))i++;
  if(!query[i])return 1;
 }
 return 0;
}
static int dl_filter(struct dl_view *v,const struct dl_library *m,unsigned group,const char *query){
 v->count=0;
 if(m->count>v->capacity){
  unsigned *ids=realloc(v->index,m->count*sizeof(*ids));
  if(!ids)return 0;
  v->index=ids;v->capacity=m->count;
 }
 for(unsigned i=0;i<m->count;i++){
  const struct dl_profile *p=&m->p[i];
  if(group && p->category!=group-1)continue;
  if(dl_contains(p->title,query)||dl_contains(p->program,query)||dl_contains(p->image,query))
   v->index[v->count++]=i;
 }
 return 1;
}
enum {DL_TITLE,DL_INSERTION,DL_FAVOURITES,DL_RECENT};
/* Sort only the row map. Persistent indices, including the active row, are stable. */
static const struct dl_library *sort_library;
static unsigned sort_order;
static int dl_compare(const void *l,const void *r){
 unsigned i=*(const unsigned*)l,j=*(const unsigned*)r;
 const struct dl_profile *a=&sort_library->p[i],*b=&sort_library->p[j];
 if(sort_order==DL_RECENT&&a->recent!=b->recent)return a->recent>b->recent?-1:1;
 const char *x=a->title,*y=b->title;
 while(*x&&dl_fold(*x)==dl_fold(*y)){x++;y++;}
 return dl_fold(*x)!=dl_fold(*y)?(int)dl_fold(*x)-(int)dl_fold(*y):(int)i-(int)j;
}
static void dl_order(struct dl_view*v,const struct dl_library*m,unsigned order){
 if(order==DL_INSERTION)return;
 unsigned n=0;
 for(unsigned i=0;i<v->count;i++){
  const struct dl_profile *p=&m->p[v->index[i]];
  if((order==DL_RECENT&&!p->recent)||(order==DL_FAVOURITES&&!p->favourite))continue;
  v->index[n++]=v->index[i];
 }
 v->count=n;sort_library=m;sort_order=order;
 if(n>1)qsort(v->index,n,sizeof(*v->index),dl_compare);
}
static int dl_view_index(const struct dl_view *v,int row){
 return (unsigned)row<v->count?(int)v->index[row]:-1;
}
static int dl_view_row(const struct dl_view *v,int index){
 for(unsigned i=0;i<v->count;i++)if(v->index[i]==(unsigned)index)return (int)i;
 return -1;
}
/* Nearest-neighbour RGB byte offsets, shared by every row of the preview. */
static void dl_preview_offsets(unsigned *offsets,unsigned width,unsigned target){
 for(unsigned x=0;x<target;x++)offsets[x]=(x*width/target)*3;
}
#endif
