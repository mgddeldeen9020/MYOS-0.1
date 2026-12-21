/* MyOS 0.4: first Windows-inspired graphical desktop shell. */
#include <stdint.h>
#include "desktop.h"

static uint32_t rgb(struct limine_framebuffer *f,uint8_t r,uint8_t g,uint8_t b){
 uint64_t rm=f->red_mask_size?(((uint64_t)1<<f->red_mask_size)-1):0;
 uint64_t gm=f->green_mask_size?(((uint64_t)1<<f->green_mask_size)-1):0;
 uint64_t bm=f->blue_mask_size?(((uint64_t)1<<f->blue_mask_size)-1):0;
 return (uint32_t)(((uint64_t)r*rm/255<<f->red_mask_shift)|
 ((uint64_t)g*gm/255<<f->green_mask_shift)|((uint64_t)b*bm/255<<f->blue_mask_shift));
}
static void box(struct limine_framebuffer*f,uint64_t x,uint64_t y,uint64_t w,uint64_t h,uint32_t c){
 uint64_t a,b,xe=x+w<f->width?x+w:f->width,ye=y+h<f->height?y+h:f->height;
 volatile uint32_t*p=(volatile uint32_t*)f->address;
 for(b=y;b<ye;b++)for(a=x;a<xe;a++)p[b*(f->pitch/4)+a]=c;
}
static const uint8_t font[26][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
{14,4,4,4,4,4,14},{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
{17,17,17,17,17,17,14},{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31}};
static void text(struct limine_framebuffer*f,uint64_t x,uint64_t y,const char*s,uint32_t c,uint64_t z){
 while(*s){char q=*s++;if(q>='a'&&q<='z')q=(char)(q-'a'+'A');if(q>='A'&&q<='Z'){
 const uint8_t*g=font[(unsigned)(q-'A')];unsigned r,k;for(r=0;r<7;r++)for(k=0;k<5;k++)
 if(g[r]&(1U<<(4-k)))box(f,x+k*z,y+r*z,z,z,c);}x+=6*z;}
}
static void icon(struct limine_framebuffer*f,uint64_t x,uint64_t y,const char*n,uint32_t tile,uint32_t white){
 box(f,x,y,42,36,tile);box(f,x+7,y+7,28,2,white);box(f,x+7,y+14,22,2,white);box(f,x+7,y+21,17,2,white);
 text(f,x,y+43,n,white,1);
}
void desktop_draw(struct limine_framebuffer*f){
 uint64_t x,y,w=f->width,h=f->height,th=h>480?46:34,ty=h-th;
 uint32_t white=rgb(f,245,249,255),dark=rgb(f,19,30,48),blue=rgb(f,0,120,215),panel=rgb(f,237,243,250),accent=rgb(f,0,174,239);
 for(y=0;y<h;y++)for(x=0;x<w;x++)box(f,x,y,1,1,rgb(f,8+(uint8_t)(y*10/(h?h:1)),45+(uint8_t)(y*35/(h?h:1)),92+(uint8_t)(y*65/(h?h:1))));
 icon(f,24,25,"FILES",rgb(f,210,155,45),white);
 icon(f,24,108,"SETTINGS",rgb(f,70,135,205),white);
 icon(f,24,191,"BROWSER",rgb(f,45,165,130),white);
 /* Main welcome window. */
 {uint64_t ww=w>760?560:w*3/4,wh=h>560?330:h/2,wx=(w-ww)/2,wy=(ty-wh)/2;
 box(f,wx+7,wy+8,ww,wh,dark);box(f,wx,wy,ww,wh,panel);box(f,wx,wy,ww,34,blue);
 text(f,wx+14,wy+12,"MYOS DESKTOP",white,1);box(f,wx+ww-27,wy+10,12,12,rgb(f,220,70,70));
 text(f,wx+28,wy+70,"WELCOME TO MYOS",dark,2);text(f,wx+30,wy+112,"YOUR PC YOUR WAY",blue,1);
 box(f,wx+30,wy+150,ww-60,2,rgb(f,205,220,235));
 text(f,wx+30,wy+180,"FILES",dark,1);text(f,wx+30,wy+205,"SETTINGS",dark,1);text(f,wx+30,wy+230,"BROWSER",dark,1);
 box(f,wx+ww-116,wy+wh-48,88,28,blue);text(f,wx+ww-95,wy+wh-39,"OK",white,1);}
 /* Taskbar and Start/Search controls (visual in this milestone). */
 box(f,0,ty,w,th,rgb(f,14,24,40));box(f,0,ty,w,1,rgb(f,75,125,170));
 box(f,10,ty+6,76,th-12,blue);text(f,24,ty+(th>40?17:11),"START",white,1);
 box(f,100,ty+7,w>260?180:90,th-14,rgb(f,35,48,65));text(f,112,ty+(th>40?17:11),"SEARCH",white,1);
 box(f,300,ty+10,22,22,accent);box(f,307,ty+14,8,14,white);
 text(f,w>120?w-78:8,ty+(th>40?17:11),"MYOS",white,1);
 /* Start menu preview. */
 if(h>420&&w>500){uint64_t ph=h/2,py=ty-ph-8;box(f,12,py,300,ph,rgb(f,20,34,55));box(f,12,py,300,3,accent);
 text(f,30,py+22,"MYOS START",white,1);text(f,30,py+62,"FILES",white,1);
 text(f,30,py+92,"SETTINGS",white,1);text(f,30,py+122,"BROWSER",white,1);}
}
