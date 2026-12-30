typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define REG_DISPCNT (*(volatile u16*)0x04000000)
#define REG_VCOUNT (*(volatile u16*)0x04000006)
#define REG_KEYS (*(volatile u16*)0x04000130)
#define VRAM ((volatile u16*)0x06000000)
#define SRAM ((volatile u8*)0x0E000000)
static u16 *BB=(u16*)0x02000000;
#include "font.h"
#include "sprites.h"
#include "media.h"
static void draw_bg(int idx){const u32*src=(const u32*)(MEDIA_BIN+BG_OFF[idx]);u32*dst=(u32*)BB;
 for(int i=0;i<19200;i++)dst[i]=src[i];}
#define RGB(r,g,b) ((u16)((r)|((g)<<5)|((b)<<10)))
static u32 rng=1234567;
static int mapid;
static int gframe,musicmode,chestdone,shake,playframes;
static void snd_init(void){*(volatile u16*)0x04000084=0x0080; /* SOUNDCNT_X: sonido on */
 *(volatile u16*)0x04000080=0xFF77; /* PSG L/R volumen */
 *(volatile u16*)0x04000082=0x0B06; /* DirectSound A: vol 100%, L+R, reset FIFO */
 *(volatile u16*)0x04000100=64512;  /* Timer0: 16384 Hz para el PCM */
 *(volatile u16*)0x04000102=0x0080;}
static void beep(int hz,int vol){int f=2048-(131072/hz);if(f<0)f=0;if(f>2047)f=2047;
 *(volatile u16*)0x04000060=0;*(volatile u16*)0x04000062=(vol<<12)|(2<<6)|0x20;*(volatile u16*)0x04000064=0x8000|f;}
/* Musica PCM muestreada: 8 temas en la ROM, DMA1 alimenta el FIFO A en bucle.
   musicmode: 0 pueblo/campo 1 batalla 2 titulo 3 cueva/torre 4 desierto
   5 cafe 6 pasarela 7 final (Santuario). */
static int cur_track=-1,track_frames;
static void music_tick(void){
 int trk=(mapid==17&&musicmode==3)?7:(mapid==13&&musicmode==0)?5:musicmode;
 if(trk<0||trk>7)trk=0;
 if(trk!=cur_track||track_frames>=TRK_FRAMES[trk]-6){
  cur_track=trk;track_frames=0;
  *(volatile u16*)0x040000C6=0;                       /* DMA1 off */
  *(volatile u32*)0x040000BC=(u32)(MEDIA_BIN+TRK_OFF[trk]); /* DMA1SAD */
  *(volatile u32*)0x040000C0=0x040000A0;              /* DMA1DAD: FIFO A */
  *(volatile u16*)0x040000C4=4;                       /* DMA1CNT_L */
  *(volatile u16*)0x04000082=0x0B06;                  /* reset FIFO */
  *(volatile u16*)0x040000C6=0xB640;                  /* DMA1CNT_H repeat+32bit+sound timing+on */
 }else track_frames++;}
static void fade(int out){*(volatile u16*)0x04000050=0x00FF;for(int i=0;i<=16;i++){*(volatile u16*)0x04000054=out?i:16-i;
  while(REG_VCOUNT>=160);while(REG_VCOUNT<160);music_tick();}if(!out)*(volatile u16*)0x04000054=0;}
static u32 rnd(void){rng=rng*1664525+1013904223;return rng>>16;}
static int rndn(int n){return rnd()%n;}
static void vsync(void){while(REG_VCOUNT>=160);while(REG_VCOUNT<160);}
static int obj_world;
static void obj_init(void){
 volatile u8*obj=(volatile u8*)0x06014000;
 for(unsigned i=0;i<sizeof(HERO_OBJ);i++)obj[i]=HERO_OBJ[i];
 volatile u16*pal=(volatile u16*)0x05000200;
 for(int b=0;b<4;b++)for(int i=0;i<16;i++)pal[b*16+i]=HERO_OBJ_PAL[b][i];
 volatile u16*oam=(volatile u16*)0x07000000;
 for(int i=0;i<128;i++){oam[i*4]=160;oam[i*4+1]=240;oam[i*4+2]=0;oam[i*4+3]=0;}
 *(volatile u16*)0x0400000C=2; /* BG2 prioridad 2: OBJ queda encima del bitmap */}
static void obj_set(int slot,int x,int y,int who,int dir,int frame){
 volatile u16*oam=(volatile u16*)0x07000000;
 if(x<-16||x>=240||y<-32||y>=160){oam[slot*4]=160;oam[slot*4+1]=240;return;}
 oam[slot*4]=(y&255)|(2<<14);
 oam[slot*4+1]=(x&511)|(2<<14);
 oam[slot*4+2]=(512+((who*4+dir)*2+frame)*8)|(who<<12); /* bitmap mode OBJ tiles start at 512 */}
static void flip(void){gframe++;playframes++;music_tick();
 REG_DISPCNT=obj_world?0x1443:0x0403;obj_world=0;vsync();
 *(volatile u32*)0x040000D4=(u32)BB; *(volatile u32*)0x040000D8=0x06000000;
 *(volatile u32*)0x040000DC=0x84000000|19200;}
static void px(int x,int y,u16 c){if(x>=0&&x<240&&y>=0&&y<160)BB[y*240+x]=c;}
static void rect(int x,int y,int w,int h,u16 c){int x1=x+w,y1=y+h;if(x<0)x=0;if(y<0)y=0;if(x1>240)x1=240;if(y1>160)y1=160;
 if(x>=x1||y>=y1)return;
 for(int j=y;j<y1;j++){u16*p=BB+j*240+x;int n=x1-x;
  if(n>=4&&(x&1)){*p++=c;n--;}
  if(n>=2){u32 cc=c|((u32)c<<16);u32*q=(u32*)p;int m=n>>1;while(m--)*q++=cc;p=(u16*)q;n&=1;}
  if(n)*p=c;}}
static void frame(int x,int y,int w,int h,u16 c){rect(x,y,w,1,c);rect(x,y+h-1,w,1,c);rect(x,y,1,h,c);rect(x+w-1,y,1,h,c);}
static void circ(int cx,int cy,int r,u16 c){int x=r;
 for(int y=0;y<=r;y++){while(x>0&&x*x+y*y>r*r)x--;
  if(x*x+y*y>r*r)break;
  rect(cx-x,cy+y,2*x+1,1,c);if(y)rect(cx-x,cy-y,2*x+1,1,c);}}
static void ellip(int cx,int cy,int rx,int ry,u16 c){int x=rx;
 for(int y=0;y<=ry;y++){while(x>0&&x*x*ry*ry+y*y*rx*rx>rx*rx*ry*ry)x--;
  if(x*x*ry*ry+y*y*rx*rx>rx*rx*ry*ry)break;
  rect(cx-x,cy+y,2*x+1,1,c);if(y)rect(cx-x,cy-y,2*x+1,1,c);}}
static void line(int x0,int y0,int x1,int y1,u16 c){int dx=x1-x0,dy=y1-y0,n=dx<0?-dx:dx;int m=dy<0?-dy:dy;if(m>n)n=m;if(!n){px(x0,y0,c);return;}
 for(int i=0;i<=n;i++)px(x0+dx*i/n,y0+dy*i/n,c);}
static void tri(int x,int y,int w,int h,u16 c){for(int j=0;j<h;j++){int ww=w*j/h;rect(x+(w-ww)/2,y+j,ww,1,c);}}
static void blit_spr(int x,int y,const Sprite*sp){
 for(int j=0;j<sp->h;j++){int yy=y+j;if(yy<0||yy>=160)continue;
  const u8*row=sp->px+j*sp->w;
  for(int i=0;i<sp->w;i++){int xx=x+i;u8 v=row[i];
   if(v&&xx>=0&&xx<240)BB[yy*240+xx]=sp->pal[v];}}}
static int slen(const char*s){int n=0;while(s[n])n++;return n;}
static void numstr(char*b,int v){char t[12];int i=0,j=0;if(v<0){b[j++]='-';v=-v;}if(!v)t[i++]='0';while(v){t[i++]='0'+v%10;v/=10;}while(i)b[j++]=t[--i];b[j]=0;}
static void text(int x,int y,const char*s,u16 c){for(int i=0;s[i];i++){unsigned char ch=s[i];int idx;
 if(ch>=32&&ch<127)idx=ch-32;else if(ch>=128&&ch<128+9)idx=95+ch-128;else idx=0;
 for(int j=0;j<8;j++){u8 bits=FONT[idx][j];for(int k=0;k<8;k++)if(bits&(0x80>>k))px(x+i*8+k,y+j,c);}}}
static void text2(int x,int y,const char*s,u16 c,int sc){for(int i=0;s[i];i++){unsigned char ch=s[i];int idx=(ch>=32&&ch<127)?ch-32:0;
 for(int j=0;j<8;j++){u8 bits=FONT[idx][j];for(int k=0;k<8;k++)if(bits&(0x80>>k))rect(x+(i*8+k)*sc,y+j*sc,sc,sc,c);}}}
static void ctext(int y,const char*s,u16 c){text((240-slen(s)*8)/2,y,s,c);}
static void scat(char*b,const char*t){int o=0;while(b[o])o++;int i=0;while(t[i])b[o++]=t[i++];b[o]=0;}
static void ncat(char*b,int v){char t[12];numstr(t,v);scat(b,t);}
/* texto con salto de linea automatico (maxc caracteres por linea, hasta 3 lineas) */
static void text_wrap(int x,int y,int maxc,const char*s,u16 c){int i=0,l=0;char b[40];
 while(s[i]&&l<4){int n=0,last=-1;while(s[i+n]&&n<maxc){if(s[i+n]==' ')last=n;n++;}
  if(s[i+n]&&last>0)n=last;
  for(int k=0;k<n;k++)b[k]=s[i+k];b[n]=0;text(x,y+l*11,b,c);i+=n;while(s[i]==' ')i++;l++;}}
static u16 keys,prev;
static void poll(void){prev=keys;keys=~REG_KEYS&0x3FF;rng+=keys+1;}
#define DOWN(k) (keys&(1<<(k)))
#define HIT(k) ((keys&(1<<(k)))&&!(prev&(1<<(k))))
enum{K_A,K_B,K_SEL,K_START,K_R,K_L,K_U,K_D,K_RT,K_LT};
static void waitkey(void){while(1){poll();if(HIT(K_A)||HIT(K_B)||HIT(K_START))return;flip();}}
static void box(int x,int y,int w,int h){rect(x,y,w,h,RGB(4,6,18));frame(x,y,w,h,RGB(31,24,8));frame(x+2,y+2,w-4,h-4,RGB(20,14,4));
 px(x+4,y+4,RGB(31,10,20));px(x+w-5,y+4,RGB(10,25,31));px(x+4,y+h-5,RGB(10,25,31));px(x+w-5,y+h-5,RGB(31,10,20));}
static void msg(const char*a,const char*b){box(8,116,224,40);text(16,124,a,RGB(31,31,31));if(b)text(16,136,b,RGB(28,28,20));flip();waitkey();}
/* heroes */
typedef struct{const char*name,*cls,*esp;int hp,mhp,mp,mmp,atk,def,lv,xp,spd,status,sturn,defending;u16 hair,dress,acc;}Hero;
static Hero H[4];
static int gold,potions,ethers,antidotes,bigpotions,feathers,bossdone,pxx,pyy,dir,steps,battles;
static int boss2done,chest2done,equiptier;static int boss3done,chest3done,affinity,queststage,questkills;static int heroequip[4];static int fashionwins,cafedrinks,gardenchest,retmap;static int bossx[5],chestx[5]; /* caps 4-8 */
/* v2.1.0 archipielago: reservas Izan/Dario, 8 clases, 7 islas, reliquias/sellos/runas */
static Hero R[2];static int hero_id[4],hero_class[4],res_id[2],res_class[2],res_joined[2];
static int isl_boss[7],isl_chest[7],relics,sellos,runas,lastsearch;
static const char*CLSN[8]={"Espadachina","Maga","Sanadora","Arquera","Paladina","Druida","Invocadora","Ladrona"};
static const char*CLSD[8]={"Ataque equilibrado","Magia potente","Curacion grupal","Ataque veloz","Defensa y apoyo","Apoyo versatil","Varias invocaciones","Golpe critico"};
static const int CLSMOD[8][5]={{2,0,0,4,0},{0,0,0,-4,8},{0,1,0,0,6},{1,0,3,-2,0},{0,3,-1,10,2},{0,1,0,4,6},{0,0,1,-4,10},{2,-1,4,-4,0}}; /* atk def spd hp mp */
static void copy_hero(Hero*d,const Hero*src){d->name=src->name;d->cls=src->cls;d->esp=src->esp;
 d->hp=src->hp;d->mhp=src->mhp;d->mp=src->mp;d->mmp=src->mmp;d->atk=src->atk;d->def=src->def;
 d->lv=src->lv;d->xp=src->xp;d->spd=src->spd;d->status=src->status;d->sturn=src->sturn;
 d->defending=src->defending;d->hair=src->hair;d->dress=src->dress;d->acc=src->acc;}
static int sprite_of(int i){int id=hero_id[i];return id<4?id:id==4?3:0;}
static void class_delta(Hero*h,int from,int to){for(int k=0;k<5;k++){int d=CLSMOD[to][k]-(from>=0?CLSMOD[from][k]:0);
 if(k==0)h->atk+=d;if(k==1)h->def+=d;if(k==2)h->spd+=d;
 if(k==3){h->mhp+=d;if(d>0)h->hp+=d;if(h->hp>h->mhp)h->hp=h->mhp;}
 if(k==4){h->mmp+=d;if(d>0)h->mp+=d;if(h->mp>h->mmp)h->mp=h->mmp;}}}
