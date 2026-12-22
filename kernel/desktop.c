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
static int launchpad=0,active_app=0,window_open=1,window_minimized=0,window_maximized=0,menu_open=0;
static int dock_y,dock_x,dock_w;
enum { APP_HOME=0, APP_FILES=1, APP_PHOTOS=2, APP_SETTINGS=3, APP_BROWSER=4, APP_MUSIC=5 };
static uint32_t C(struct limine_framebuffer*f,int r,int g,int b){return rgb(f,(uint8_t)r,(uint8_t)g,(uint8_t)b);}
static void pill(struct limine_framebuffer*f,int x,int y,int w,int h,uint32_t c){roundrect(f,x,y,w,h,h/2,c);}
static void draw_card(struct limine_framebuffer*f,int x,int y,int w,int h,uint32_t fill,uint32_t edge){
 roundrect(f,x+2,y+5,w,h,20,C(f,20,35,58));roundrect(f,x,y,w,h,20,fill);
 rect(f,x+20,y+1,w-40,1,edge);
}
static void draw_desktop(struct limine_framebuffer*f){
 int w=(int)f->width,h=(int)f->height,x,y;
 int small=w<700,bar=small?34:42;
 int dw=small?w-28:440,dh=small?76:88;
 uint32_t white=C(f,255,255,255),ink=C(f,27,39,59),sub=C(f,94,111,135);
 uint32_t blue=C(f,52,132,235),glass=C(f,239,245,253),line=C(f,207,220,238);
 dock_w=dw;dock_x=(w-dw)/2;dock_y=h-dh-(small?8:18);
 /* Modern layered blue-violet wallpaper. */
 for(y=0;y<h;y++){
  int t=(y*255)/(h?h:1);
  rect(f,0,y,w,1,C(f,13+t/4,42+t/3,91+t/2));
 }
 for(y=0;y<h;y+=2)for(x=0;x<w;x+=2){
  int dx=x-(w*3/4),dy=y-(h/3);
  if(dx*dx+dy*dy<(h/2)*(h/2)){
   int k=dx+dy+h/2;if(k<0)k=0;if(k>255)k=255;
   put(f,x,y,C(f,30+k/5,88+k/3,165+k/3));
  }
 }
 /* Frosted top menu bar. */
 rect(f,0,0,w,bar,C(f,232,240,251));
 label(f,14,small?12:15,"MYOS",ink,small?1:2);
 label(f,small?74:104,small?13:16,"FILE",ink,1);
 label(f,small?116:158,small?13:16,"EDIT",ink,1);
 label(f,small?158:212,small?13:16,"VIEW",ink,1);
 label(f,small?202:270,small?13:16,"WINDOW",ink,1);
 label(f,w-(small?86:130),small?13:16,"WIFI",ink,1);
 label(f,w-(small?42:66),small?13:16,"100",ink,1);
 /* Desktop shortcuts. */
 app(f,small?12:28,bar+25,C(f,62,145,238),"FILES");
 app(f,small?12:28,bar+105,C(f,238,151,75),"PHOTOS");
 if(!small){app(f,28,bar+185,C(f,65,185,145),"MUSIC");app(f,28,bar+265,C(f,105,125,235),"BROWSER");}
 /* Main window. */
 if(window_open&&!window_minimized){
  int ww=window_maximized?w-36:(small?w-36:650);
  int wh=window_maximized?h-bar-dh-46:(small?300:410);
  int wx=(w-ww)/2,wy=window_maximized?bar+10:(h-wh-dh)/2;
  if(wy<bar+10)wy=bar+10;
  draw_card(f,wx,wy,ww,wh,glass,line);
  roundrect(f,wx,wy,ww,48,20,C(f,224,234,247));rect(f,wx,wy+25,ww,23,C(f,224,234,247));
  roundrect(f,wx+17,wy+17,13,13,7,C(f,246,91,91));
  roundrect(f,wx+39,wy+17,13,13,7,C(f,247,190,69));
  roundrect(f,wx+61,wy+17,13,13,7,C(f,50,190,105));
  label(f,wx+ww/2-24,wy+19,"MYOS",ink,1);
  if(active_app==APP_HOME){
   label(f,wx+30,wy+82,"WELCOME TO MYOS",ink,2);
   label(f,wx+30,wy+119,"A NEW DESKTOP EXPERIENCE",C(f,55,125,205),1);
   rect(f,wx+30,wy+148,ww-60,2,line);
   label(f,wx+30,wy+177,"DESIGNED FOR YOUR DIGITAL LIFE",ink,1);
   label(f,wx+30,wy+205,"CHOOSE AN APP FROM THE DOCK",sub,1);
   pill(f,wx+30,wy+wh-62,142,38,blue);
   label(f,wx+56,wy+wh-48,"GET STARTED",white,1);
  }else{
   const char*t=active_app==APP_FILES?"FILES":active_app==APP_PHOTOS?"PHOTOS":active_app==APP_SETTINGS?"SETTINGS":active_app==APP_BROWSER?"BROWSER":"MUSIC";
   label(f,wx+30,wy+82,t,ink,2);
   label(f,wx+30,wy+119,"YOUR APP IS READY",C(f,55,125,205),1);
   rect(f,wx+30,wy+148,ww-60,2,line);
   if(active_app==APP_FILES){
    pill(f,wx+30,wy+174,ww-60,54,C(f,224,234,247));label(f,wx+48,wy+194,"DOCUMENTS",ink,1);
    pill(f,wx+30,wy+240,ww-60,54,C(f,224,234,247));label(f,wx+48,wy+260,"DOWNLOADS",ink,1);
   }else if(active_app==APP_SETTINGS){
    pill(f,wx+30,wy+174,ww-60,54,C(f,224,234,247));label(f,wx+48,wy+194,"DISPLAY AND APPEARANCE",ink,1);
    pill(f,wx+30,wy+240,ww-60,54,C(f,224,234,247));label(f,wx+48,wy+260,"SYSTEM PREFERENCES",ink,1);
   }else{
    roundrect(f,wx+30,wy+174,ww-60,wh-205,14,C(f,224,234,247));
    label(f,wx+48,wy+198,"COMING SOON",sub,1);
   }
  }
 }
 /* Floating translucent Dock. */
 roundrect(f,dock_x+2,dock_y+5,dock_w,dh,24,C(f,15,30,56));
 roundrect(f,dock_x,dock_y,dock_w,dh,24,C(f,219,231,247));
 int gap=(dock_w-72)/4,ix=dock_x+14;
 app(f,ix,dock_y+8,C(f,52,132,235),"HOME");
 app(f,ix+gap,dock_y+8,C(f,64,174,130),"FILES");
 app(f,ix+gap*2,dock_y+8,C(f,126,106,224),"SETTINGS");
 app(f,ix+gap*3,dock_y+8,C(f,232,119,91),"WEB");
 /* App Library overlay. */
 if(launchpad){
  roundrect(f,18,bar+12,w-36,h-bar-dh-42,24,C(f,31,48,78));
  label(f,42,bar+35,"APP LIBRARY",white,2);
  label(f,42,bar+65,"YOUR FAVORITE APPS",C(f,190,210,235),1);
  app(f,42,bar+96,C(f,64,174,130),"FILES");
  app(f,126,bar+96,C(f,238,151,75),"PHOTOS");
  app(f,210,bar+96,C(f,126,106,224),"SETTINGS");
  app(f,294,bar+96,C(f,232,119,91),"BROWSER");
  app(f,378,bar+96,C(f,65,185,145),"MUSIC");
 }
 if(menu_open){
  roundrect(f,8,bar+4,170,126,14,C(f,244,248,255));
  label(f,22,bar+20,"MYOS MENU",ink,1);
  label(f,22,bar+46,"ABOUT MYOS",ink,1);
  label(f,22,bar+70,"DESKTOP",ink,1);
  label(f,22,bar+94,"SETTINGS",ink,1);
 }
}
static void launch(int a){active_app=a;window_open=1;window_minimized=0;launchpad=0;menu_open=0;}
static void handle_click(struct limine_framebuffer*f,int x,int y){
 int w=(int)f->width,h=(int)f->height,bar=w<700?34:42;
 int ix=dock_x+14,gap=(dock_w-72)/4;
 if(y<bar){if(x<60)menu_open=!menu_open;else menu_open=0;draw_desktop(f);return;}
 if(menu_open){menu_open=0;if(y<bar+125)launch(APP_SETTINGS);draw_desktop(f);return;}
 if(launchpad){
  if(y<bar+185){
   if(x<115)launch(APP_FILES);else if(x<200)launch(APP_PHOTOS);else if(x<285)launch(APP_SETTINGS);else if(x<370)launch(APP_BROWSER);else launch(APP_MUSIC);
  }else launchpad=0;
  draw_desktop(f);return;
 }
 if(y>=dock_y-5){
  if(x<ix+gap)launch(APP_HOME);
  else if(x<ix+gap*2)launch(APP_FILES);
  else if(x<ix+gap*3)launch(APP_SETTINGS);
  else launch(APP_BROWSER);
  draw_desktop(f);return;
 }
 if(x<100&&y<bar+190){if(y<bar+100)launch(APP_FILES);else launch(APP_PHOTOS);draw_desktop(f);return;}
 if(window_open&&!window_minimized){
  int ww=window_maximized?w-36:(w<700?w-36:650),wh=window_maximized?h-bar-120:(w<700?300:410);
  int wx=(w-ww)/2,wy=window_maximized?bar+10:(h-wh-(w<700?84:106))/2;
  if(y>=wy&&y<wy+48){
   if(x<wx+34){window_open=0;window_minimized=0;}
   else if(x<wx+56)window_minimized=1;
   else if(x<wx+80)window_maximized=!window_maximized;
   draw_desktop(f);return;
  }
  if(active_app==APP_HOME&&y>wy+wh-76){launchpad=1;draw_desktop(f);return;}
 }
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
/* Modern MyOS pointer: crisp white fill, dark outline, cyan detail and soft shadow. */
#define CUR_W 14
#define CUR_H 22
#define CUR_SAVE_W 16
#define CUR_SAVE_H 24
static const uint16_t cursor_shape[CUR_H]={
 0x0001,0x0003,0x0007,0x000F,0x001F,0x003F,0x007F,0x00FF,
 0x01FF,0x03FF,0x07FF,0x0FFF,0x1FFF,0x1FFF,0x1F9F,0x1E1F,
 0x1C3F,0x187F,0x10FF,0x00FE,0x007C,0x0038
};
static uint32_t saved[CUR_SAVE_H][CUR_SAVE_W];
static int cx,cy,drawn=0;
static int cursor_pixel(int x,int y){
 return x>=0&&x<CUR_W&&y>=0&&y<CUR_H&&(cursor_shape[y]&(1U<<x));
}
static void cursor_restore(struct limine_framebuffer*f){
 int x,y;if(!drawn)return;
 for(y=0;y<CUR_SAVE_H;y++)for(x=0;x<CUR_SAVE_W;x++)
  put(f,cx+x,cy+y,saved[y][x]);
 drawn=0;
}
static void cursor_draw(struct limine_framebuffer*f){
 int x,y;
 uint32_t shadow=rgb(f,12,25,48),outline=rgb(f,12,22,38);
 uint32_t white=rgb(f,250,252,255),cyan=rgb(f,75,220,245);
 for(y=0;y<CUR_SAVE_H;y++)for(x=0;x<CUR_SAVE_W;x++)
  if(cx+x<(int)f->width&&cy+y<(int)f->height)
   saved[y][x]=get(f,cx+x,cy+y);
 /* Offset shadow gives the pointer a subtle floating appearance. */
 for(y=0;y<CUR_H;y++)for(x=0;x<CUR_W;x++)
  if(cursor_pixel(x,y))put(f,cx+x+2,cy+y+2,shadow);
 /* Draw a dark silhouette, then a bright inset. */
 for(y=0;y<CUR_H;y++)for(x=0;x<CUR_W;x++)if(cursor_pixel(x,y)){
  int inside=cursor_pixel(x-1,y)&&cursor_pixel(x+1,y)&&
             cursor_pixel(x,y-1)&&cursor_pixel(x,y+1);
  put(f,cx+x,cy+y,inside?white:outline);
 }
 /* A restrained cyan highlight on the lower shaft. */
 for(y=15;y<20;y++)if(cursor_pixel(2,y))put(f,cx+2,cy+y,cyan);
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
      handle_click(f,cx,cy);
    }
    oldbuttons=packet[0]&7;cursor_draw(f);
   }
  }else __asm__ volatile("pause");
 }
}
