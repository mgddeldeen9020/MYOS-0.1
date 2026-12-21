/* MyOS 0.5 - iOS-inspired desktop and polling PS/2 mouse cursor. */
#include <stdint.h>
#include "desktop.h"

static uint32_t rgb(struct limine_framebuffer*f,uint8_t r,uint8_t g,uint8_t b){
 uint64_t rm=((uint64_t)1<<f->red_mask_size)-1,gm=((uint64_t)1<<f->green_mask_size)-1,bm=((uint64_t)1<<f->blue_mask_size)-1;
 return (uint32_t)(((uint64_t)r*rm/255<<f->red_mask_shift)|((uint64_t)g*gm/255<<f->green_mask_shift)|((uint64_t)b*bm/255<<f->blue_mask_shift));
}
static void put(struct limine_framebuffer*f,int x,int y,uint32_t c){
 if(x>=0&&y>=0&&(uint64_t)x<f->width&&(uint64_t)y<f->height)
  ((volatile uint32_t*)f->address)[(uint64_t)y*(f->pitch/4)+(uint64_t)x]=c;
}
static uint32_t get(struct limine_framebuffer*f,int x,int y){
 return ((volatile uint32_t*)f->address)[(uint64_t)y*(f->pitch/4)+(uint64_t)x];
}
static void rect(struct limine_framebuffer*f,int x,int y,int w,int h,uint32_t c){
 int a,b;for(b=y;b<y+h;b++)for(a=x;a<x+w;a++)put(f,a,b,c);
}
static void roundrect(struct limine_framebuffer*f,int x,int y,int w,int h,int r,uint32_t c){
 int a,b;for(b=0;b<h;b++)for(a=0;a<w;a++){
  int dx=a<r?r-a-1:(a>=w-r?a-(w-r):0),dy=b<r?r-b-1:(b>=h-r?b-(h-r):0);
  if((a>=r&&a<w-r)||(b>=r&&b<h-r)||dx*dx+dy*dy<=r*r)put(f,x+a,y+b,c);
 }
}
static const uint8_t font[26][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static void label(struct limine_framebuffer*f,int x,int y,const char*s,uint32_t c,int scale){
 while(*s){char q=*s++;if(q>='a'&&q<='z')q=(char)(q-32);if(q>='A'&&q<='Z'){
 const uint8_t*g=font[(unsigned)(q-'A')];int r,k;for(r=0;r<7;r++)for(k=0;k<5;k++)
 if(g[r]&(1U<<(4-k)))rect(f,x+k*scale,y+r*scale,scale,scale,c);}x+=6*scale;}
}
static void app(struct limine_framebuffer*f,int x,int y,uint32_t color,const char*name){
 uint32_t white=rgb(f,255,255,255);roundrect(f,x,y,54,54,13,color);
 /* Simple white glyph, distinct per app through geometric marks. */
 rect(f,x+16,y+14,22,3,white);rect(f,x+16,y+22,22,3,white);rect(f,x+16,y+30,14,3,white);
 label(f,x+2,y+60,name,white,1);
}
static int launchpad=0;
static void draw_desktop(struct limine_framebuffer*f){
 int w=(int)f->width,h=(int)f->height,dockh=h>500?92:72,dy=h-dockh-12;
 int x,y;uint32_t white=rgb(f,255,255,255),ink=rgb(f,25,39,68);
 /* Ocean / sky gradient wallpaper. */
 for(y=0;y<h;y++){uint8_t t=(uint8_t)((unsigned)y*255U/(unsigned)(h?h:1));
  uint32_t c=rgb(f,(uint8_t)(15+t/5),(uint8_t)(65+t/2),(uint8_t)(125+t/2));
  rect(f,0,y,w,1,c);}
 /* Soft abstract wallpaper orbs. */
 for(y=0;y<150;y++)for(x=0;x<150;x++){int dx=x-75,dy2=y-75;if(dx*dx+dy2*dy2<75*75)put(f,w-105+x,70+y,rgb(f,35,105,180));}
 for(y=0;y<110;y++)for(x=0;x<110;x++){int dx=x-55,dy2=y-55;if(dx*dx+dy2*dy2<55*55)put(f,35+x,h/2+y,rgb(f,25,135,170));}
 /* Status bar. */
 label(f,22,16,"MYOS",white,1);label(f,w-120,16,"WIFI",white,1);label(f,w-65,16,"100",white,1);
 /* App grid. */
 app(f,28,58,rgb(f,245,170,55),"FILES");
 app(f,112,58,rgb(f,105,125,245),"PHOTOS");
 app(f,196,58,rgb(f,55,190,135),"MUSIC");
 app(f,280,58,rgb(f,80,160,235),"BROWSER");
 /* Welcome glass card. */
 {int cw=w>700?470:w-36,ch=h>550?210:150,cx=(w-cw)/2,cy=h/2-ch/2;
  roundrect(f,cx+4,cy+6,cw,ch,18,rgb(f,20,50,90));
  roundrect(f,cx,cy,cw,ch,18,rgb(f,229,240,250));
  label(f,cx+22,cy+24,"WELCOME TO MYOS",ink,2);
  label(f,cx+24,cy+70,"A NEW DESKTOP EXPERIENCE",rgb(f,45,105,175),1);
  rect(f,cx+22,cy+96,cw-44,2,rgb(f,180,205,225));
  label(f,cx+22,cy+118,"DESIGNED FOR YOUR PC",ink,1);
  if(ch>170){roundrect(f,cx+cw-112,cy+ch-43,88,27,8,rgb(f,35,125,220));label(f,cx+cw-82,cy+ch-34,"OK",white,1);}
 }
 /* Floating translucent-style dock. */
 roundrect(f,(w-390)/2,dy,390,dockh,22,rgb(f,225,238,250));
 app(f,(w-350)/2,dy+9,rgb(f,50,135,235),"HOME");
 app(f,(w-260)/2,dy+9,rgb(f,70,180,130),"FILES");
 app(f,(w-170)/2,dy+9,rgb(f,125,115,225),"SETTINGS");
 app(f,(w-80)/2,dy+9,rgb(f,230,115,95),"WEB");
 if(launchpad){roundrect(f,18,50,w-36,h-dockh-80,20,rgb(f,28,48,76));
  label(f,40,72,"APP LIBRARY",white,2);
  app(f,42,112,rgb(f,50,135,235),"HOME");app(f,126,112,rgb(f,70,180,130),"FILES");
  app(f,210,112,rgb(f,125,115,225),"SETTINGS");app(f,294,112,rgb(f,230,115,95),"WEB");}
}
static inline void outb(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline uint8_t inb(uint16_t p){uint8_t v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static int wait_input(void){unsigned i;for(i=0;i<100000;i++)if(!(inb(0x64)&2))return 1;return 0;}
static int wait_output(void){unsigned i;for(i=0;i<100000;i++)if(inb(0x64)&1)return 1;return 0;}
static int mouse_cmd(uint8_t c){if(!wait_input())return 0;outb(0x64,0xD4);if(!wait_input())return 0;outb(0x60,c);if(!wait_output())return 0;return inb(0x60)==0xFA;}
static int mouse_init(void){
 if(!wait_input()) return 0;
 outb(0x64,0xA8);
 if(!mouse_cmd(0xF6))return 0;
 return mouse_cmd(0xF4);
}
#define CUR_W 12
#define CUR_H 18
static const uint16_t cursor_shape[CUR_H]={1,3,7,15,31,63,127,255,511,63,47,39,71,131,3,3,6,4};
static uint32_t saved[CUR_H][CUR_W];
static int cx,cy,drawn=0;
static void cursor_restore(struct limine_framebuffer*f){
 int x,y;if(!drawn)return;
 for(y=0;y<CUR_H;y++)for(x=0;x<CUR_W;x++)if(cursor_shape[y]&(1U<<x))put(f,cx+x,cy+y,saved[y][x]);
 drawn=0;
}
static void cursor_draw(struct limine_framebuffer*f){
 int x,y;for(y=0;y<CUR_H;y++)for(x=0;x<CUR_W;x++)if(cursor_shape[y]&(1U<<x)){
  if(cx+x<(int)f->width&&cy+y<(int)f->height){saved[y][x]=get(f,cx+x,cy+y);put(f,cx+x,cy+y,(x==0||y==0)?rgb(f,0,0,0):rgb(f,255,255,255));}}
 drawn=1;
}
void desktop_run(struct limine_framebuffer*f){
 uint8_t packet[3]={0,0,0},idx=0,oldbuttons=0;int mouse=mouse_init();
 cx=(int)(f->width/2);cy=(int)(f->height/2);draw_desktop(f);cursor_draw(f);
 for(;;){
  if(!mouse) {__asm__ volatile("hlt");continue;}
  if(inb(0x64)&1){
   uint8_t status=inb(0x64);if(!(status&0x20)){(void)inb(0x60);continue;}
   uint8_t v=inb(0x60);
   if(idx==0&&!(v&0x08))continue;
   packet[idx++]=v;
   if(idx==3){idx=0;int nx=cx+(int8_t)packet[1],ny=cy-(int8_t)packet[2];
    if(nx<0) nx=0;
    if(ny<0) ny=0;
    if(nx>(int)f->width-CUR_W) nx=(int)f->width-CUR_W;
    if(ny>(int)f->height-CUR_H) ny=(int)f->height-CUR_H;
    cursor_restore(f);cx=nx;cy=ny;
    if((packet[0]&1)&&!(oldbuttons&1)){
      int docky=(int)f->height-(f->height>500?92:72)-12;
      if(cy>=docky-10){launchpad=!launchpad;draw_desktop(f);}
      else if(launchpad){launchpad=0;draw_desktop(f);}
    }
    oldbuttons=packet[0]&7;cursor_draw(f);
   }
  }else __asm__ volatile("pause");
 }
}