static void newgame(void){
 const char*nm[4]={"Aria","Lyra","Sana","Kaede"};const char*cl[4]={"Espadachina","Maga","Sanadora","Arquera"};
 const char*es[4]={"Corte Aurora","Nova Estelar","Luz Renaciente","Lluvia de Flechas"};
 u16 hair[4]={RGB(31,18,22),RGB(12,10,28),RGB(31,26,14),RGB(8,22,14)};
 u16 dr[4]={RGB(26,6,12),RGB(10,8,26),RGB(28,28,30),RGB(6,18,10)};
 u16 ac[4]={RGB(31,24,8),RGB(10,25,31),RGB(31,14,20),RGB(31,20,6)};
 int hp[4]={62,44,50,52},mp[4]={18,34,30,20},at[4]={15,11,9,13},df[4]={7,4,5,6},sp[4]={12,9,10,14};
 for(int i=0;i<4;i++){H[i].name=nm[i];H[i].cls=cl[i];H[i].esp=es[i];H[i].hp=H[i].mhp=hp[i];H[i].mp=H[i].mmp=mp[i];
  H[i].atk=at[i];H[i].def=df[i];H[i].spd=sp[i];H[i].status=0;H[i].sturn=0;H[i].defending=0;H[i].lv=1;H[i].xp=0;H[i].hair=hair[i];H[i].dress=dr[i];H[i].acc=ac[i];}
 gold=120;potions=3;ethers=2;antidotes=1;bigpotions=0;feathers=0;bossdone=0;chestdone=0;boss2done=0;chest2done=0;equiptier=0;boss3done=0;chest3done=0;affinity=0;queststage=0;questkills=0;fashionwins=0;cafedrinks=0;gardenchest=0;retmap=0;for(int i=0;i<5;i++){bossx[i]=0;chestx[i]=0;}for(int i=0;i<4;i++)heroequip[i]=0;mapid=0;pxx=15;pyy=12;dir=1;steps=0;battles=0;playframes=0;
 for(int i=0;i<4;i++){hero_id[i]=i;hero_class[i]=i;class_delta(&H[i],-1,i);}
 {const char*rn[2]={"Izan","Dario"};int rhp[2]={58,46},rmp[2]={16,32},rat[2]={14,10},rdf[2]={8,4},rsp[2]={10,11};
  for(int i=0;i<2;i++){R[i].name=rn[i];R[i].cls=i?"Invocador":"Paladin";R[i].esp=i?"Llamado Astral":"Muro Sagrado";
   R[i].hp=R[i].mhp=rhp[i];R[i].mp=R[i].mmp=rmp[i];R[i].atk=rat[i];R[i].def=rdf[i];R[i].spd=rsp[i];
   R[i].status=0;R[i].sturn=0;R[i].defending=0;R[i].lv=1;R[i].xp=0;R[i].hair=hair[i*3];R[i].dress=dr[i*3];R[i].acc=ac[i];
   res_id[i]=4+i;res_class[i]=i?6:4;res_joined[i]=0;class_delta(&R[i],-1,res_class[i]);}}
 for(int i=0;i<7;i++){isl_boss[i]=0;isl_chest[i]=0;}relics=0;sellos=0;runas=0;lastsearch=-100;}
/* save SRAM */
static void save(void){u8 b[192];for(int i=0;i<192;i++)b[i]=0;b[0]='C';b[1]='C';b[2]='G';b[3]='8';
 int o=4;for(int i=0;i<4;i++){b[o++]=H[i].lv;
  b[o++]=H[i].hp&255;b[o++]=H[i].hp>>8;b[o++]=H[i].mhp&255;b[o++]=H[i].mhp>>8;
  b[o++]=H[i].mp&255;b[o++]=H[i].mp>>8;b[o++]=H[i].mmp&255;b[o++]=H[i].mmp>>8;
  b[o++]=H[i].atk;b[o++]=H[i].def;b[o++]=H[i].xp&255;b[o++]=H[i].xp>>8;}
 b[o++]=gold&255;b[o++]=gold>>8;b[o++]=potions;b[o++]=ethers;b[o++]=bossdone;b[o++]=chestdone;
 b[o++]=antidotes;b[o++]=bigpotions;b[o++]=feathers;
 for(int k=0;k<4;k++)b[o++]=(steps>>(k*8))&255;
 b[o++]=battles&255;b[o++]=battles>>8;
 for(int k=0;k<4;k++)b[o++]=(playframes>>(k*8))&255;
 b[o++]=boss2done;b[o++]=chest2done;b[o++]=equiptier;b[o++]=boss3done;b[o++]=chest3done;b[o++]=affinity;b[o++]=queststage;b[o++]=questkills;for(int i=0;i<4;i++)b[o++]=heroequip[i];b[o++]=fashionwins;b[o++]=cafedrinks;b[o++]=gardenchest;for(int i=0;i<5;i++){b[o++]=bossx[i];b[o++]=chestx[i];}
 for(int i=0;i<4;i++)b[o++]=hero_id[i];for(int i=0;i<4;i++)b[o++]=hero_class[i];
 for(int i=0;i<2;i++)b[o++]=res_joined[i];for(int i=0;i<2;i++)b[o++]=res_id[i];for(int i=0;i<2;i++)b[o++]=res_class[i];
 for(int i=0;i<2;i++){b[o++]=R[i].lv;b[o++]=R[i].hp&255;b[o++]=R[i].hp>>8;b[o++]=R[i].mhp&255;b[o++]=R[i].mhp>>8;
  b[o++]=R[i].mp&255;b[o++]=R[i].mp>>8;b[o++]=R[i].mmp&255;b[o++]=R[i].mmp>>8;b[o++]=R[i].atk;b[o++]=R[i].def;
  b[o++]=R[i].xp&255;b[o++]=R[i].xp>>8;}
 for(int i=0;i<7;i++)b[o++]=isl_boss[i];for(int i=0;i<7;i++)b[o++]=isl_chest[i];
 b[o++]=relics;b[o++]=sellos;b[o++]=runas;
 for(int i=0;i<192;i++)SRAM[i]=b[i];}
static int load(void){
 if(SRAM[0]!='C'||SRAM[1]!='C'||SRAM[2]!='G')return 0;
 if(SRAM[3]=='8'||SRAM[3]=='7'||SRAM[3]=='6'||SRAM[3]=='5'||SRAM[3]=='4'||SRAM[3]=='3'||SRAM[3]=='2'){newgame();int o=4;
  for(int i=0;i<4;i++){H[i].lv=SRAM[o++];H[i].hp=SRAM[o]|(SRAM[o+1]<<8);o+=2;H[i].mhp=SRAM[o]|(SRAM[o+1]<<8);o+=2;
   H[i].mp=SRAM[o]|(SRAM[o+1]<<8);o+=2;H[i].mmp=SRAM[o]|(SRAM[o+1]<<8);o+=2;
   H[i].atk=SRAM[o++];H[i].def=SRAM[o++];H[i].xp=SRAM[o]|(SRAM[o+1]<<8);o+=2;}
  gold=SRAM[o]|(SRAM[o+1]<<8);o+=2;potions=SRAM[o++];ethers=SRAM[o++];bossdone=SRAM[o++];chestdone=SRAM[o++];
  if(SRAM[3]=='8'||SRAM[3]=='7'||SRAM[3]=='6'||SRAM[3]=='5'||SRAM[3]=='4'||SRAM[3]=='3'){antidotes=SRAM[o++];bigpotions=SRAM[o++];feathers=SRAM[o++];
   steps=0;for(int k=0;k<4;k++)steps|=SRAM[o++]<<(k*8);
   battles=SRAM[o]|(SRAM[o+1]<<8);o+=2;
   playframes=0;for(int k=0;k<4;k++)playframes|=SRAM[o++]<<(k*8);
   if(SRAM[3]=='8'||SRAM[3]=='7'||SRAM[3]=='6'||SRAM[3]=='5'||SRAM[3]=='4'){boss2done=SRAM[o++];chest2done=SRAM[o++];equiptier=SRAM[o++];if(SRAM[3]=='8'||SRAM[3]=='7'||SRAM[3]=='6'||SRAM[3]=='5'){boss3done=SRAM[o++];chest3done=SRAM[o++];affinity=SRAM[o++];queststage=SRAM[o++];questkills=SRAM[o++];for(int i=0;i<4;i++)heroequip[i]=SRAM[o++];if(SRAM[3]=='8'||SRAM[3]=='7'||SRAM[3]=='6'){fashionwins=SRAM[o++];cafedrinks=SRAM[o++];gardenchest=SRAM[o++];if(SRAM[3]=='8'||SRAM[3]=='7'){for(int i=0;i<5;i++){bossx[i]=SRAM[o++];chestx[i]=SRAM[o++];}
    if(SRAM[3]=='8'){for(int i=0;i<4;i++)hero_id[i]=SRAM[o++];for(int i=0;i<4;i++)hero_class[i]=SRAM[o++];
     for(int i=0;i<2;i++)res_joined[i]=SRAM[o++];for(int i=0;i<2;i++)res_id[i]=SRAM[o++];for(int i=0;i<2;i++)res_class[i]=SRAM[o++];
     for(int i=0;i<2;i++){R[i].lv=SRAM[o++];R[i].hp=SRAM[o]|(SRAM[o+1]<<8);o+=2;R[i].mhp=SRAM[o]|(SRAM[o+1]<<8);o+=2;
      R[i].mp=SRAM[o]|(SRAM[o+1]<<8);o+=2;R[i].mmp=SRAM[o]|(SRAM[o+1]<<8);o+=2;R[i].atk=SRAM[o++];R[i].def=SRAM[o++];
      R[i].xp=SRAM[o]|(SRAM[o+1]<<8);o+=2;}
     for(int i=0;i<7;i++)isl_boss[i]=SRAM[o++];for(int i=0;i<7;i++)isl_chest[i]=SRAM[o++];
     relics=SRAM[o++];sellos=SRAM[o++];runas=SRAM[o++];}}}}}}}
 else if(SRAM[3]=='1'){newgame();int o=4; /* formato v1.0/v1.1 (campos de 8 bits) */
  for(int i=0;i<4;i++){H[i].lv=SRAM[o++];H[i].hp=SRAM[o++];H[i].mhp=SRAM[o++];H[i].mp=SRAM[o++];H[i].mmp=SRAM[o++];H[i].atk=SRAM[o++];H[i].def=SRAM[o++];H[i].xp=SRAM[o++];}
  gold=SRAM[o]|(SRAM[o+1]<<8);o+=2;potions=SRAM[o++];ethers=SRAM[o++];bossdone=SRAM[o++];chestdone=SRAM[o];}
 else return 0;
 {const char*an[6]={"Aria","Lyra","Sana","Kaede","Izan","Dario"};
  const char*ae[6]={"Corte Aurora","Nova Estelar","Luz Renaciente","Lluvia de Flechas","Muro Sagrado","Llamado Astral"};
  for(int i=0;i<4;i++){if(hero_id[i]<0||hero_id[i]>5)hero_id[i]=i;if(hero_class[i]<0||hero_class[i]>7)hero_class[i]=i;
   H[i].name=an[hero_id[i]];H[i].esp=ae[hero_id[i]];H[i].cls=CLSN[hero_class[i]];}
  for(int i=0;i<2;i++){if(res_id[i]<0||res_id[i]>5)res_id[i]=4+i;if(res_class[i]<0||res_class[i]>7)res_class[i]=i?6:4;
   R[i].name=an[res_id[i]];R[i].esp=ae[res_id[i]];R[i].cls=CLSN[res_class[i]];}}
 for(int i=0;i<4;i++){if(H[i].lv<1)H[i].lv=1;if(H[i].mhp<1)H[i].mhp=1;if(H[i].hp>H[i].mhp)H[i].hp=H[i].mhp;if(H[i].mp>H[i].mmp)H[i].mp=H[i].mmp;}
 mapid=0;pxx=15;pyy=12;return 1;}
/* drawing characters */
static void girl(int x,int y,int i,int big,int walk){
 int bob=big?((walk>>3)&1):0;
 if(big)blit_spr(x,y+bob,GIRL_SPR[i]);
 else blit_spr(x,y,HERO_SPR[i*8+2+((walk>>3)&1)]);}
static void portrait(int x,int y,int i){box(x,y,44,44);blit_spr(x+2,y+2,PORT_SPR[i]);}
static void portrait_mini(int x,int y,int i){box(x,y,24,24);const Sprite*sp=PORT_SPR[i];
 for(int j=0;j<20;j++)for(int k=0;k<20;k++){u8 v=sp->px[(j*2)*sp->w+k*2];if(v)px(x+2+k,y+2+j,sp->pal[v]);}}
/* maps 30x20 */
#include "maps.h"
static const char*FIELD[20]={
"TTTTTTTTTTTTXXTTTTTTTTTTTTTTTT",
"T....F..gggg.,,.......F..ggg.T",
"T..TT........,,....C....TT...T",
"T......C.....,,..............T",
"T..F..gggg...,,.....F....C...T",
"T.....TT.....,,..............T",
"T............,,....TT........T",
"T..C....F....,,..............T",
"T............,,......F...TT..T",
"T..TT........,,.............NT",
"T..ggggF.....,,....C...gggg..T",
"T............,,..............T",
"T..F....TT...,,..ggggF.......T",
"T............,,..............T",
"T.....C......,,....TT....F...T",
"T............,,..............T",
"T..TT...F....,,..............T",
"T............,,......C.......T",
"T....F.......,,..............T",
"TTTTTTTTTTTTTTEETTTTTTTTTTTTTT"};
static const char*CAVE[20]={
"##############################",
"#......C......####......K....#",
"#..####.......####..####.....#",
"#..#..........C..........##..#",
"#..#..####..........####.....#",
"#.....#......C......#...B....#",
"#..C..#.............#........#",
"#.....####....####..####.....#",
"#..........C.................#",
"#..####..........####..C.....#",
"#..#......C......#...........#",
"#..#..####.......#..####.....#",
"#.....#..........C......#....#",
"#..C..####....####......#....#",
"#............................#",
"#..####....C......####.......#",
"#..#.........................#",
"#..#......C..........C.......#",
"#.............EE.............#",
"##############################"};

