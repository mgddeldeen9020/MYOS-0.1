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
 uint32_t white=rgb(f,255,255,255),dark=rgb(f,30,45,65);
 roundrect(f,x,y,50,50,14,color);
 if(name[0]=='F'){ /* Finder / Files folder */
  roundrect(f,x+10,y+16,30,22,4,white);rect(f,x+13,y+12,13,6,white);
  rect(f,x+13,y+23,24,2,color);
 }else if(name[0]=='P'){ /* Photos flower */
  int i;for(i=0;i<6;i++){int ox=(i%3)*8,oy=(i/3)*10;roundrect(f,x+13+ox,y+10+oy,9,15,4,white);}
  roundrect(f,x+21,y+20,9,9,4,color);
 }else if(name[0]=='M'){ /* Music note */
  rect(f,x+29,y+10,4,25,white);rect(f,x+19,y+14,14,4,white);
  roundrect(f,x+12,y+29,13,10,5,white);roundrect(f,x+25,y+30,12,9,5,white);
 }else if(name[0]=='S'){ /* Settings gear-like mark */
  roundrect(f,x+14,y+14,22,22,8,white);roundrect(f,x+20,y+20,10,10,5,color);
  rect(f,x+23,y+8,4,8,white);rect(f,x+23,y+34,4,8,white);
  rect(f,x+8,y+23,8,4,white);rect(f,x+34,y+23,8,4,white);
 }else if(name[0]=='W'||name[0]=='B'){ /* Browser compass */
  roundrect(f,x+9,y+9,32,32,16,white);roundrect(f,x+13,y+13,24,24,12,color);
  rect(f,x+24,y+15,3,11,white);rect(f,x+22,y+24,11,3,white);
 }else{ /* Home */
  rect(f,x+12,y+23,26,18,white);rect(f,x+10,y+20,30,4,white);
  rect(f,x+20,y+29,9,12,color);
 }
 label(f,x+2,y+55,name,white,1);
 (void)dark;
}
static int launchpad=0;
static void draw_desktop(struct limine_framebuffer*f){
 int w=(int)f->width,h=(int)f->height;
 int dockh=h>650?88:76,dy=h-dockh-14;
 int x,y;uint32_t white=rgb(f,255,255,255),ink=rgb(f,28,39,58);
 uint32_t glass=rgb(f,229,237,248),muted=rgb(f,112,128,150);
 /* macOS-like blue-violet wallpaper with a soft horizon. */
 for(y=0;y<h;y++){
  uint8_t t=(uint8_t)((unsigned)y*255U/(unsigned)(h?h:1));
  uint32_t c=rgb(f,(uint8_t)(20+t/3),(uint8_t)(58+t/3),(uint8_t)(112+t/2));
  rect(f,0,y,w,1,c);
 }
 for(y=0;y<170;y++)for(x=0;x<170;x++){
  int dx=x-85,dy2=y-85;
  if(dx*dx+dy2*dy2<85*85)put(f,w-150+x,80+y,rgb(f,45,105,185));
 }
 for(y=0;y<130;y++)for(x=0;x<130;x++){
  int dx=x-65,dy2=y-65;
  if(dx*dx+dy2*dy2<65*65)put(f,25+x,h/2+y,rgb(f,28,130,165));
 }
 /* macOS menu bar. */
 rect(f,0,0,w,32,rgb(f,238,244,251));
 label(f,14,12,"MYOS",ink,1);
 label(f,68,12,"FILE",ink,1);label(f,112,12,"EDIT",ink,1);
 label(f,158,12,"VIEW",ink,1);label(f,208,12,"GO",ink,1);
 label(f,244,12,"WINDOW",ink,1);label(f,316,12,"HELP",ink,1);
 label(f,w-150,12,"WIFI",ink,1);label(f,w-92,12,"BATTERY",ink,1);
 /* Desktop shortcuts down the left side. */
 app(f,30,68,rgb(f,60,145,235),"FILES");
 app(f,30,154,rgb(f,245,150,75),"PHOTOS");
 app(f,30,240,rgb(f,65,185,145),"MUSIC");
 app(f,30,326,rgb(f,105,125,235),"BROWSER");
 /* Main macOS-style floating window with traffic-light controls. */
 {
  int cw=w>850?590:w-150,ch=h>650?330:250;
  int cx=(w-cw)/2,cy=(h-ch)/2-8;
  roundrect(f,cx+5,cy+8,cw,ch,18,rgb(f,14,32,65));
  roundrect(f,cx,cy,cw,ch,18,glass);
  roundrect(f,cx,cy,cw,42,18,rgb(f,215,226,241));
  rect(f,cx,cy+22,cw,20,rgb(f,215,226,241));
  roundrect(f,cx+17,cy+15,12,12,6,rgb(f,245,91,86));
  roundrect(f,cx+37,cy+15,12,12,6,rgb(f,246,190,65));
  roundrect(f,cx+57,cy+15,12,12,6,rgb(f,48,190,95));
  label(f,cx+cw/2-36,cy+17,"MYOS",ink,1);
  label(f,cx+30,cy+76,"WELCOME TO MYOS",ink,2);
  label(f,cx+31,cy+119,"A DESKTOP INSPIRED BY MACOS AND IOS",rgb(f,45,105,175),1);
  rect(f,cx+30,cy+150,cw-60,2,rgb(f,188,204,225));
  label(f,cx+30,cy+177,"YOUR APPS. YOUR SPACE. YOUR MYOS.",ink,1);
  roundrect(f,cx+30,cy+ch-62,132,34,10,rgb(f,45,125,220));
  label(f,cx+55,cy+ch-50,"EXPLORE",white,1);
 }
 /* Floating Dock, visually separated from the wallpaper. */
 {
  int dw=390;if(dw>w-24)dw=w-24;
  int dx=(w-dw)/2;
  roundrect(f,dx+3,dy+4,dw,dockh,22,rgb(f,18,36,65));
  roundrect(f,dx,dy,dw,dockh,22,rgb(f,204,219,238));
  app(f,dx+13,dy+8,rgb(f,55,135,235),"HOME");
  app(f,dx+104,dy+8,rgb(f,65,175,125),"FILES");
  app(f,dx+195,dy+8,rgb(f,125,105,220),"SETTINGS");
  app(f,dx+286,dy+8,rgb(f,235,120,90),"WEB");
 }
 if(launchpad){
  roundrect(f,20,45,w-40,h-dockh-72,22,rgb(f,31,48,78));
  label(f,44,68,"APP LIBRARY",white,2);
  label(f,44,94,"YOUR FAVORITE APPS",rgb(f,190,210,235),1);
  app(f,46,126,rgb(f,55,135,235),"HOME");
  app(f,132,126,rgb(f,65,175,125),"FILES");
  app(f,218,126,rgb(f,125,105,220),"SETTINGS");
  app(f,304,126,rgb(f,235,120,90),"WEB");
 }
 (void)muted;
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
