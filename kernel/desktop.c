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
static void draw_card(struct limine_framebuffer*f,int x,int y,int w,int h,uint32_t fill,uint32_t edge){
 roundrect(f,x+2,y+5,w,h,20,C(f,20,35,58));roundrect(f,x,y,w,h,20,fill);
 rect(f,x+20,y+1,w-40,1,edge);
}
static void draw_desktop(struct limine_framebuffer*f){
 int w=(int)f->width,h=(int)f->height,x,y;
 int small=w<700,bar=small?38:48;
 int dh=small?82:94;
 int dw=small?w-24:500;
 uint32_t white=C(f,255,255,255),ink=C(f,30,43,68);
 uint32_t muted=C(f,104,121,148),blue=C(f,67,125,245);
 uint32_t panel=C(f,250,252,255),panel2=C(f,239,245,253);
 uint32_t border=C(f,220,229,242);
 dock_w=dw;dock_x=(w-dw)/2;dock_y=h-dh-(small?8:18);

 /* Bright 2026 wallpaper: cool sky gradient with soft color blooms. */
 for(y=0;y<h;y++){
  int t=(y*255)/(h?h:1);
  rect(f,0,y,w,1,C(f,218-t/5,237-t/7,255));
 }
 for(y=0;y<h;y+=2)for(x=0;x<w;x+=2){
  int dx=x-(w*3/4),dy=y-(h/3);
  int r=(w<h?w:h)/2;
  if(dx*dx+dy*dy<r*r){
   int k=255-(dx*dx+dy*dy)/(r?r:1);
   if(k<0)k=0;if(k>255)k=255;
   put(f,x,y,C(f,220-k/12,218-k/9,255));
  }
  dx=x-w/5;dy=y-h*3/4;
  if(dx*dx+dy*dy<(r/2)*(r/2))put(f,x,y,C(f,185,224,250));
 }

 /* Airy floating menu bar. */
 roundrect(f,10,8,w-20,bar-10,15,C(f,250,253,255));
 label(f,24,small?19:20,"MYOS",ink,small?1:2);
 label(f,small?78:112,small?20:22,"FILE",muted,1);
 label(f,small?120:164,small?20:22,"EDIT",muted,1);
 if(!small)label(f,216,22,"VIEW",muted,1);
 label(f,w-(small?92:142),small?20:22,"WIFI",muted,1);
 label(f,w-(small?48:76),small?20:22,"100",muted,1);

 /* Desktop shortcuts with consistent spacing. */
 app(f,small?14:30,bar+24,C(f,67,139,239),"FILES");
 app(f,small?14:30,bar+105,C(f,242,165,93),"PHOTOS");
 if(!small){
  app(f,30,bar+186,C(f,65,181,151),"MUSIC");
  app(f,30,bar+267,C(f,130,112,235),"BROWSER");
 }

 /* Main app window: clean titlebar, sidebar and bright content surface. */
 if(window_open&&!window_minimized){
  int ww=window_maximized?w-28:(small?w-24:720);
  int wh=window_maximized?h-bar-dh-44:(small?(h>620?350:290):470);
  int wx=(w-ww)/2,wy=window_maximized?bar+8:(h-wh-dh)/2;
  if(wy<bar+8)wy=bar+8;
  draw_card(f,wx,wy,ww,wh,panel,border);
  roundrect(f,wx,wy,ww,52,20,C(f,246,249,254));
  rect(f,wx,wy+28,ww,24,C(f,246,249,254));
  roundrect(f,wx+17,wy+19,12,12,6,C(f,255,103,112));
  roundrect(f,wx+39,wy+19,12,12,6,C(f,255,195,77));
  roundrect(f,wx+61,wy+19,12,12,6,C(f,54,195,125));
  label(f,wx+ww/2-24,wy+22,"MYOS",ink,1);

  /* Sidebar rail. */
  rect(f,wx+1,wy+52,small?72:150,wh-53,C(f,242,246,252));
  label(f,wx+14,wy+75,"HOME",blue,1);
  if(!small){
   label(f,wx+14,wy+111,"APPS",muted,1);
   label(f,wx+14,wy+143,"FILES",muted,1);
   label(f,wx+14,wy+175,"SETTINGS",muted,1);
   rect(f,wx+150,wy+52,1,wh-53,border);
  }

  int left=wx+(small?88:174);
  int avail=ww-(small?104:198);
  if(active_app==APP_HOME){
   label(f,left,wy+83,"GOOD TO SEE YOU",ink,small?1:2);
   label(f,left,wy+111,"WELCOME TO YOUR NEW DESKTOP",muted,1);
   /* Hero gradient-like card. */
   roundrect(f,left,wy+132,avail,small?82:112,16,C(f,91,145,245));
   roundrect(f,left+avail/2,wy+132,avail/2,small?82:112,16,C(f,128,125,239));
   label(f,left+16,wy+154,"YOUR SPACE",white,1);
   label(f,left+16,wy+177,"CREATE SOMETHING GREAT",white,1);
   /* Quick launch tiles. */
   label(f,left,wy+(small?238:275),"QUICK ACCESS",ink,1);
   int tilew=(avail-12)/2;
   roundrect(f,left,wy+(small?251:292),tilew,small?48:66,12,panel2);
   roundrect(f,left+tilew+12,wy+(small?251:292),tilew,small?48:66,12,panel2);
   label(f,left+12,wy+(small?270:317),"MY FILES",ink,1);
   label(f,left+tilew+24,wy+(small?270:317),"SETTINGS",ink,1);
  }else{
   const char*t=active_app==APP_FILES?"FILES":active_app==APP_PHOTOS?"PHOTOS":active_app==APP_SETTINGS?"SETTINGS":active_app==APP_BROWSER?"BROWSER":"MUSIC";
   label(f,left,wy+88,t,ink,2);
   label(f,left,wy+116,"YOUR WORKSPACE",muted,1);
   rect(f,left,wy+135,avail,1,border);
   if(active_app==APP_FILES||active_app==APP_SETTINGS){
    roundrect(f,left,wy+153,avail,small?54:66,13,panel2);
    label(f,left+14,wy+177,active_app==APP_FILES?"DOCUMENTS":"DISPLAY AND THEME",ink,1);
    roundrect(f,left,wy+218,avail,small?54:66,13,panel2);
    label(f,left+14,wy+242,active_app==APP_FILES?"DOWNLOADS":"SYSTEM PREFERENCES",ink,1);
   }else{
    roundrect(f,left,wy+153,avail,wh-185,14,panel2);
    label(f,left+14,wy+180,"COMING SOON",muted,1);
   }
  }
 }

 /* Centered floating dock with soft shadow and colorful app tiles. */
 roundrect(f,dock_x+2,dock_y+5,dock_w,dh,25,C(f,143,165,194));
 roundrect(f,dock_x,dock_y,dock_w,dh,25,C(f,250,252,255));
 int gap=(dock_w-72)/4,ix=dock_x+14;
 app(f,ix,dock_y+8,C(f,67,139,239),"HOME");
 app(f,ix+gap,dock_y+8,C(f,64,177,145),"FILES");
 app(f,ix+gap*2,dock_y+8,C(f,133,112,235),"SETTINGS");
 app(f,ix+gap*3,dock_y+8,C(f,238,133,104),"WEB");

 /* App launcher overlay. */
 if(launchpad){
  roundrect(f,18,bar+12,w-36,h-bar-dh-42,24,C(f,248,251,255));
  label(f,42,bar+35,"APP LIBRARY",ink,2);
  label(f,42,bar+65,"ALL YOUR FAVORITE APPS",muted,1);
  app(f,42,bar+96,C(f,64,177,145),"FILES");
  app(f,126,bar+96,C(f,242,165,93),"PHOTOS");
  app(f,210,bar+96,C(f,133,112,235),"SETTINGS");
  app(f,294,bar+96,C(f,238,133,104),"BROWSER");
  if(w>430)app(f,378,bar+96,C(f,65,181,151),"MUSIC");
 }
 if(menu_open){
  roundrect(f,12,bar+3,174,132,15,C(f,250,252,255));
  label(f,26,bar+20,"MYOS MENU",ink,1);
  label(f,26,bar+48,"ABOUT MYOS",muted,1);
  label(f,26,bar+75,"DESKTOP",muted,1);
  label(f,26,bar+102,"SETTINGS",muted,1);
 }
}
static void launch(int a){active_app=a;window_open=1;window_minimized=0;launchpad=0;menu_open=0;}
static void handle_click(struct limine_framebuffer*f,int x,int y){
 int w=(int)f->width,h=(int)f->height,bar=w<700?38:48;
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
  int ww=window_maximized?w-28:(w<700?w-24:720),wh=window_maximized?h-bar-(w<700?82:94)-44:(w<700?(h>620?350:290):470);
  int wx=(w-ww)/2,wy=window_maximized?bar+8:(h-wh-(w<700?82:94))/2;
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
  if(cx+x<(int)f->width&&cy+y<(int)f->height)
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
static int keyboard_init(void){
 if(!wait_input())return 0;
 outb(0x64,0xAE);
 if(!wait_input())return 0;
 outb(0x60,0xF4);
 if(!wait_output())return 0;
 return inb(0x60)==0xFA;
}
static void handle_key(struct limine_framebuffer*f,uint8_t code){
 if(code&0x80U)return;
 switch(code){
  case 0x01: /* Escape closes transient UI, then the active window. */
   if(launchpad||menu_open){launchpad=0;menu_open=0;}
   else if(window_open){window_minimized=1;}
   break;
  case 0x02: launch(APP_HOME);break;     /* 1 */
  case 0x03: launch(APP_FILES);break;    /* 2 */
  case 0x04: launch(APP_SETTINGS);break; /* 3 */
  case 0x05: launch(APP_BROWSER);break;  /* 4 */
  case 0x06: launch(APP_PHOTOS);break;   /* 5 */
  case 0x0F: launch((active_app+1)%6);break; /* Tab */
  case 0x3B: launch(APP_HOME);break;     /* F1 */
  case 0x3C: launch(APP_FILES);break;    /* F2 */
  case 0x3D: launch(APP_SETTINGS);break; /* F3 */
  case 0x3E: launch(APP_BROWSER);break;  /* F4 */
  default:return;
 }
 draw_desktop(f);
}
void desktop_run(struct limine_framebuffer*f){
 uint8_t packet[3]={0,0,0},idx=0,oldbuttons=0;
 int mouse=mouse_init(),keyboard=keyboard_init();
 cx=(int)(f->width/2);cy=(int)(f->height/2);
 draw_desktop(f);cursor_draw(f);
 for(;;){
  uint8_t status=inb(0x64);
  if(status&1U){
   uint8_t v=inb(0x60);
   if(status&0x20U){
    if(!mouse)continue;
    if(idx==0&&!(v&0x08U))continue;
    packet[idx++]=v;
    if(idx==3){
     int nx,ny,max_x,max_y;
     idx=0;
     nx=cx+(int8_t)packet[1];ny=cy-(int8_t)packet[2];
     if(nx<0)nx=0;if(ny<0)ny=0;
     max_x=(int)f->width-CUR_SAVE_W;
     max_y=(int)f->height-CUR_SAVE_H;
     if(max_x<0)max_x=0;if(max_y<0)max_y=0;
     if(nx>max_x)nx=max_x;if(ny>max_y)ny=max_y;
     cursor_restore(f);cx=nx;cy=ny;
     if((packet[0]&1U)&&!(oldbuttons&1U))handle_click(f,cx,cy);
     oldbuttons=packet[0]&7U;cursor_draw(f);
    }
   }else if(keyboard){
    handle_key(f,v);
    cursor_restore(f);cursor_draw(f);
   }
  }else{
   __asm__ volatile("pause");
  }
 }
}