static const char*FOREST[20]={
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
"T....F..gggg....TT....F..ggg.T",
"T..TT........C.......TT......T",
"T......C..........F......C...T",
"T..F..gggg...TT.......F......T",
"T.....TT..........C......TT..T",
"T............F...............T",
"T..C....F..........TT....F...T",
"MT...........gggg............T",
"T............F.......J.......T",
"T..TT........C....gggg...TT..T",
"T..ggggF..........F..........T",
"T............TT........C.....T",
"T..F....TT......ggggF........T",
"T............................T",
"T.....C......F....TT....F....T",
"T............C...............T",
"T..TT...F..........gggg......T",
"T....F.......TT..........YY..T",
"TTTTTTTTTTTTTTEETTTTTTTTTTTTTT"};
static const char*DESERT[20]={
"TTTTTTTTTTTTTTEETTTTTTTTTTTTTT",
"T....d...gggg....TT....d.....T",
"T..TT........C.......J...C...T",
"T......C..........d......C...T",
"T..d..gggg...TT.......d......T",
"T.....TT..........C......TT..T",
"T............d...............T",
"T..C....d..........TT....d...T",
"T...........gggg.............T",
"T............d.......C.......P",
"T..TT........C....gggg...TT..T",
"T..ggggd..........d..........T",
"T............TT........C.....T",
"T..d....TT......ggggd........T",
"T............................T",
"T.....C......d....TT....d....T",
"T............C...............T",
"T..TT...d..........gggg......T",
"T....d.......TT..........V...T",
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT"};
static const char*TOWER[20]={
"##############################",
"#.............Z..............#",
"#..####..............####....#",
"#..#......C......C......#....#",
"#..#....................#....#",
"#.....####....####...........#",
"#..C.......C........C....#...#",
"#..........####..............#",
"#..####..........####..C.....#",
"#..#......C......#...........#",
"#..#..####.......#..####.....#",
"#.....#..........C......#....#",
"#..C..####....####......#....#",
"#............................#",
"#..####....C......####.......#",
"#..#.........................#",
"#..#......C..........C.......#",
"#............................#",
"#.............MM.............#",
"##############################"};

static const char*GARDEN[16]={
"TTTTTTTTTTTTTTTTTTTTTTTT",
"T....F....,,....F....T.T",
"T..TT.....,,..TT.......T",
"T......F..,,......C....T",
"T....WW...,,...F.......T",
"T...WWWW..,,.....TT....T",
"T...WWWW..,,..F........T",
"MT........,,......J....T",
"T..F......,,...........T",
"T.....TT..,,....F..TT..T",
"T.........A............T",
"T..F......,,......G....T",
"T....gggg.,,...........T",
"T..TT.....,,...F....C..T",
"T....F....,,...........T",
"TTTTTTTTTTTTTTTTTTTTTTTT"};
static const char*CAFE[10]={
"wwwwwwwwwwwwww",
"wsssoooobbbovw",
"woooooooooooow",
"woooccccccoovw",
"woooooooooooow",
"wvootttotttovw",
"wooooppppoooow",
"wvooppppppoovw",
"woooooooooooow",
"wwwwwwweewwwww"};
static const char*PASARELA[14]={
"wwwwwwwwwwwwwwwwwwww",
"wssssssssssssssssssw",
"wooooooooZZoooooooow",
"wooooooooppppoooooow",
"wvoooooooppppooooovw",
"wooooooooppppoooooow",
"wsoooooooppppooooosw",
"wooooooooppppoooooow",
"wvoooooooppppooooovw",
"wooooooooppppoooooow",
"wsoooooooppppooooosw",
"wooooooooppppoooooow",
"woooooooooooooooooow",
"wwwwwwwwweewwwwwwwww"};
static const char*LAGO[20]={
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
"T.............,,.............T",
"T...ggggg.....,,...ggggg.....T",
"T..FJ.....F...,,...F.........T",
"T.............,,....C........T",
"T.....W.......,,.............T",
"T...........W.,,........F....T",
"T......C......,,......F......T",
"T.............,,.............T",
"M,,,,,,,,,,,,,,,,,,,,,,,,,,,,P",
"T,,,,,,,,,,,,,,,,,,,,,,,,,,,,T",
"T.......gggg..,,.....gggg....T",
"T..........W..,,.........F...T",
"T.............,,.............T",
"T....W........,,....C........T",
"T...ggggg.....,,...ggggg.....T",
"T........F....,,..F.......B..T",
"T.............,,.............T",
"T.............,,.............T",
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT"};
static const char*VOLCAN[20]={
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
"T.............,,.............T",
"T...ggggg.....,,...ggggg.....T",
"T..dJ.....d...,,...d.........T",
"T.............,,....C........T",
"T.....C.......,,.............T",
"T...........C.,,........d....T",
"T......C......,,......d......T",
"T.............,,.............T",
"M,,,,,,,,,,,,,,,,,,,,,,,,,,,,P",
"T,,,,,,,,,,,,,,,,,,,,,,,,,,,,T",
"T.......gggg..,,.....gggg....T",
"T..........C..,,.........d...T",
"T.............,,.............T",
"T....C........,,....C........T",
"T...ggggg.....,,...ggggg.....T",
"T........d....,,..d.......B..T",
"T.............,,.............T",
"T.............,,.............T",
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT"};
static const char*NIEBLA[20]={
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
"T.............,,.............T",
"T...ggggg.....,,...ggggg.....T",
"T..FJ.....F...,,...F.........T",
"T.............,,....C........T",
"T.....T.......,,.............T",
"T...........T.,,........F....T",
"T......C......,,......F......T",
"T.............,,.............T",
"M,,,,,,,,,,,,,,,,,,,,,,,,,,,,P",
"T,,,,,,,,,,,,,,,,,,,,,,,,,,,,T",
"T.......gggg..,,.....gggg....T",
"T..........T..,,.........F...T",
"T.............,,.............T",
"T....T........,,....C........T",
"T...ggggg.....,,...ggggg.....T",
"T........F....,,..F.......B..T",
"T.............,,.............T",
"T.............,,.............T",
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT"};
static const char*CASTILLO[20]={
"##############################",
"#.............,,.............#",
"#...ggggg.....,,...ggggg.....#",
"#..CJ.....C...,,...C.........#",
"#.............,,....C........#",
"#.....#.......,,.............#",
"#...........C.,,........#....#",
"#......C......,,......C......#",
"#.............,,.............#",
"M,,,,,,,,,,,,,,,,,,,,,,,,,,,,P",
"#,,,,,,,,,,,,,,,,,,,,,,,,,,,,#",
"#.......gggg..,,.....gggg....#",
"#..........#..,,.........C...#",
"#.............,,.............#",
"#....C........,,....#........#",
"#...ggggg.....,,...ggggg.....#",
"#........C....,,..#.......B..#",
"#.............,,.............#",
"#.............,,.............#",
"##############################"};
static const char*SANTUARIO[20]={
"##############################",
"#.............,,.............#",
"#...ggggg.....,,...ggggg.....#",
"#..CJ.....C...,,...C.........#",
"#.............,,....C........#",
"#.....F.......,,.............#",
"#...........C.,,........F....#",
"#......C......,,......C......#",
"#.............,,.............#",
"M,,,,,,,,,,,,,,,,,,,,,,,,,,,,#",
"#,,,,,,,,,,,,,,,,,,,,,,,,,,,,#",
"#.......gggg..,,.....gggg....#",
"#..........F..,,.........C...#",
"#.............,,.............#",
"#....C........,,....F........#",
"#...ggggg.....,,...ggggg.....#",
"#........C....,,..F.......B..#",
"#.............,,.............#",
"#.............,,.............#",
"##############################"};
#include "islands.h"
typedef struct{const char*const*r;int w,h;}Map;
static const Map MAPS[25]={{TOWN,40,28},{FIELD,30,20},{CAVE,30,20},{FOREST,30,20},{TOWER,30,20},{DESERT,30,20},{INN,12,9},{SHOP,12,9},{HOMEA,10,8},{HOMEB,10,8},{CAFE,14,10},{PASARELA,20,14},{GARDEN,24,16},{LAGO,30,20},{VOLCAN,30,20},{NIEBLA,30,20},{CASTILLO,30,20},{SANTUARIO,30,20},
 {ISL_CORAL,30,20},{ISL_FULGOR,30,20},{ISL_LOTO,30,20},{ISL_BRUMA,30,20},{ISL_RUINAS,30,20},{ISL_NUBE,30,20},{ISL_CELESTE,30,20}};
static const char*ISLN[7]={"Isla Coral","Isla Fulgor","Isla Loto","Isla Bruma","Isla Ruinas","Isla Nube","Isla Celeste"};
static int isl_unlocked(int i){return i==0?bossdone:i==1?boss2done:i==2?boss3done:bossx[i-3];}
static char tileat(int x,int y){const Map*m=&MAPS[mapid];if(x<0||y<0||x>=m->w||y>=m->h)return 'T';return m->r[y][x];}
static int solid(char t){switch(t){case 'T':case 'H':case 'h':case 'R':case 'Q':case 'q':case 'r':case 'U':case 'u':case 'W':case 'C':case 'X':case '#':case 'K':case 'B':case 'N':case 'Y':case 'J':case 'Z':case 'V':case 'f':case 'i':case 'w':case 'c':case 't':case 'b':case 's':case 'v':return 1;}return 0;}
static const char TCH[]=".,FTRHDSWCXgE#KBNMYJZdVQqrUuhOPfieopctbsvw";
#define NT 42
static int biome_of(void){return mapid>=18?(mapid-18)%3:mapid==14?2:(mapid==16||mapid==17)?1:(mapid==13||mapid==15||mapid==12)?0:mapid>=6?3:mapid==5?2:(mapid==2||mapid==4)?1:0;}
static void drawtile(int sx,int sy,char t,int wx,int wy){
 int tid=0;for(int i=0;TCH[i];i++)if(TCH[i]==t){tid=i;break;}
 blit_spr(sx,sy,TILE_SPR[biome_of()*NT+tid]);
 if(t=='F'&&(((gframe>>4)+wx+wy)&3))px(sx+8,sy+2,RGB(31,31,20));
 if(t=='W'){int a=(gframe>>3)&3;line(sx+1+a,sy+5,sx+6+a,sy+5,RGB(18,28,31));}
}
/* Cache de tiles: cada tile (bioma, tipo, animacion) se dibuja una vez y luego solo se copia. */
#define TC_SLOTS 300
#define TC_BASE ((u16*)0x02013000)
static short tc_slot[4*48*4];static int tc_n,tc_init;
static u16 scratch[16*240];
static void blit_tile(int sx,int sy,const u16*src){
 int x0=sx<0?-sx:0,x1=sx+16>240?240-sx:16,y0=sy<0?-sy:0,y1=sy+16>160?160-sy:16;
 for(int j=y0;j<y1;j++){u16*d=BB+(sy+j)*240+sx;const u16*q=src+j*16;
  if(x0==0&&x1==16&&!(sx&1)){u32*dd=(u32*)d;const u32*qq=(const u32*)q;
   dd[0]=qq[0];dd[1]=qq[1];dd[2]=qq[2];dd[3]=qq[3];dd[4]=qq[4];dd[5]=qq[5];dd[6]=qq[6];dd[7]=qq[7];}
  else for(int i=x0;i<x1;i++)d[i]=q[i];}}
static void drawtile_c(int sx,int sy,char t,int wx,int wy){
 if(!tc_init){for(int i=0;i<(int)(sizeof tc_slot/sizeof tc_slot[0]);i++)tc_slot[i]=-1;tc_init=1;}
 int tid=0;for(int i=0;TCH[i];i++)if(TCH[i]==t){tid=i;break;}
 int an=0;
 if(t=='F')an=(((gframe>>4)+wx+wy)&3)?1:0;else if(t=='W')an=(gframe>>3)&3;
 int key=(biome_of()*48+tid)*4+an;int sl=tc_slot[key];
 if(sl<0){
  if(tc_n>=TC_SLOTS){drawtile(sx,sy,t,wx,wy);return;}
  sl=tc_n++;tc_slot[key]=sl;
  u16*keep=BB;BB=scratch;drawtile(0,0,t,wx,wy);BB=keep;
  u16*d=TC_BASE+sl*256;for(int j=0;j<16;j++)for(int i=0;i<16;i++)d[j*16+i]=scratch[j*240+i];}
 blit_tile(sx,sy,TC_BASE+sl*256);}
typedef struct{int x,y,who;const char*line;}Npc;
static const char*NPC_DONE[4]={"Lyra: El cristal brilla de nuevo. Gracias, Aria!","Sana: Descansen en la posada, se lo ganaron.","Kaede: Al este del campo hay un bosque y una torre!","Aria: Fue un gran viaje. Esto recien empieza."};
static const Npc NPCS[4]={{22,12,1,"Lyra: El cristal del cielo se apaga..."},{14,16,2,"Sana: La posada cura a todas."},{9,15,3,"Kaede: Al sur esta el campo."},{23,21,0,"Aria: La cueva esta al norte del campo."}};
static const Npc INPC[4]={{5,2,2,"Posadera: Bienvenidas! Descansen."},{5,2,3,"Tendero: Todo para sus aventuras!"},{2,3,0,"Abuela Mira: Lyra no para quieta, cuidenla."},{2,3,3,"Tomas: Dicen que la torre tiene una reina."}};
/* battle */
typedef struct{const char*name;int hp,mhp,atk,def,xp,gold,type,spd,status,sturn;}Enemy;
static Enemy E[3];static int ne,bossfight;
static const char*SPN[6][4]={
 {"Corte Luz","Hoja Veneno","Corte Doble","Aurora Fin"},
 {"Chispa","Sueno Luna","Nova Menor","Meteoro"},
 {"Luz Sana","Purificar","Luz Mayor","Renacer Luz"},
 {"Flecha Luz","Flecha Rayo","Lluvia Mini","Flecha Sol"},
 {"Golpe Sagrado","Muro Luz","Juicio","Luz Final"},
 {"Eco Astral","Tormenta Mini","Llamado","Nova Astral"}};
static const int SPC[4]={6,8,10,14};
static const int SPLV[4]={1,3,5,8};
static int spell_count(int hi){int n=0;for(int i=0;i<4;i++)if(H[hi].lv>=SPLV[i])n++;return n;}
static void enemy_draw(int x,int y,int type,int t){
 int bob=(t>>3)&1;blit_spr(x-4,y-6+bob,ENEM_SPR[type]);}
static void enemy_draw2(int x,int y,int type,int t){enemy_draw(x,y,type,t);}
static void battle_bg(int t){
 int idx=bossfight==4?12:mapid>=18?(mapid-18)%7+1:mapid==13?6:mapid==14?7:mapid==15?8:mapid==16?9:mapid==17?10:
  mapid==2?2:mapid==3?3:mapid==4?4:mapid==5?5:1;
 draw_bg(idx);
 for(int i=0;i<22;i++){int sx=(i*43+(t>>2))%240,sy=(i*31+(t>>3))%104;
  px(sx,sy,mapid==14?RGB(31,22,8):RGB(31,31,26));}
}
static void bar(int x,int y,int w,int v,int mx,u16 c){rect(x,y,w,5,RGB(6,6,10));int f=mx?w*v/mx:0;if(f<0)f=0;if(f>w)f=w;rect(x,y,f,5,c);frame(x,y,w,5,RGB(24,24,24));}
static const char*status_tag(int st){return st==1?"VEN":st==2?"Zzz":st==3?"ATUR":"";}
static void battle_draw(int t,int selhero,int menu,int target,const char*log1){
 battle_bg(t);
 for(int i=0;i<ne;i++){if(E[i].hp<=0)continue;int ex=18+(i%2)*44,ey=34+i*30;if(E[i].type>=6)enemy_draw2(ex,ey,E[i].type,t+i*5);else enemy_draw(ex,ey,E[i].type,t+i*5);
  bar(ex,ey-8,34,E[i].hp,E[i].mhp,RGB(28,8,8));if(E[i].status)text(ex,ey-18,status_tag(E[i].status),RGB(20,31,14));
  if(menu>=0&&target==i)text(ex+24,ey-18,"v",RGB(31,28,8));}
 for(int i=0;i<4;i++){int hx=176+(i%2)*30,hy=22+i*24;if(H[i].hp>0)girl(hx,hy,sprite_of(i),1,t+i*4);
  if(H[i].status&&H[i].hp>0)text(hx-4,hy-8,status_tag(H[i].status),RGB(20,31,14));
  if(H[i].defending&&H[i].hp>0)text(hx+22,hy+8,"D",RGB(14,24,31));
  if(selhero==i)text(hx-12,hy+16,">",RGB(31,28,8));}
 box(4,112,232,44);
 for(int i=0;i<4;i++){int x=10+(i%2)*82,y=116+(i/2)*15;text(x,y,H[i].name,selhero==i?RGB(31,28,10):RGB(31,31,31));
  char b[16];numstr(b,H[i].hp);text(x+44,y,b,RGB(20,31,20));bar(x,y+9,64,H[i].hp,H[i].mhp,RGB(10,26,10));}
 if(menu>=0){box(158,78,78,78);const char*it[8]={"Atacar","Magia","Invocar","Especial","Objeto","Defender","Pareja","Huir"};
  for(int i=0;i<8;i++)text(168,84+i*9,it[i],i==menu?RGB(31,28,8):RGB(31,31,31));text(160,84+menu*9,">",RGB(31,28,8));}
 else if(log1)text(10,148,log1,RGB(31,31,24));
}
static void fx(int x,int y,int kind){for(int f=0;f<18;f++){battle_draw(f,-1,-1,-1,0);
 if(kind==0){line(x-14+f*2,y+26-f,x+16,y+2,RGB(31,31,31));line(x-12+f*2,y+28-f,x+18,y+6,RGB(31,24,8));}
 if(kind==1){circ(x+16,y+16,f,RGB(12,22,31));circ(x+16,y+16,f/2,RGB(31,20,28));}
 if(kind==2){for(int i=0;i<12;i++)px(x+4+i*3,y+30-((f*3+i*7)%30),RGB(20,31,20));}
 if(kind==3){for(int i=0;i<6;i++)line(x+i*6,y-10+f*2,x+i*6+8,y+16+f*2,RGB(31,28,20));}
 flip();}}
static void show_dmg(int x,int y,int v,u16 c){char b[12];numstr(b,v);beep(220,8);
 for(int f=0;f<22;f++){battle_draw(f,-1,-1,-1,0);text2(x+8,y-f/2,b,c,1);flip();}}
static void battle_msg(int t,const char*m){battle_draw(t,-1,-1,-1,m);flip();waitkey();}
static int alive_enemies(void){int n=0;for(int i=0;i<ne;i++)if(E[i].hp>0)n++;return n;}
static int alive_heroes(void){int n=0;for(int i=0;i<4;i++)if(H[i].hp>0)n++;return n;}
static int lvup[4];static int learned[4];
static void gain_xp(int xp,int g){gold+=g;if(gold>9999)gold=9999;
 for(int i=0;i<4;i++){lvup[i]=0;learned[i]=-1;if(H[i].hp<=0)continue;H[i].xp+=xp;int old=H[i].lv;
  while(H[i].lv<40&&H[i].xp>=H[i].lv*30){H[i].xp-=H[i].lv*30;H[i].lv++;H[i].mhp+=8;H[i].hp+=8;H[i].mmp+=3;H[i].mp+=3;H[i].atk+=2;H[i].def+=1;lvup[i]=H[i].lv;}
  for(int k=1;k<4;k++)if(old<SPLV[k]&&H[i].lv>=SPLV[k])learned[i]=k;}}
static void hurt_enemy(int ei,int dmg){if(dmg<1)dmg=1;E[ei].hp-=dmg;if(E[ei].hp<0)E[ei].hp=0;
 show_dmg(18+(ei%2)*44,20+ei*30,dmg,RGB(31,28,10));}
static void hurt_all_enemies(int base,int hi){for(int i=0;i<ne;i++)if(E[i].hp>0){
  fx(18+(i%2)*44,34+i*30,hi==3?3:1);hurt_enemy(i,base-E[i].def+rndn(10));}}
static void heal_all(int v,int cure){for(int i=0;i<4;i++)if(H[i].hp>0&&hero_class[i]==2)v=v*3/2;for(int i=0;i<4;i++)if(H[i].hp>0){H[i].hp+=v;if(H[i].hp>H[i].mhp)H[i].hp=H[i].mhp;
  if(cure){H[i].status=0;H[i].sturn=0;}}fx(190,50,2);}
/* devuelve 1 si puede actuar, 0 si pierde el turno */
static int hero_status_turn(int hi,int t){
 if(H[hi].status==1){int d=5+H[hi].lv;H[hi].hp-=d;if(H[hi].hp<0)H[hi].hp=0;
  show_dmg(176+(hi%2)*30,8+hi*24,d,RGB(16,28,10));
  char b[40];b[0]=0;scat(b,H[hi].name);scat(b," sufre veneno!");battle_msg(t,b);
  if(H[hi].hp<=0)return 0;if(--H[hi].sturn<=0)H[hi].status=0;}
 else if(H[hi].status==2){char b[40];b[0]=0;scat(b,H[hi].name);scat(b," esta dormida...");battle_msg(t,b);
  if(--H[hi].sturn<=0||rndn(100)<35){H[hi].status=0;H[hi].sturn=0;}return 0;}
 else if(H[hi].status==3){char b[40];b[0]=0;scat(b,H[hi].name);scat(b," esta aturdida!");battle_msg(t,b);
  H[hi].status=0;H[hi].sturn=0;return 0;}
 return 1;}
static int enemy_status_turn(int ei,int t){
 if(E[ei].status==1){int d=8;E[ei].hp-=d;if(E[ei].hp<0)E[ei].hp=0;
  show_dmg(18+(ei%2)*44,20+ei*30,d,RGB(16,28,10));
  char b[44];b[0]=0;scat(b,E[ei].name);scat(b," sufre veneno!");battle_msg(t,b);
  if(E[ei].hp<=0)return 0;if(--E[ei].sturn<=0)E[ei].status=0;}
 else if(E[ei].status==2){char b[44];b[0]=0;scat(b,E[ei].name);scat(b," duerme...");battle_msg(t,b);
  if(--E[ei].sturn<=0||rndn(100)<35){E[ei].status=0;E[ei].sturn=0;}return 0;}
 else if(E[ei].status==3){char b[44];b[0]=0;scat(b,E[ei].name);scat(b," esta aturdido!");battle_msg(t,b);
  E[ei].status=0;E[ei].sturn=0;return 0;}
 return 1;}
static int battle(int boss){
 bossfight=boss;battles++;musicmode=1;fade(0);
 for(int i=0;i<4;i++){H[i].status=0;H[i].sturn=0;H[i].defending=0;}
 const char*en[5]={"Slime Cristal","Murcielago Nube","Golem","Zorro Igneo","Hada Sombria"};
 int ehp[5]={30,24,58,38,34},eat[5]={9,11,13,14,12},edf[5]={2,1,6,3,2},exp_[5]={14,16,26,22,24},eg[5]={18,22,34,30,28},esp[5]={7,15,6,13,11};
 if(boss>=10){const char*bn[7]={"Leviatan Coral","Dragon de Fulgor","Titan de Loto","Bruja de Bruma","Reina de Ruinas","Caballero Carmesi","Oraculo de Cristal"};
  int ci=boss-10;ne=1;E[0].name=bn[ci];E[0].hp=E[0].mhp=700+ci*350;E[0].atk=24+ci*3;E[0].def=11+ci*2;
  E[0].xp=500+ci*300;E[0].gold=700+ci*350;E[0].type=(ci*2+4)%14;E[0].spd=12+ci;E[0].status=0;E[0].sturn=0;}
 else if(boss>=5){const char*bn[5]={"Sirena Luna","Dragon Rubi","Reina Niebla","Caballero Eclipse","Madre Cristal"};
  int bhp[5]={1050,1350,1700,2150,2800},bat[5]={30,33,36,40,44},bdf[5]={15,17,19,22,25};
  int bxp[5]={900,1200,1550,2000,3000},bg[5]={1300,1700,2200,2800,5000},bty[5]={4,12,9,8,13},bsp[5]={15,13,16,15,17};
  int ci=boss-5;ne=1;E[0].name=bn[ci];E[0].hp=E[0].mhp=bhp[ci];E[0].atk=bat[ci];E[0].def=bdf[ci];
  E[0].xp=bxp[ci];E[0].gold=bg[ci];E[0].type=bty[ci];E[0].spd=bsp[ci];E[0].status=0;E[0].sturn=0;}
 else if(boss==4){ne=1;E[0].name="Diva Prisma";E[0].hp=E[0].mhp=430+fashionwins*70;E[0].atk=21+fashionwins*2;E[0].def=9;E[0].xp=260;E[0].gold=350;E[0].type=9;E[0].spd=14;E[0].status=0;E[0].sturn=0;}
 else if(boss==3){ne=1;E[0].name="Rey de Arena";E[0].hp=E[0].mhp=820;E[0].atk=27;E[0].def=13;E[0].xp=650;E[0].gold=1000;E[0].type=13;E[0].spd=12;E[0].status=0;E[0].sturn=0;}
 else if(boss==2){ne=1;E[0].name="Reina Sombra";E[0].hp=E[0].mhp=560;E[0].atk=23;E[0].def=10;E[0].xp=420;E[0].gold=700;E[0].type=9;E[0].spd=13;E[0].status=0;E[0].sturn=0;}
 else if(boss){ne=1;E[0].name="Guardian del Cristal";E[0].hp=E[0].mhp=260;E[0].atk=17;E[0].def=7;E[0].xp=160;E[0].gold=300;E[0].type=5;E[0].spd=10;E[0].status=0;E[0].sturn=0;}
 else{ne=1+rndn(3);for(int i=0;i<ne;i++){
  if(mapid>=18){const char*eni[21]={"Serpiente Coral","Vigia de Coral","Hada Marina","Salamandra","Nomada Fulgor","Golem Fulgor",
   "Rana Loto","Ninfa Loto","Guardian Loto","Vigia de Bruma","Sombra Bruma","Buho Bruma",
   "Espectro Ruina","Golem Ruina","Bruja del Vacio","Murcielago Nube","Serpiente Nube","Caballero Roto",
   "Angel Celeste","Sombra del Cielo","Serafin Celeste"};
   int ci=mapid-18,k=rndn(3);
   E[i].name=eni[ci*3+k];E[i].hp=E[i].mhp=90+ci*45+k*25+H[0].lv*5;E[i].atk=22+ci*3+k;
   E[i].def=8+ci*2+k*2;E[i].xp=90+ci*55+k*20;E[i].gold=90+ci*50+k*25;
   E[i].type=(ci*3+k)%14;E[i].spd=11+k*2+ci;E[i].status=0;E[i].sturn=0;continue;}
  if(mapid>=13){const char*enx[15]={"Pez Luna","Ninfa Lago","Tortuga Coral","Lagarto Lava","Murcielago Ceniza","Golem Magma",
   "Sombra Niebla","Buho Ruina","Espectro Gris","Guardia Cielo","Gargola Eclipse","Mago Tormenta",
   "Angel Caido","Serafin Prisma","Eco del Cristal"};
   int ci=mapid-13,k=rndn(3),tier=ci+1;
   E[i].name=enx[ci*3+k];E[i].hp=E[i].mhp=140+tier*40+k*25+H[0].lv*5;E[i].atk=26+tier*3+k;
   E[i].def=10+tier*2+k*2;E[i].xp=120+tier*45+k*20;E[i].gold=110+tier*40+k*25;
   E[i].type=(ci*3+k)%14;E[i].spd=11+k*2+tier;E[i].status=0;E[i].sturn=0;continue;}
  int ty=mapid==5?10+rndn(3):mapid>=3?6+rndn(3):mapid==2?2+rndn(3):rndn(5);
  if(ty>=10){const char*en3[3]={"Coyote Sol","Nomada Arena","Escorpion Rey"};int hp3[3]={110,100,140},at3[3]={24,25,27},df3[3]={8,9,12},xp3[3]={80,88,110},g3[3]={90,100,140},sp3[3]={17,13,10};int k=ty-10;
   E[i].name=en3[k];E[i].hp=E[i].mhp=hp3[k]+H[0].lv*5;E[i].atk=at3[k];E[i].def=df3[k];E[i].xp=xp3[k];E[i].gold=g3[k];E[i].type=ty;E[i].spd=sp3[k];}
  else if(ty>=6){const char*en2[3]={"Lobo Luna","Bruja Bosque","Caballero Sombra"};int hp2[3]={72,64,96},at2[3]={18,20,21},df2[3]={5,6,10},xp2[3]={48,54,66},g2[3]={55,62,80},sp2[3]={16,12,11};int k=ty-6;
   E[i].name=en2[k];E[i].hp=E[i].mhp=hp2[k]+H[0].lv*4;E[i].atk=at2[k]+(H[0].lv>6?H[0].lv-6:0);E[i].def=df2[k];E[i].xp=xp2[k];E[i].gold=g2[k];E[i].type=ty;E[i].spd=sp2[k];}
  else{int sc=1+(H[0].lv-1)/2;E[i].name=en[ty];E[i].hp=E[i].mhp=ehp[ty]*sc;E[i].atk=eat[ty]+H[0].lv-1;E[i].def=edf[ty];E[i].xp=exp_[ty];E[i].gold=eg[ty];E[i].type=ty;E[i].spd=esp[ty];}E[i].status=0;E[i].sturn=0;}}
 int t=0;
 while(1){
  /* orden de turno por velocidad: 0-3 heroinas, 4-6 enemigos */
  int order[7],spd[7],na=0;
  for(int i=0;i<4;i++)if(H[i].hp>0){order[na]=i;spd[na]=H[i].spd+H[i].lv;na++;}
  for(int i=0;i<ne;i++)if(E[i].hp>0){order[na]=4+i;spd[na]=E[i].spd;na++;}
  for(int i=0;i<na;i++)for(int j=i+1;j<na;j++)if(spd[j]>spd[i]){int a=order[i];order[i]=order[j];order[j]=a;a=spd[i];spd[i]=spd[j];spd[j]=a;}
  for(int ai=0;ai<na;ai++){
   if(!alive_enemies()||!alive_heroes())break;
   int actor=order[ai];
   if(actor<4){int hi=actor;if(H[hi].hp<=0)continue;H[hi].defending=0;
    if(hero_class[hi]==5&&H[hi].mp<H[hi].mmp){H[hi].mp+=2;if(H[hi].mp>H[hi].mmp)H[hi].mp=H[hi].mmp;}
    if(!hero_status_turn(hi,t))continue;
    int done=0;
    while(!done){
     int menu=0,target=0;while(target<ne&&E[target].hp<=0)target++;if(target>=ne)break;
     while(1){poll();t++;
      if(HIT(K_U))menu=(menu+7)%8;if(HIT(K_D))menu=(menu+1)%8;
      if(HIT(K_L)||HIT(K_R)){do{target=(target+1)%ne;}while(E[target].hp<=0);}
      battle_draw(t,hi,menu,target,0);flip();
      if(HIT(K_A))break;}
     int ex=18+(target%2)*44,ey=34+target*30;
     if(menu==7){if(boss){battle_msg(t,"No puedes huir del jefe!");continue;}
      if(rndn(100)<70){battle_msg(t,"Escaparon!");musicmode=mapid==11?6:mapid==10?5:(mapid==2||mapid==4||mapid>=16)?3:(mapid==5||mapid==14)?4:0;return 0;}
      battle_msg(t,"No pudieron escapar!");done=1;continue;}
     if(menu==5){H[hi].defending=1;char b[40];b[0]=0;scat(b,H[hi].name);scat(b," se defiende.");battle_msg(t,b);done=1;continue;}
     if(menu==4){int sel2=0,cancel=0;const char*inm[5]={"Pocion x","Pocion G x","Eter x","Antidoto x","Pluma x"};
      int inv[5];inv[0]=potions;inv[1]=bigpotions;inv[2]=ethers;inv[3]=antidotes;inv[4]=feathers;
      while(1){poll();t++;if(HIT(K_U))sel2=(sel2+4)%5;if(HIT(K_D))sel2=(sel2+1)%5;
       battle_draw(t,hi,-1,-1,0);box(138,82,98,74);
       for(int i=0;i<5;i++){char bb[24];bb[0]=0;scat(bb,inm[i]);ncat(bb,inv[i]);
        text(156,88+i*13,bb,i==sel2?RGB(31,28,8):RGB(31,31,31));}
       text(144,88+sel2*13,">",RGB(31,28,8));flip();
       if(HIT(K_B)){cancel=1;break;}if(HIT(K_A))break;}
      if(cancel)continue;
      if(sel2==0||sel2==1){int heal=sel2?110:45;
       if(!(sel2?bigpotions:potions)){battle_msg(t,"Sin pociones!");continue;}
       if(H[hi].hp>=H[hi].mhp){battle_msg(t,"Ya tiene el HP lleno");continue;}
       if(sel2)bigpotions--;else potions--;
       H[hi].hp+=heal;if(H[hi].hp>H[hi].mhp)H[hi].hp=H[hi].mhp;fx(190,40+hi*24,2);
       battle_msg(t,sel2?"Pocion grande: +110 HP":"Pocion usada: +45 HP");done=1;continue;}
      if(sel2==2){if(ethers<=0){battle_msg(t,"Sin eteres!");continue;}
       if(H[hi].mp>=H[hi].mmp){battle_msg(t,"Ya tiene el MP lleno");continue;}
       ethers--;H[hi].mp+=20;if(H[hi].mp>H[hi].mmp)H[hi].mp=H[hi].mmp;fx(190,40+hi*24,2);
       battle_msg(t,"Eter usado: +20 MP");done=1;continue;}
      if(sel2==3){if(antidotes<=0){battle_msg(t,"Sin antidotos!");continue;}
       if(!H[hi].status){battle_msg(t,"No tiene estado alterado");continue;}
       antidotes--;H[hi].status=0;H[hi].sturn=0;fx(190,40+hi*24,2);
       battle_msg(t,"Antidoto: estado curado!");done=1;continue;}
      /* pluma de vida: revive a una caida */
      if(feathers<=0){battle_msg(t,"Sin plumas de vida!");continue;}
      int fallen=-1;for(int i=0;i<4;i++)if(H[i].hp<=0){fallen=i;break;}
      if(fallen<0){battle_msg(t,"Nadie esta caida");continue;}
      int pick=fallen;
      while(1){poll();t++;if(HIT(K_U)||HIT(K_D)){do{pick=(pick+1)%4;}while(H[pick].hp>0);}
       battle_draw(t,pick,-1,-1,0);box(120,66,116,34);ctext(72,"Revive a quien?",RGB(31,28,12));
       ctext(86,H[pick].name,RGB(31,31,31));flip();
       if(HIT(K_B)){cancel=1;break;}if(HIT(K_A))break;}
      if(cancel)continue;
      feathers--;H[pick].hp=H[pick].mhp/2;H[pick].status=0;H[pick].sturn=0;fx(190,40+pick*24,2);
      char b[40];b[0]=0;scat(b,H[pick].name);scat(b," revive!");battle_msg(t,b);done=1;continue;}
     if(menu==1){int ns=spell_count(hi),sel2=0,cancel=0;
      while(1){poll();t++;if(HIT(K_U))sel2=(sel2+ns-1)%ns;if(HIT(K_D))sel2=(sel2+1)%ns;
       battle_draw(t,hi,-1,target,0);box(108,86,128,70);
       for(int i=0;i<ns;i++){text(124,92+i*14,SPN[hero_id[hi]][i],i==sel2?RGB(31,28,8):RGB(31,31,31));
        char bb[10];bb[0]=0;ncat(bb,SPC[i]);text(216,92+i*14,bb,RGB(14,22,31));}
       text(114,92+sel2*14,">",RGB(31,28,8));flip();
       if(HIT(K_B)){cancel=1;break;}if(HIT(K_A))break;}
      if(cancel)continue;
      if(H[hi].mp<SPC[sel2]){battle_msg(t,"Sin MP!");continue;}
      H[hi].mp-=SPC[sel2];done=1;
      char b[48];b[0]=0;scat(b,H[hi].name);scat(b,": ");scat(b,SPN[hero_id[hi]][sel2]);scat(b,"!");
      if(hero_id[hi]==2){heal_all(sel2==0?30:sel2==1?10:sel2==2?65:100,sel2==1||sel2==3);battle_msg(t,b);continue;}
      if(hero_class[hi]==4&&sel2==1){heal_all(24,0);battle_msg(t,"Muro Sagrado: +24 HP");continue;}
      if((hero_id[hi]==1&&sel2>=2)||(hero_id[hi]==3&&sel2==2)||(hero_id[hi]==5&&sel2>=1)){hurt_all_enemies(H[hi].atk*2+(sel2==3?26:16),hi);battle_msg(t,b);continue;}
      fx(ex,ey,hi==3?3:1);
      int dmg=H[hi].atk*2+14-E[target].def+rndn(10);
      if(hero_id[hi]==0&&sel2==2)dmg=H[hi].atk*3+20-E[target].def+rndn(10);
      if(hero_id[hi]==0&&sel2==3)dmg=H[hi].atk*4+30-E[target].def+rndn(12);
      if(hero_id[hi]==3&&sel2==3)dmg=H[hi].atk*3+24-E[target].def+rndn(10);
      if(hero_id[hi]==1&&sel2==1)dmg=0;
      if(dmg>0)hurt_enemy(target,dmg);
      if(E[target].hp>0&&!E[target].status){
       int st=0;if(hero_id[hi]==0&&sel2==1)st=1;if(hero_id[hi]==1&&sel2==1)st=2;
       if(hero_id[hi]==3&&(sel2==1||sel2==3))st=3;
       if(st&&(!boss||rndn(100)<50)){E[target].status=st;E[target].sturn=3;scat(b," Estado!");}
       else if(st)scat(b," Resistio!");}
      battle_msg(t,b);continue;}
     if(menu==2){int cost=hero_class[hi]==6?8:12,sel2=0,cancel=0;
      const char*ivn[7]={"Luna","Tormenta","Eco","Raices Vitales","Muro Sagrado","Llamado Astral","Danza Sombras"};
      const char*ivd[7]={"cura al grupo","dano grupal","golpe y +MP","grupo +14 HP","grupo +24 HP","dano intenso","dano y aturde"};
      while(1){poll();t++;if(HIT(K_U))sel2=(sel2+6)%7;if(HIT(K_D))sel2=(sel2+1)%7;
       battle_draw(t,hi,-1,target,0);box(96,72,140,84);text(112,76,"INVOCAR 12 MP",RGB(31,28,12));
       for(int i=0;i<7;i++){text(112,88+i*9,ivn[i],i==sel2?RGB(31,28,8):RGB(31,31,31));}
       text(104,88+sel2*9,">",RGB(31,28,8));ctext(148,ivd[sel2],RGB(24,28,31));flip();
       if(HIT(K_B)){cancel=1;break;}if(HIT(K_A))break;}
      if(cancel)continue;
      if(H[hi].mp<cost){battle_msg(t,"Invocar cuesta 12 MP!");continue;}
      H[hi].mp-=cost;done=1;char b[48];b[0]=0;scat(b,H[hi].name);scat(b," invoca ");scat(b,ivn[sel2]);scat(b,"!");
      if(sel2==0){heal_all(30,0);battle_msg(t,"Luna astral: grupo +30 HP");continue;}
      if(sel2==1){hurt_all_enemies(H[hi].atk*2+22,hi);battle_msg(t,"Tormenta astral golpea a todos!");continue;}
      if(sel2==3){heal_all(14,1);battle_msg(t,"Raices Vitales: grupo +14 HP");continue;}
      if(sel2==4){for(int i=0;i<4;i++)if(H[i].hp>0)H[i].defending=1;heal_all(24,0);battle_msg(t,"Muro Sagrado: +24 HP");continue;}
      fx(ex,ey,1);
      int dmg=H[hi].atk*(sel2==5?4:3)+(sel2==5?34:18)-E[target].def+rndn(12);
      hurt_enemy(target,dmg);
      if(sel2==2){for(int i=0;i<4;i++)if(H[i].hp>0){H[i].mp+=8;if(H[i].mp>H[i].mmp)H[i].mp=H[i].mmp;}scat(b," +MP");}
      if(sel2==6&&E[target].hp>0&&!E[target].status&&(!boss||rndn(100)<50)){E[target].status=3;E[target].sturn=2;scat(b," Aturdido!");}
      battle_msg(t,b);continue;}
     if(menu==6){if(affinity<2){battle_msg(t,"Pareja: afinidad 2+");continue;}
      if(H[hi].mp<10){battle_msg(t,"Pareja cuesta 10 MP!");continue;}H[hi].mp-=10;
      int dmg2=H[hi].atk*4+affinity*8-E[target].def+rndn(12);fx(ex,ey,1);fx(ex,ey,3);hurt_enemy(target,dmg2);
      char b[48];b[0]=0;scat(b,"Ataque en pareja -");ncat(b,dmg2);battle_msg(t,b);done=1;continue;}
     /* atacar / especial */
     int dmg=0;
     if(menu==0){dmg=H[hi].atk*2-E[target].def+rndn(8);fx(ex,ey,0);}
     if(menu==3){if(H[hi].mp<12){battle_msg(t,"Especial cuesta 12 MP!");continue;}H[hi].mp-=12;
      if(hero_id[hi]==2||hero_class[hi]==4){heal_all(38,1);battle_msg(t,"Luz Renaciente cura a todas");done=1;continue;}
      dmg=H[hi].atk*3+18-E[target].def+rndn(12);fx(ex,ey,hi==3?3:1);}
     int crit=rndn(100)<(hero_class[hi]==7?35:12);if(crit)dmg=dmg*3/2;
     hurt_enemy(target,dmg);
     char b[48];b[0]=0;if(crit)scat(b,"Golpe critico! ");scat(b,H[hi].name);scat(b," -");ncat(b,dmg<1?1:dmg);
     battle_msg(t,b);done=1;
    }
   }else{int ei=actor-4;if(E[ei].hp<=0)continue;
    if(!enemy_status_turn(ei,t))continue;
    int th;do{th=rndn(4);}while(H[th].hp<=0);
    int atk=E[ei].atk;if(boss&&E[ei].hp<E[ei].mhp/2)atk+=6;
    int dmg=atk*2-H[th].def+rndn(7);if(H[th].defending)dmg/=2;if(hero_class[th]==4)dmg=dmg*3/4;if(dmg<1)dmg=1;
    H[th].hp-=dmg;if(H[th].hp<0)H[th].hp=0;
    fx(176+(th%2)*30,22+th*24,0);show_dmg(176+(th%2)*30,8+th*24,dmg,RGB(31,14,14));
    char b[48];b[0]=0;scat(b,E[ei].name);scat(b," -");ncat(b,dmg);
    if(H[th].hp>0&&!H[th].status&&(mapid>=2||boss)){
     int st=0,chance=0;
     if(E[ei].type==2){st=3;chance=25;}if(E[ei].type==3){st=1;chance=30;}
     if(E[ei].type==4||E[ei].type==7){st=2;chance=25;}if(E[ei].type==6||E[ei].type==12){st=1;chance=25;}if(E[ei].type==8||E[ei].type==10){st=3;chance=25;}if(E[ei].type==11){st=2;chance=20;}if(boss&&E[ei].hp<E[ei].mhp/2){st=3;chance=20;}
     if(st&&rndn(100)<chance){H[th].status=st;H[th].sturn=3;
      scat(b,st==1?" Veneno!":st==2?" Sueno!":" Aturdida!");}}
    battle_msg(t,b);
   }
  }
  if(!alive_enemies()){int xp=0,g=0;for(int i=0;i<ne;i++){xp+=E[i].xp;g+=E[i].gold;}gain_xp(xp,g);
   for(int i=0;i<4;i++){H[i].status=0;H[i].sturn=0;H[i].defending=0;}
   if(queststage==1)questkills+=ne;char b[48]="Victoria! +";ncat(b,xp);scat(b," XP +");ncat(b,g);scat(b," G");battle_msg(t,b);
   for(int i=0;i<4;i++)if(lvup[i]){char lb[44];lb[0]=0;scat(lb,H[i].name);scat(lb," sube a Nv ");ncat(lb,lvup[i]);scat(lb,"!");
    beep(2093,9);battle_msg(t,lb);
    if(learned[i]>=0){char sb[48];sb[0]=0;scat(sb,H[i].name);scat(sb," aprende ");scat(sb,SPN[hero_id[i]][learned[i]]);scat(sb,"!");
     battle_msg(t,sb);}}
   musicmode=mapid==11?6:mapid==10?5:(mapid==2||mapid==4||mapid>=16)?3:(mapid==5||mapid==14)?4:0;return 1;}
  if(!alive_heroes()){musicmode=mapid==11?6:mapid==10?5:(mapid==2||mapid==4||mapid>=16)?3:(mapid==5||mapid==14)?4:0;return -1;}
 }
}
/* exploration: smooth pixel movement like Pokemon/FF */
static int ppx,ppy,face,walkf,moving; /* face 0up 1down 2left 3right */
static int npcpx[4],npcpy[4],npcdir[4],npct[4];
static void walker(int x,int y,int who,int f,int wf,int mv){
 int frame=mv?((wf>>3)&1):0;
 blit_spr(x,y-6,HERO_SPR[who*8+f*2+frame]);}
static int ptx,pty,mvl,mvdx,mvdy,turnt,retx,rety;
static int ntx[4],nty[4],nmv[4],ndx[4],ndy[4];
#define TSX 19
#define TSY 15
static void setpos(int x,int y){ptx=x;pty=y;ppx=x*16;ppy=y*16;mvl=0;turnt=0;}
static int npc_at(int tx,int ty){
 if(!mapid){for(int i=0;i<4;i++){if(ntx[i]==tx&&nty[i]==ty)return i+1;
   if(nmv[i]>0&&ntx[i]-ndx[i]==tx&&nty[i]-ndy[i]==ty)return i+1;}}
 else if(mapid>=6&&mapid<=9&&INPC[mapid-6].x==tx&&INPC[mapid-6].y==ty)return 5;
 else if(mapid==10&&tx==6&&ty==2)return 6;
 else if(mapid==11&&tx==9&&ty==2)return 7;
 else if(mapid==12&&tx==12&&ty==8)return 8;
 else if(mapid>=13&&tx==3&&ty==8)return 9;
 return 0;}
static const char*mapname(void){return mapid>=18?ISLN[mapid-18]:mapid==13?"Lago Luna":mapid==14?"Volcan Rubi":mapid==15?"Ruinas Niebla":mapid==16?"Castillo Cielo":mapid==17?"Santuario Final":mapid==0?"Ciudad Aurora":mapid==1?"Campo Cristal":mapid==2?"Cueva Cristal":mapid==3?"Bosque Este":mapid==4?"Torre Sombra":mapid==5?"Desierto Sol":mapid==6?"Posada":mapid==7?"Tienda":mapid==10?"Cafe Cristal":mapid==11?"Pasarela Prisma":mapid==12?"Jardin Aurora":"Casa";}
static void draw_world(int t){
 const Map*m=&MAPS[mapid];int mw=m->w*16,mh=m->h*16;
 int camx=ppx-112,camy=ppy-72;
 if(mw<=240)camx=(mw-240)/2;else{if(camx<0)camx=0;if(camx>mw-240)camx=mw-240;}
 if(mh<=160)camy=(mh-160)/2;else{if(camy<0)camy=0;if(camy>mh-160)camy=mh-160;}
 if(mw<240||mh<160)rect(0,0,240,160,RGB(0,0,0));
 int tx0=camx<0?0:camx>>4,ty0=camy<0?0:camy>>4;
 int tx1=((camx+239)>>4)+1,ty1=((camy+159)>>4)+1;if(tx1>m->w)tx1=m->w;if(ty1>m->h)ty1=m->h;
 for(int ty=ty0;ty<ty1;ty++)for(int tx=tx0;tx<tx1;tx++)
  drawtile_c(tx*16-camx,ty*16-camy,tileat(tx,ty),tx,ty);
 /* v1.8.0: brillos, petalos, vapor del cafe y luces de pasarela */
 for(int i=0;i<26;i++){int sx=(i*37+(gframe>>2))%240,sy=(i*29+(gframe>>3))%160;
  if(mapid==13)line(sx,sy,sx-2,sy+5,RGB(18,26,31));            /* lluvia Lago Luna */
  else if(mapid==14)px(sx,159-sy,RGB(31,20,6));               /* brasas Volcan */
  else if(mapid==15)rect(sx,sy,14,2,RGB(24,27,31));           /* niebla */
  else if(mapid==16)px(sx,sy,RGB(31,31,31));                  /* nieve Castillo */
  else if(mapid==3)px(sx,sy,RGB(16,28,12));                   /* hojas Bosque */
  else if(mapid==5)line(sx,sy,sx+4,sy,RGB(31,26,16));         /* arena Desierto */
  else px(sx,sy,mapid==11?RGB(31,20,28):mapid==10?RGB(31,27,18):RGB(31,22,28));}
 if(mapid==12){for(int ty=ty0;ty<ty1;ty++)for(int tx=tx0;tx<tx1;tx++){char tt=tileat(tx,ty);int sx=tx*16-camx,sy=ty*16-camy;
  if(tt=='A'){rect(sx+1,sy,14,16,RGB(20,10,6));rect(sx+3,sy+2,10,14,RGB(31,20,10));text(sx+4,sy+4,"C",RGB(31,31,31));}
  if(tt=='G'){rect(sx,sy,16,16,RGB(24,6,20));frame(sx+1,sy+1,14,14,RGB(31,20,28));text(sx+4,sy+4,"M",RGB(31,28,10));}}}
 if(mapid==10)for(int i=0;i<6;i++){int sx=52+i*22,sy=58-((gframe>>2)+i*7)%22;circ(sx,sy,3,RGB(28,28,30));}
 if(mapid==11)for(int i=0;i<10;i++){int sx=i*24+8,sy=10+(i%2)*8;circ(sx,sy,4,((gframe>>3)+i)%3?RGB(31,16,28):RGB(31,28,10));}
 if(!mapid){
  for(int i=0;i<4;i++){npcpx[i]=ntx[i]*16-ndx[i]*nmv[i];npcpy[i]=nty[i]*16-ndy[i]*nmv[i];
   obj_set(i,npcpx[i]-camx,npcpy[i]-camy-10,NPCS[i].who,npcdir[i],nmv[i]>0?((nmv[i]>>3)&1):0);}}
 else if(mapid>=6&&mapid<=9){const Npc*n=&INPC[mapid-6];obj_set(0,n->x*16-camx,n->y*16-camy-10,n->who,1,0);for(int i=1;i<4;i++)obj_set(i,-32,-32,0,0,0);}
 else if(mapid==10){obj_set(0,6*16-camx,2*16-camy-10,2,1,0);obj_set(1,3*16-camx,7*16-camy-10,1,3,0);obj_set(2,10*16-camx,7*16-camy-10,3,2,0);obj_set(3,-32,-32,0,0,0);}
 else if(mapid==11){obj_set(0,9*16-camx,2*16-camy-10,1,1,(gframe>>4)&1);for(int i=1;i<4;i++)obj_set(i,-32,-32,0,0,0);}
 else if(mapid==12){obj_set(0,12*16-camx,8*16-camy-10,3,1,0);for(int i=1;i<4;i++)obj_set(i,-32,-32,0,0,0);}
 else if(mapid>=13){obj_set(0,3*16-camx,8*16-camy-10,(mapid-13)%4,3,0);for(int i=1;i<4;i++)obj_set(i,-32,-32,0,0,0);}
 else for(int i=0;i<4;i++)obj_set(i,-32,-32,0,0,0);
 obj_set(4,ppx-camx,ppy-camy-10,0,face,mvl>0?((mvl>>3)&1):moving?((walkf>>3)&1):0);
 obj_world=1;
 box(4,4,158,18);text(10,9,mapname(),RGB(31,28,16));
 char b[16];numstr(b,gold);text(118,9,b,RGB(31,24,8));text(146,9,"G",RGB(31,24,8));
}
static void class_select(void){
 int cur=0;while(1){poll();draw_bg(0);
  box(8,4,224,152);ctext(9,"ELIGE CLASE",RGB(31,28,12));
  ctext(19,"8 roles unicos",RGB(24,28,31));
  if(HIT(K_U))cur=(cur+3)%4;if(HIT(K_D))cur=(cur+1)%4;
  if(HIT(K_L)){int nc=(hero_class[cur]+7)%8;class_delta(&H[cur],hero_class[cur],nc);hero_class[cur]=nc;H[cur].cls=CLSN[nc];beep(1318,6);}
  if(HIT(K_R)){int nc=(hero_class[cur]+1)%8;class_delta(&H[cur],hero_class[cur],nc);hero_class[cur]=nc;H[cur].cls=CLSN[nc];beep(1568,6);}
  for(int i=0;i<4;i++){int y=32+i*24;
   if(i==cur)frame(14,y-2,212,24,RGB(31,28,8));
   portrait_mini(18,y-1,sprite_of(i));
   text(48,y,H[i].name,i==cur?RGB(31,28,8):RGB(31,31,31));
   text(96,y,CLSN[hero_class[i]],RGB(18,28,31));
   char b[32];b[0]=0;scat(b,"ATK");ncat(b,H[i].atk);scat(b," DEF");ncat(b,H[i].def);scat(b," VEL");ncat(b,H[i].spd);
   text(48,y+11,b,RGB(24,28,20));}
  ctext(132,CLSD[hero_class[cur]],RGB(31,24,16));
  ctext(144,"U/D L/R clase  A listo",RGB(24,24,28));
  flip();if(HIT(K_A)||HIT(K_START))return;}}
static void shop_menu(int inn){
 int sel=0;while(1){poll();
  draw_bg(inn?11:1);
  box(14,6,212,150);ctext(10,inn?"POSADA AURORA":"TIENDA CRISTAL",RGB(31,28,12));
  portrait(22,40,inn?2:1);
  const char*it[12];int pr[12];
  if(inn){it[0]="Dormir y curar";pr[0]=30;it[1]="Campamento";pr[1]=0;it[2]="Guardar partida";pr[2]=0;it[3]="Cambiar clases";pr[3]=0;it[4]="Salir";pr[4]=0;}
  else{it[0]="Pocion (+45 HP)";pr[0]=25;it[1]="Pocion grande";pr[1]=60;it[2]="Eter (+20 MP)";pr[2]=35;it[3]="Antidoto";pr[3]=20;it[4]="Pluma de vida";pr[4]=120;it[5]="Equipo cristal";pr[5]=250;it[6]="Arma Aria +1";pr[6]=300;it[7]="Arma Lyra +1";pr[7]=300;it[8]="Arma Sana +1";pr[8]=300;it[9]="Arma Kaede +1";pr[9]=300;it[10]="Guardar partida";pr[10]=0;it[11]="Salir";pr[11]=0;}
  int n=inn?5:12;
  if(HIT(K_U))sel=(sel+n-1)%n;if(HIT(K_D))sel=(sel+1)%n;
  for(int i=0;i<n;i++){text(76,22+i*10,it[i],i==sel?RGB(31,28,8):RGB(31,31,31));
   if(pr[i]){char b[12];numstr(b,pr[i]);text(198,22+i*10,b,RGB(31,24,8));}}
  text(68,22+sel*10,">",RGB(31,28,8));
  char b[40];numstr(b,gold);text(76,142,"Oro:",RGB(31,31,31));text(114,142,b,RGB(31,24,8));b[0]=0;scat(b,"Afin ");ncat(b,affinity);text(160,142,b,RGB(31,18,24));
  flip();
  if(HIT(K_B))return;
  if(HIT(K_A)){if(sel==n-1)return;
   if(inn&&sel==0){if(gold>=30){gold-=30;for(int i=0;i<4;i++){H[i].hp=H[i].mhp;H[i].mp=H[i].mmp;H[i].status=0;H[i].sturn=0;}msg("Durmieron como reinas.","HP y MP restaurados!");}
    else msg("No tienes 30 de oro.","");continue;}
   if(inn&&sel==3){class_select();save();continue;}
   if(inn&&sel==1){if(affinity>=10)msg("Afinidad al maximo!","Ataque en pareja listo.");
    else{affinity++;const char*cd[4]={"Aria y Lyra rien juntas.","Sana cura a Kaede.","Comparten te y recuerdos.","Kaede cuida a todas."};
     msg(cd[affinity%4],"Afinidad +1!");save();}continue;}
   if(!inn&&sel>=6&&sel<=9){int hi2=sel-6;if(heroequip[hi2]>=3)msg("Arma al maximo (Nv 3).","");
    else if(gold>=300){gold-=300;heroequip[hi2]++;H[hi2].atk+=3;H[hi2].def+=1;
     char eb[36];eb[0]=0;scat(eb,"Arma de ");scat(eb,H[hi2].name);scat(eb," Nv ");ncat(eb,heroequip[hi2]);msg(eb,"ATK +3 DEF +1");}
    else msg("Sin oro suficiente.","");continue;}
   if(!inn&&sel==5){if(equiptier>=3)msg("Equipo al maximo (Nv 3).","");
    else if(gold>=250){gold-=250;equiptier++;for(int i=0;i<4;i++){H[i].atk+=2;H[i].def+=1;}
     char eb[32];eb[0]=0;scat(eb,"Equipo cristal Nv ");ncat(eb,equiptier);scat(eb,"!");msg(eb,"ATK +2 DEF +1 a todas");}
    else msg("Sin oro suficiente.","");continue;}
   if(!inn&&sel<5){int prc[5]={25,60,35,20,120};
    if(gold>=prc[sel]){gold-=prc[sel];
     if(sel==0)potions++;if(sel==1)bigpotions++;if(sel==2)ethers++;if(sel==3)antidotes++;if(sel==4)feathers++;
     msg("Comprado! Gracias.","");}
    else msg("Sin oro suficiente.","");continue;}
   save();msg("Partida guardada!","Continua desde el titulo.");}}
}

static void gameover(void);
static void cafe_menu(void){
 int sel=0;const char*it[6]={"Cafe cristal 20G","Te aurora 15G","Pastel estrella 25G","Charlar un rato","Guardar partida","Salir"};
 while(1){poll();draw_bg(11);
  box(18,8,204,144);ctext(14,"CAFE CRISTAL",RGB(31,24,12));portrait(28,42,2);
  for(int i=0;i<6;i++)text(84,34+i*15,it[i],i==sel?RGB(31,28,8):RGB(31,31,31));
  text(76,34+sel*15,">",RGB(31,28,8));
  char b[40];b[0]=0;scat(b,"Oro ");ncat(b,gold);scat(b,"  Afin ");ncat(b,affinity);ctext(132,b,RGB(31,24,16));
  if(HIT(K_U))sel=(sel+5)%6;if(HIT(K_D))sel=(sel+1)%6;flip();
  if(HIT(K_B))return;
  if(HIT(K_A)){if(sel==5)return;
   if(sel==3){const char*ch[4]={"Lyra: Este cafe sabe a nube.","Sana: Hoy no hay prisa.","Kaede: El jardin esta precioso.","Aria: Brindemos por nosotras."};
    msg(ch[rndn(4)],"Un rato de paz.");continue;}
   if(sel==4){save();msg("Partida guardada!","");continue;}
   int price=sel==0?20:sel==1?15:25;
   if(gold<price){msg("Sin oro suficiente.","");continue;}
   gold-=price;cafedrinks++;
   if(sel==0){for(int i=0;i<4;i++){H[i].mp+=15;if(H[i].mp>H[i].mmp)H[i].mp=H[i].mmp;}msg("Cafe cristal!","MP +15 a todas.");}
   if(sel==1){if(affinity<10)affinity++;msg("Te aurora calentito.","Afinidad +1!");}
   if(sel==2){for(int i=0;i<4;i++)if(H[i].hp>0){H[i].hp+=40;if(H[i].hp>H[i].mhp)H[i].hp=H[i].mhp;}msg("Pastel estrella!","HP +40 a todas.");}
   save();}}
}
static void fashion_menu(void){
 int sel=0;const char*it[4]={"Estilo Rosa","Estilo Azul","Estilo Dorado","Salir"};
 while(1){poll();draw_bg(12);
  for(int i=0;i<10;i++)circ(i*24+12,18+(i%2)*10,4,((gframe>>3)+i)%3?RGB(31,16,28):RGB(31,28,10));
  box(24,34,192,104);ctext(42,"PELEA POR LA MODA",RGB(31,20,28));portrait(34,66,1);
  for(int i=0;i<4;i++)text(92,62+i*15,it[i],i==sel?RGB(31,28,8):RGB(31,31,31));
  text(84,62+sel*15,">",RGB(31,28,8));
  char b[36];b[0]=0;scat(b,"Coronas: ");ncat(b,fashionwins);ctext(124,b,RGB(31,24,16));
  if(HIT(K_U))sel=(sel+3)%4;if(HIT(K_D))sel=(sel+1)%4;flip();
  if(HIT(K_B))return;
  if(HIT(K_A)){if(sel==3)return;
   msg("Diva Prisma: Ese estilo?!","La pasarela decidira!");
   int r=battle(4);
   if(r==1){fashionwins++;if(affinity<10)affinity++;save();
    msg("Corona de la moda!","Afinidad +1. Revancha cuando quieras.");}
   else if(r<0)gameover();
   return;}}
}
static void ending2(int ch){
 for(int t=0;t<600;t++){poll();
  draw_bg(ch==8?10:0);
  for(int i=0;i<40;i++)px((i*47+t/6)%240,(i*31)%80,RGB(31,31,28));
  for(int i=0;i<4;i++)girl(52+i*38,92,i,1,t+i*6);
  {char eb[40];eb[0]=0;scat(eb,"CAPITULO ");ncat(eb,ch);scat(eb,ch==8?" FINAL COMPLETO!":" COMPLETO!");ctext(10,eb,RGB(31,28,12));}
  ctext(120,ch==8?"El cielo brilla otra vez!":"",RGB(31,28,20));ctext(132,"Cristales del Cielo",RGB(31,31,31));ctext(144,"por zakponeck",RGB(31,28,12));
  flip();if(HIT(K_A)&&t>60)break;}
}
static void gameover(void){
 for(int y=0;y<160;y++)rect(0,y,240,1,RGB(10,4,10));
 ctext(60,"FIN DEL JUEGO",RGB(31,12,16));ctext(80,"Las heroinas vuelven a casa",RGB(31,31,31));flip();waitkey();
 for(int i=0;i<4;i++){H[i].hp=H[i].mhp/2;H[i].mp=H[i].mmp/2;}gold=gold>50?gold-50:0;mapid=0;setpos(TSX,TSY);face=0;musicmode=0;}
static void warp(int m,int x,int y,int f,int mus){
 fade(1);mapid=m;setpos(x,y);face=f;musicmode=mus;draw_world(0);flip();fade(0);}
static const char*SIGN_A[5]={"POSADA AURORA","Casa de la Abuela Mira","TIENDA CRISTAL","Casa de Tomas","Ciudad Aurora"};
static const char*SIGN_B[5]={"Descanso y partida","","Pociones y equipo","","Al sur: Campo Cristal"};
static void arrive(int*cool){
 steps++;if(*cool>0)(*cool)--;
 char tl=tileat(ptx,pty);
 if(tl=='P'){
  const char*zn[5]={"Lago Luna","Volcan Rubi","Ruinas Niebla","Castillo Cielo","Santuario Final"};
  if(mapid==5){if(!boss3done){msg("Portal al Lago Luna...","Primero vence al Rey de Arena.");setpos(ptx-1,pty);face=3;}
   else{warp(13,1,9,3,0);msg("Lago Luna","Capitulo 4: Sirena Luna");}}
  else if(mapid>=13&&mapid<17){int ci=mapid-13;
   if(!bossx[ci]){msg("El portal esta sellado.","Primero vence al jefe de aqui.");setpos(ptx-1,pty);face=3;}
   else{int nm=mapid+1;warp(nm,1,9,3,nm==14?4:nm>=16?3:0);
    char zb[40];zb[0]=0;scat(zb,"Capitulo ");ncat(zb,ci+5);scat(zb," de 8");
    msg(zn[ci+1],ci+1==4?"Capitulo 8 FINAL!":zb);}}
  *cool=2;}
 else if(tl=='E'){
  if(mapid==0)warp(1,14,18,0,0);
  else if(mapid==2)warp(1,14,2,1,0);
  else if(mapid==3){if(!boss2done){msg("Sendero al desierto...","Primero vence a la Reina.");setpos(ptx,17);face=0;}else warp(5,14,1,1,4);}
  else if(mapid==5)warp(3,14,17,0,0);
  else warp(0,19,26,0,0);
  *cool=2;}
 else if(tl=='M'){if(mapid==0){warp(12,1,7,3,0);msg("Jardin Aurora","Cafe y Pasarela Prisma!");}
  else if(mapid==12)warp(0,37,14,2,0);
  else if(mapid==13)warp(5,27,9,2,4);else if(mapid>13)warp(mapid-1,27,9,2,mapid-1==14?4:mapid-1>=16?3:0);else if(mapid==3)warp(1,27,8,2,0);else if(mapid==4)warp(3,26,17,0,0);*cool=2;}
 else if(mapid==12&&tl=='A'){retmap=12;retx=10;rety=11;warp(10,6,8,0,5);msg("Cafe Cristal","Pasa, ponte comoda.");*cool=2;}
 else if(mapid==12&&tl=='G'){retmap=12;retx=18;rety=12;warp(11,9,12,0,6);msg("Pasarela Prisma","Habla con la Diva!");*cool=2;}
 else if(!mapid&&(tl=='D'||tl=='S'||tl=='O'||tl=='P')){
  int m=tl=='D'?6:tl=='S'?7:tl=='O'?8:9;retmap=0;retx=ptx;rety=pty;
  warp(m,MAPS[m].w/2-1,MAPS[m].h-2,0,0);}
 else if(mapid>=6&&tl=='e'){if(mapid==10||mapid==11)warp(12,retx,rety,1,0);else warp(0,retx,rety+1,1,0);}
 else if((mapid==1||mapid==3||mapid==5||mapid>=13)&&tl=='g'&&*cool<=0){if(rndn(100)<10){int r=battle(0);if(r<0)gameover();*cool=3;}}
 else if(((mapid==2&&!bossdone)||(mapid==4&&!boss2done)||((mapid==16||mapid==17)&&!bossx[mapid-13]))&&tl=='.'&&*cool<=0){if(rndn(100)<8){int r=battle(0);if(r<0)gameover();*cool=4;}}
}
static void npc_wander(void){
 for(int i=0;i<4;i++){
  if(nmv[i]>0){nmv[i]--;if(!nmv[i]){ndx[i]=0;ndy[i]=0;}continue;}
  if(--npct[i]>0)continue;
  npct[i]=30+rndn(90);int dd=rndn(4);npcdir[i]=dd;
  int ddx=dd==3?1:dd==2?-1:0,ddy=dd==1?1:dd==0?-1:0,nx=ntx[i]+ddx,ny=nty[i]+ddy;
  char tl=tileat(nx,ny);int hx=nx-NPCS[i].x,hy=ny-NPCS[i].y;
  if((tl=='.'||tl==',')&&hx>=-3&&hx<=3&&hy>=-3&&hy<=3&&!npc_at(nx,ny)
   &&!(nx==ptx&&ny==pty)&&!(mvl>0&&nx==ptx-mvdx&&ny==pty-mvdy)){ntx[i]=nx;nty[i]=ny;ndx[i]=ddx;ndy[i]=ddy;nmv[i]=16;}}}
static void talk(int who,const char*line,int t){draw_world(t);portrait(8,66,who);box(56,116,176,40);
 text_wrap(64,122,20,line,RGB(31,31,31));flip();waitkey();}
static void explore(void){
 setpos(TSX,TSY);face=0;
 for(int i=0;i<4;i++){ntx[i]=NPCS[i].x;nty[i]=NPCS[i].y;nmv[i]=0;ndx[i]=ndy[i]=0;npcdir[i]=1;npct[i]=i*40;}
 int t=0,cool=0;
 while(1){poll();t++;moving=0;
  int d=-1;
  if(DOWN(K_U))d=0;else if(DOWN(K_D))d=1;else if(DOWN(K_L))d=2;else if(DOWN(K_R))d=3;
  int spd=DOWN(K_B)?4:2;
  if(mvl==0){
   if(d<0)turnt=0;
   else if(d!=face){face=d;turnt=6;}
   else if(turnt>0)turnt--;
   else{int dx=d==3?1:d==2?-1:0,dy=d==1?1:d==0?-1:0;int nx=ptx+dx,ny=pty+dy;
    if(!solid(tileat(nx,ny))&&!npc_at(nx,ny)){mvdx=dx;mvdy=dy;ptx=nx;pty=ny;mvl=16;}
    else{moving=1;walkf++;}}}
  int arrived=0;
  if(mvl>0){mvl-=spd;moving=1;walkf++;ppx=ptx*16-mvdx*mvl;ppy=pty*16-mvdy*mvl;if(mvl<=0){mvl=0;arrived=1;}}
  if(arrived)arrive(&cool);
  if(!mapid)npc_wander();
  draw_world(t);flip();
  if(HIT(K_SEL)){int page=0,isel=0,dclose=0;
   while(!dclose){poll();for(int y=0;y<160;y++)rect(0,y,240,1,RGB(4,6,16));
    if(HIT(K_L))page=(page+2)%3;if(HIT(K_R))page=(page+1)%3;
    if(page==0){ctext(4,"DIARIO DEL ARCHIPIELAGO",RGB(31,28,12));
     int chap=bossx[4]?8:bossx[3]?8:bossx[2]?7:bossx[1]?6:bossx[0]?5:boss3done?4:boss2done?3:bossdone?2:1;
     char b[48];b[0]=0;scat(b,"CAPITULO ");ncat(b,chap);scat(b," DE 8");ctext(20,b,RGB(31,31,31));
     ctext(34,bossx[4]?"El cielo esta en paz.":bossdone?"OBJETIVO: reune reliquias":"OBJETIVO: vence al Guardian.",RGB(28,28,20));
     ctext(46,mapid>=18?ISLN[mapid-18]:bossx[3]?"ISLA OBJETIVO: Santuario":boss3done?"ISLA OBJETIVO: Lago Luna":"ISLA OBJETIVO: Cristal",RGB(18,28,31));
     b[0]=0;scat(b,"RELIQUIAS ");ncat(b,relics);scat(b,"/3  SELLOS ");ncat(b,sellos);scat(b,"/3");ctext(62,b,RGB(31,24,16));
     b[0]=0;scat(b,"RUNAS ");ncat(b,runas);scat(b,"/3  CORONAS ");ncat(b,fashionwins);ctext(74,b,RGB(31,24,16));
     b[0]=0;scat(b,"EQUIPO: 4 ACTIVOS / ");ncat(b,4+res_joined[0]+res_joined[1]);scat(b," DE 6");ctext(90,b,RGB(31,31,24));
     ctext(104,"Nueve islas, nueve puertos",RGB(24,28,24));
     ctext(116,"Viaja en barco desde RUTAS",RGB(24,28,24));
     ctext(128,"L: Buscar tesoros",RGB(24,24,28));}
    else if(page==1){ctext(4,"MINIMAPA",RGB(31,28,12));
     {const Map*mm=&MAPS[mapid];int cs=mm->w>30?3:mm->w>12?5:8;int ox=(240-mm->w*cs)/2,oy=16;
      for(int ty2=0;ty2<mm->h;ty2++)for(int tx2=0;tx2<mm->w;tx2++){char tt=tileat(tx2,ty2);
       u16 cc=solid(tt)?RGB(16,16,24):tt=='g'?RGB(8,24,10):tt=='W'?RGB(8,16,30):RGB(24,22,16);
       rect(ox+tx2*cs,oy+ty2*cs,cs,cs,cc);}
      rect(ox+ptx*cs,oy+pty*cs,cs,cs,RGB(31,10,20));}
     ctext(122,mapid==12?"Cafe sur - Moda este":bossx[4]?"FINAL completado! Cafe y moda":bossx[3]?"Pista: Santuario Final (este)":bossx[2]?"Pista: Castillo Cielo (este)":bossx[1]?"Pista: Ruinas Niebla (este)":bossx[0]?"Pista: Volcan Rubi (este)":boss3done?"Pista: Lago Luna (este del desierto)":boss2done?"Pista: Desierto Sol (sur)":bossdone?"Pista: Torre Sombra (este)":"Pista: la cueva (norte)",RGB(31,31,24));
     ctext(136,queststage==1?"Lyra: vence enemigos, vuelve":queststage==2?"Mision Lyra completada":"Habla con Lyra (mision)",RGB(28,28,20));}
    else{ctext(4,"RUTAS DEL ARCHIPIELAGO",RGB(31,28,12));
     if(HIT(K_U))isel=(isel+6)%7;if(HIT(K_D))isel=(isel+1)%7;
     const char*pn[7]={"Pto. Coral","Pto. Fulgor","Pto. Loto","Pto. Bruma","Pto. Ruinas","Pto. Nube","Pto. Celeste"};
     for(int i=0;i<7;i++){int y=22+i*15;int un=isl_unlocked(i);
      text(36,y,ISLN[i],i==isel?RGB(31,28,8):un?RGB(31,31,31):RGB(14,14,16));
      text(148,y,un?(isl_boss[i]?"en paz":pn[i]):"sellada",un?RGB(20,28,20):RGB(14,14,16));}
     text(26,22+isel*15,">",RGB(31,28,8));
     ctext(132,"A: zarpar    B: volver",RGB(28,28,20));
     if(HIT(K_A)){if(isl_unlocked(isel)){warp(18+isel,1,9,3,0);
       msg(ISLN[isel],"Explora: hay tesoros ocultos.");dclose=1;}
      else msg("El altar esta sellado.","Avanza en los capitulos.");}}
    ctext(148,"L/R pagina  B salir",RGB(24,24,28));
    flip();
    if(HIT(K_B)||HIT(K_SEL))dclose=1;}}
  if(HIT(K_START)){ /* pantalla de equipo: A usa Pocion, R usa Eter en la heroina elegida */
   int cur=0,swapnext=0;char note[40];note[0]=0;int nt=0;
   while(1){poll();for(int y=0;y<160;y++)rect(0,y,240,1,RGB(6,8,20));
    ctext(3,"EQUIPO: 4 ACTIVOS / HASTA 6",RGB(31,28,12));
    if(HIT(K_U)||HIT(K_D))cur^=2;if(HIT(K_L)||HIT(K_R))cur^=1;
    for(int i=0;i<4;i++){int cx=4+(i%2)*118,cy=14+(i/2)*58;
     if(i==cur)frame(cx-2,cy,116,58,RGB(31,28,8));
     portrait(cx+2,cy+6,sprite_of(i));
     text(cx+50,cy+4,H[i].name,RGB(31,31,31));
     char b[24];b[0]=0;scat(b,"Nv ");ncat(b,H[i].lv);if(H[i].status){scat(b," ");scat(b,status_tag(H[i].status));}text(cx+50,cy+14,b,RGB(31,28,12));
     b[0]=0;scat(b,"HP ");ncat(b,H[i].hp);scat(b,"/");ncat(b,H[i].mhp);text(cx+50,cy+24,b,RGB(20,31,20));
     bar(cx+50,cy+33,62,H[i].hp,H[i].mhp,RGB(10,26,10));
     b[0]=0;scat(b,"MP ");ncat(b,H[i].mp);scat(b,"/");ncat(b,H[i].mmp);text(cx+50,cy+40,b,RGB(14,22,31));
     bar(cx+50,cy+49,62,H[i].mp,H[i].mmp,RGB(10,18,30));}
    {char b[48];b[0]=0;scat(b,"Pocion ");ncat(b,potions);scat(b,"  Grande ");ncat(b,bigpotions);scat(b,"  Eter ");ncat(b,ethers);
     ctext(131,b,RGB(31,31,24));
     b[0]=0;scat(b,"Antid ");ncat(b,antidotes);scat(b,"  Pluma ");ncat(b,feathers);scat(b,"  Oro ");ncat(b,gold);
     ctext(141,b,RGB(31,31,24));}
    if(nt>0){nt--;ctext(151,note,RGB(20,31,20));}
    else{char b[48];b[0]=0;scat(b,H[cur].name);scat(b," ");scat(b,CLSN[hero_class[cur]]);
     scat(b," SEL:forma");ctext(151,b,RGB(24,28,31));}
    flip();
    if(HIT(K_A)){if(potions<=0){note[0]=0;scat(note,"Sin pociones");nt=60;}
     else if(H[cur].hp>=H[cur].mhp){note[0]=0;scat(note,"Ya tiene el HP lleno");nt=60;}
     else{potions--;H[cur].hp+=45;if(H[cur].hp>H[cur].mhp)H[cur].hp=H[cur].mhp;beep(1568,7);note[0]=0;scat(note,H[cur].name);scat(note," +45 HP");nt=60;}}
    if(HIT(K_LT)){if(antidotes<=0){note[0]=0;scat(note,"Sin antidotos");nt=60;}
     else if(!H[cur].status){note[0]=0;scat(note,"Sin estado alterado");nt=60;}
     else{antidotes--;H[cur].status=0;H[cur].sturn=0;beep(1568,7);note[0]=0;scat(note,H[cur].name);scat(note," curada");nt=60;}}
    if(HIT(K_RT)){if(ethers<=0){note[0]=0;scat(note,"Sin eteres");nt=60;}
     else if(H[cur].mp>=H[cur].mmp){note[0]=0;scat(note,"Ya tiene el MP lleno");nt=60;}
     else{ethers--;H[cur].mp+=20;if(H[cur].mp>H[cur].mmp)H[cur].mp=H[cur].mmp;beep(1976,7);note[0]=0;scat(note,H[cur].name);scat(note," +20 MP");nt=60;}}
    if(HIT(K_SEL)){int ri=-1;
     if(res_joined[swapnext])ri=swapnext;else if(res_joined[1-swapnext])ri=1-swapnext;
     if(ri<0){note[0]=0;scat(note,"Izan y Dario aun no se unen");nt=90;}
     else{Hero th;copy_hero(&th,&H[cur]);copy_hero(&H[cur],&R[ri]);copy_hero(&R[ri],&th);
      int ti=hero_id[cur];hero_id[cur]=res_id[ri];res_id[ri]=ti;
      ti=hero_class[cur];hero_class[cur]=res_class[ri];res_class[ri]=ti;
      swapnext=1-ri;save();note[0]=0;scat(note,"Formacion guardada");nt=90;beep(1568,7);}}
    if(HIT(K_B)||HIT(K_START))break;}}
  if(HIT(K_LT)&&mvl==0){ /* BUSCAR tesoros ocultos */
   if(steps-lastsearch<25)msg("Ya buscaron por aqui.","Prueba la hierba alta.");
   else{lastsearch=steps;char tl2=tileat(ptx,pty);
    int near=(tl2=='g'||tl2=='F');
    for(int dy=-1;dy<=1&&!near;dy++)for(int dx=-1;dx<=1;dx++){char tt=tileat(ptx+dx,pty+dy);if(tt=='g'||tt=='F')near=1;}
    if(near&&rndn(100)<55){int r=rndn(3);
     if(r==0){int g=40+rndn(90);gold+=g;if(gold>9999)gold=9999;char b[40];b[0]=0;scat(b,"Tesoro de la isla! +");ncat(b,g);scat(b,"G");msg(b,""); }
     else if(r==1){potions++;msg("Tesoro oculto: 1 pocion!","");}
     else{ethers++;msg("Tesoro oculto: 1 eter!","");}
     beep(1568,9);save();}
    else msg("Nada por aqui...","Explora: hay tesoros ocultos.");}}
  if(HIT(K_A)&&mvl==0){
   int fx=ptx+(face==3?1:face==2?-1:0),fy=pty+(face==1?1:face==0?-1:0);
   char tl=tileat(fx,fy);int k=npc_at(fx,fy);
   if(k&&!mapid){int i=k-1;npcdir[i]=face^1;
    if(NPCS[i].who==1){
      if(queststage==0){queststage=1;questkills=0;msg("Lyra: Mision! Vence 6","enemigos y vuelve conmigo.");save();}
      else if(queststage==1&&questkills>=6){queststage=2;gold+=300;if(gold>9999)gold=9999;feathers++;msg("Lyra: Lo lograron!","Premio: 300G y 1 pluma.");save();}
      else if(queststage==1){char qb[36];qb[0]=0;scat(qb,"Lyra: Llevan ");ncat(qb,questkills);scat(qb," de 6 enemigos.");msg(qb,"Sigue asi!");}
      else msg("Lyra: Gracias por todo!","Eres la mejor, Aria.");}
    else talk(NPCS[i].who,bossdone?NPC_DONE[i]:NPCS[i].line,t);}
   else if(mapid==10&&(k==6||tl=='c'))cafe_menu();
   else if(mapid==11&&(k==7||tl=='Z'))fashion_menu();
   else if(mapid==12&&k==8)talk(3,"Kaede: Cafe al sur, moda al este.",t);
   else if(mapid==12&&tl=='J'){if(gardenchest)msg("Cofre vacio.","");else{gardenchest=1;bigpotions++;feathers++;gold+=300;if(gold>9999)gold=9999;beep(1568,9);msg("Cofre del jardin:","Pocion G, pluma y 300G!");save();}}
   else if(mapid>=18&&k==9){int ci=mapid-18;
    if(ci==0&&!res_joined[0]){res_joined[0]=1;save();msg("Izan se une al grupo!","Cambialo desde Equipo (SELECT).");}
    else if(ci==1&&!res_joined[1]){res_joined[1]=1;save();msg("Dario se une al grupo!","Cambialo desde Equipo (SELECT).");}
    else{const char*gl[7]={"Kaede: No temas al agua. Leviatan duerme al este.",
     "Lyra: Otra isla arde. El Dragon vigila Fulgor, al este.",
     "Sana: Ve al altar de Loto, al este. El Titan te espera.",
     "Kaede: Bruma guarda una reliquia. La Bruja esta al este.",
     "Sana: Las ruinas revelan su voz. La Reina espera al este.",
     "Lyra: Busca tres sellos. El Caballero Carmesi, al este.",
     "Aria: El Oraculo ve todo. Es el altar final, al este."};
     talk(ci%4,gl[ci],t);}}
   else if(mapid>=18&&tl=='J'){int ci=mapid-18;
    if(isl_chest[ci])msg("El cofre esta vacio.","");
    else{isl_chest[ci]=1;bigpotions+=1;feathers+=1;gold+=300+ci*150;if(gold>9999)gold=9999;beep(1568,9);
     if(ci==0||ci==3||ci==6){relics++;msg("Reliquia recuperada!","Tres reliquias esperan en islas.");}
     else if(ci==1||ci==4){sellos++;msg("Sello recuperado!","Los sellos abren el cielo.");}
     else{runas++;msg("Runa recuperada!","Tres runas la despiertan.");}
     save();}}
   else if(mapid>=18&&tl=='B'){int ci=mapid-18;
    const char*bi[7]={"Leviatan Coral: La marea me protege!","Dragon de Fulgor: Fulgor no se apaga!",
     "Titan de Loto: Loto florece otra vez!","Bruja de Bruma: Ahi duerme la Sombra...",
     "Reina de Ruinas: El eco de las ruinas!","Caballero Carmesi: Deten la Tempestad!",
     "Oraculo de Cristal: El cristal ya brilla..."};
    if(isl_boss[ci])msg("La isla esta en paz.",ci==6?"El cielo esta en paz.":"Regresa al puerto (oeste).");
    else{msg(bi[ci],"JEFE DE LA ISLA");int r=battle(10+ci);
     if(r==1){isl_boss[ci]=1;
      if(ci==2&&sellos<3){sellos++;msg("Sello del Titan!","Los sellos abren el cielo.");}
      if(ci==3&&runas<3){runas++;msg("Runa de Bruma!","Tres runas la despiertan.");}
      save();msg(ci==6?"El oraculo cede su luz.":"La isla renacio.","Las islas renacieron.");}
     else if(r<0)gameover();}}
   else if(mapid>=13&&mapid<18&&k==9){const char*gl[5]={
     "Lyra: La Sirena canta al sureste. El portal este se abre tras vencerla.",
     "Kaede: El Dragon Rubi duerme al sureste. Cuidado con la lava!",
     "Sana: La niebla esconde a su Reina al sureste. Purifica estados.",
     "Aria: El Caballero Eclipse guarda el Castillo, al sureste.",
     "Aria: Es el final. La Madre Cristal nos espera al sureste!"};
    talk((mapid-13)%4,gl[mapid-13],t);}
   else if(mapid>=13&&mapid<18&&tl=='J'){int ci=mapid-13;
    if(chestx[ci])msg("Cofre vacio.","");
    else{chestx[ci]=1;bigpotions+=2;feathers+=1;ethers+=1;gold+=500+ci*250;if(gold>9999)gold=9999;beep(1568,9);
     char cb[44];cb[0]=0;scat(cb,"Cofre: 2 pociones G, pluma,");msg(cb,"eter y mucho oro!");save();}}
   else if(mapid>=13&&mapid<18&&(tl=='B'||tl=='Z'||tl=='V')){int ci=mapid-13;
    const char*bi[5]={"Sirena Luna: Mi canto es eterno!","Dragon Rubi: Arderan como rubies!",
     "Reina Niebla: Perdidas en mi niebla...","Caballero Eclipse: Nadie pasa al cielo!",
     "Madre Cristal: Yo soy el origen de todo!"};
    if(bossx[ci])msg("La zona esta en paz.",ci==4?"Juego completado!":"Capitulo completado!");
    else{msg(bi[ci],ci==4?"JEFE FINAL - Capitulo 8":"");int r=battle(5+ci);
     if(r==1){bossx[ci]=1;save();ending2(4+ci);
      if(ci==4)msg("FIN: el cristal brilla!","Gracias por jugar, Brandon.");}
     else if(r<0)gameover();}}
   else if(k==5||(mapid>=6&&mapid<=9&&tl=='c')){if(mapid==6)shop_menu(1);else if(mapid==7)shop_menu(0);else talk(INPC[mapid-6].who,INPC[mapid-6].line,t);}
   else if(!mapid&&tl=='i'){int n=4;for(int q=0;q<4;q++)if(fx==TOWN_DOORS[q][0]+2&&fy==TOWN_DOORS[q][1]+1)n=q;msg(SIGN_A[n],SIGN_B[n]);}
   else if(mapid==1&&tl=='X'){warp(2,14,17,0,3);msg("Cueva del Cristal","Mision: busca al Guardian");}
   else if(mapid==2&&tl=='K'){if(chestdone)msg("Cofre vacio.","");else{chestdone=1;potions+=2;gold+=120;if(gold>9999)gold=9999;beep(1568,9);
     msg("Cofre: 2 pociones y 120G!","");save();}}
   else if(mapid==2&&tl=='B'){if(bossdone)msg("El cristal brilla en paz.","Capitulo completado!");
    else{msg("Guardian del Cristal:","Quien despierta mi sueno?!");int r=battle(1);
     if(r==1){bossdone=1;save();ending2(1);}else if(r<0)gameover();}}
   else if(mapid==1&&tl=='N'){if(!bossdone)msg("Un sendero al este...","Primero vence al Guardian.");
    else{warp(3,1,8,3,0);msg("Bosque Este","Capitulo 2: Torre Sombra");}}
   else if(mapid==3&&tl=='Y'){warp(4,14,17,0,3);msg("Torre Sombra","La Reina espera arriba...");}
   else if(mapid==3&&tl=='J'){if(chest2done)msg("Cofre vacio.","");else{chest2done=1;bigpotions+=2;feathers+=1;gold+=250;if(gold>9999)gold=9999;beep(1568,9);
     msg("Cofre: 2 pociones G,","1 pluma y 250G!");save();}}
   else if(mapid==5&&tl=='J'){if(chest3done)msg("Cofre vacio.","");else{chest3done=1;bigpotions+=2;feathers+=1;gold+=400;if(gold>9999)gold=9999;beep(1568,9);
     msg("Cofre: 2 pociones G,","1 pluma y 400G!");save();}}
   else if(mapid==5&&tl=='V'){if(boss3done)msg("El desierto esta en paz.","Capitulo 3 completado!");
    else{msg("Rey de Arena:","El sol es mi corona!");int r=battle(3);
     if(r==1){boss3done=1;save();ending2(3);}else if(r<0)gameover();}}
   else if(mapid==4&&tl=='Z'){if(boss2done)msg("La torre esta en paz.","Capitulo 2 completado!");
    else{msg("Reina Sombra:","El cristal sera mio!");int r=battle(2);
     if(r==1){boss2done=1;save();ending2(2);}else if(r<0)gameover();}}
  }
 }
}
static void title(void){
 int sel=0,t=0;int has=SRAM[0]=='C'&&SRAM[1]=='C';if(has)load();
 while(1){poll();t++;
  draw_bg(0);
  text2(28,12,"CRISTALES",RGB(31,28,12),2);text2(52,30,"DEL CIELO",RGB(18,28,31),2);
  ctext(50,"v2.2.0 - Archipielago",RGB(31,31,31));
  for(int i=0;i<4;i++)girl(56+i*36,96,i,1,t+i*6);
  if(HIT(K_U)||HIT(K_D))sel=sel?0:1;
  if(has){char rb[48];int mins=playframes/3600,secs=(playframes/60)%60;
   rb[0]=0;scat(rb,"Pasos ");ncat(rb,steps);scat(rb," Batallas ");ncat(rb,battles);
   scat(rb," Tiempo ");ncat(rb,mins);scat(rb,":");if(secs<10)scat(rb,"0");ncat(rb,secs);
   ctext(119,rb,RGB(24,28,24));}
  box(72,128,96,28);text(88,133,"Nueva partida",sel==0?RGB(31,28,8):RGB(31,31,31));
  text(88,144,"Continuar",has?(sel==1?RGB(31,28,8):RGB(31,31,31)):RGB(14,14,14));
  text(80,133+sel*11,">",RGB(31,28,8));
  flip();
  if(HIT(K_A)||HIT(K_START)){if(sel==1&&has){load();}else{newgame();class_select();
    for(int y=0;y<160;y++)rect(0,y,240,1,RGB(4,6,16));
    portrait(8,20,0);box(56,20,176,52);text_wrap(64,28,20,"Aria: El cristal se apaga... Vamos a la cueva, al norte del campo.",RGB(31,31,31));
    ctext(140,"Camina: cruceta  Hablar: A",RGB(28,28,28));flip();waitkey();}
   musicmode=0;fade(0);return;}}
}
int main(void){
 REG_DISPCNT=0x0403;*(volatile u16*)0x04000204=0x4317; /* WAITCNT: ROM 3/1 + prefetch */ snd_init();obj_init();musicmode=2;
 newgame();title();explore();
 return 0;}
