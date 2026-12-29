typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define REG_DISPCNT (*(volatile u16*)0x04000000)
#define REG_VCOUNT (*(volatile u16*)0x04000006)
#define REG_KEYS (*(volatile u16*)0x04000130)
#define VRAM ((volatile u16*)0x06000000)
#define SRAM ((volatile u8*)0x0E000000)
static u16 *BB=(u16*)0x02000000;
#include "font.h"
#define RGB(r,g,b) ((u16)((r)|((g)<<5)|((b)<<10)))
static u32 rng=1234567;
static int gframe,musicmode,chestdone,shake;
static const unsigned short NOTES[16]={1046,1175,1319,1397,1568,1760,1976,2093,1568,1760,2093,1760,1568,1397,1319,1175};
static void snd_init(void){*(volatile u16*)0x04000084=0x0080;*(volatile u16*)0x04000080=0xFF77;*(volatile u16*)0x04000082=0xFF02;}
static void beep(int hz,int vol){int f=2048-(131072/hz);if(f<0)f=0;if(f>2047)f=2047;
 *(volatile u16*)0x04000060=0;*(volatile u16*)0x04000062=(vol<<12)|(2<<6)|0x20;*(volatile u16*)0x04000064=0x8000|f;}
static void music_tick(void){if(gframe%14)return;int n=(gframe/14)%16;
 if(musicmode==1)beep(NOTES[(n*3)%16]/2,5);else if(musicmode==2)beep(NOTES[n],4);
 else if(musicmode==3)beep(NOTES[(n/2*5+3)%16]/4,4);else beep(NOTES[n]/2,3);}
static void fade(int out){*(volatile u16*)0x04000050=0x00FF;for(int i=0;i<=16;i++){*(volatile u16*)0x04000054=out?i:16-i;
  while(REG_VCOUNT>=160);while(REG_VCOUNT<160);}if(!out)*(volatile u16*)0x04000054=0;}
static u32 rnd(void){rng=rng*1664525+1013904223;return rng>>16;}
static int rndn(int n){return rnd()%n;}
static void vsync(void){while(REG_VCOUNT>=160);while(REG_VCOUNT<160);}
static void flip(void){gframe++;music_tick();vsync();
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
typedef struct{const char*name,*cls,*esp;int hp,mhp,mp,mmp,atk,def,lv,xp;u16 hair,dress,acc;}Hero;
static Hero H[4];
static int gold,potions,ethers,bossdone,mapid,pxx,pyy,dir,steps;
static void newgame(void){
 const char*nm[4]={"Aria","Lyra","Sana","Kaede"};const char*cl[4]={"Espadachina","Maga","Sanadora","Arquera"};
 const char*es[4]={"Corte Aurora","Nova Estelar","Luz Renaciente","Lluvia de Flechas"};
 u16 hair[4]={RGB(31,18,22),RGB(12,10,28),RGB(31,26,14),RGB(8,22,14)};
 u16 dr[4]={RGB(26,6,12),RGB(10,8,26),RGB(28,28,30),RGB(6,18,10)};
 u16 ac[4]={RGB(31,24,8),RGB(10,25,31),RGB(31,14,20),RGB(31,20,6)};
 int hp[4]={62,44,50,52},mp[4]={18,34,30,20},at[4]={15,11,9,13},df[4]={7,4,5,6};
 for(int i=0;i<4;i++){H[i].name=nm[i];H[i].cls=cl[i];H[i].esp=es[i];H[i].hp=H[i].mhp=hp[i];H[i].mp=H[i].mmp=mp[i];
  H[i].atk=at[i];H[i].def=df[i];H[i].lv=1;H[i].xp=0;H[i].hair=hair[i];H[i].dress=dr[i];H[i].acc=ac[i];}
 gold=120;potions=3;ethers=2;bossdone=0;chestdone=0;mapid=0;pxx=15;pyy=12;dir=1;steps=0;}
/* save SRAM */
static void save(void){u8 b[96];for(int i=0;i<96;i++)b[i]=0;b[0]='C';b[1]='C';b[2]='G';b[3]='2';
 int o=4;for(int i=0;i<4;i++){b[o++]=H[i].lv;
  b[o++]=H[i].hp&255;b[o++]=H[i].hp>>8;b[o++]=H[i].mhp&255;b[o++]=H[i].mhp>>8;
  b[o++]=H[i].mp&255;b[o++]=H[i].mp>>8;b[o++]=H[i].mmp&255;b[o++]=H[i].mmp>>8;
  b[o++]=H[i].atk;b[o++]=H[i].def;b[o++]=H[i].xp&255;b[o++]=H[i].xp>>8;}
 b[o++]=gold&255;b[o++]=gold>>8;b[o++]=potions;b[o++]=ethers;b[o++]=bossdone;b[o++]=chestdone;
 for(int i=0;i<96;i++)SRAM[i]=b[i];}
static int load(void){
 if(SRAM[0]!='C'||SRAM[1]!='C'||SRAM[2]!='G')return 0;
 if(SRAM[3]=='2'){newgame();int o=4;
  for(int i=0;i<4;i++){H[i].lv=SRAM[o++];H[i].hp=SRAM[o]|(SRAM[o+1]<<8);o+=2;H[i].mhp=SRAM[o]|(SRAM[o+1]<<8);o+=2;
   H[i].mp=SRAM[o]|(SRAM[o+1]<<8);o+=2;H[i].mmp=SRAM[o]|(SRAM[o+1]<<8);o+=2;
   H[i].atk=SRAM[o++];H[i].def=SRAM[o++];H[i].xp=SRAM[o]|(SRAM[o+1]<<8);o+=2;}
  gold=SRAM[o]|(SRAM[o+1]<<8);o+=2;potions=SRAM[o++];ethers=SRAM[o++];bossdone=SRAM[o++];chestdone=SRAM[o];}
 else if(SRAM[3]=='1'){newgame();int o=4; /* formato v1.0/v1.1 (campos de 8 bits) */
  for(int i=0;i<4;i++){H[i].lv=SRAM[o++];H[i].hp=SRAM[o++];H[i].mhp=SRAM[o++];H[i].mp=SRAM[o++];H[i].mmp=SRAM[o++];H[i].atk=SRAM[o++];H[i].def=SRAM[o++];H[i].xp=SRAM[o++];}
  gold=SRAM[o]|(SRAM[o+1]<<8);o+=2;potions=SRAM[o++];ethers=SRAM[o++];bossdone=SRAM[o++];chestdone=SRAM[o];}
 else return 0;
 for(int i=0;i<4;i++){if(H[i].lv<1)H[i].lv=1;if(H[i].mhp<1)H[i].mhp=1;if(H[i].hp>H[i].mhp)H[i].hp=H[i].mhp;if(H[i].mp>H[i].mmp)H[i].mp=H[i].mmp;}
 mapid=0;pxx=15;pyy=12;return 1;}
/* drawing characters */
static void girl(int x,int y,int i,int big,int walk){
 Hero*h=&H[i];int s=big?2:1;int bob=(walk&8)?s:0;y+=bob;
 ellip(x+8*s,y+30*s,8*s,2*s,RGB(2,6,4));
 rect(x+3*s,y+2*s,10*s,16*s,h->hair);circ(x+8*s,y+4*s,6*s,h->hair);
 circ(x+8*s,y+8*s,5*s,RGB(31,24,19));
 rect(x+3*s,y+3*s,10*s,3*s,h->hair);rect(x+3*s,y+5*s,2*s,7*s,h->hair);rect(x+11*s,y+5*s,2*s,7*s,h->hair);
 px(x+6*s,y+8*s,RGB(4,4,10));px(x+9*s,y+8*s,RGB(4,4,10));
 if(big){rect(x+5*s,y+8*s,2,2,RGB(6,10,20));rect(x+9*s,y+8*s,2,2,RGB(6,10,20));px(x+5*s,y+10*s,RGB(31,18,18));px(x+10*s,y+10*s,RGB(31,18,18));}
 circ(x+12*s,y+3*s,2*s,h->acc);
 tri(x+1*s,y+13*s,14*s,12*s,h->dress);rect(x+6*s,y+13*s,4*s,4*s,h->acc);
 rect(x+5*s,y+25*s,2*s,5*s,RGB(31,24,19));rect(x+9*s,y+25*s,2*s,5*s,RGB(31,24,19));
 rect(x+4*s,y+29*s,3*s,2*s,RGB(10,6,6));rect(x+9*s,y+29*s,3*s,2*s,RGB(10,6,6));
 if(i==0){line(x+14*s,y+14*s,x+20*s,y+4*s,RGB(28,30,31));line(x+13*s,y+15*s,x+16*s,y+12*s,RGB(31,24,8));}
 if(i==1){line(x+14*s,y+22*s,x+17*s,y+4*s,RGB(16,10,6));circ(x+17*s,y+4*s,3*s,RGB(10,25,31));px(x+17*s,y+4*s,RGB(31,31,31));}
 if(i==2){line(x+14*s,y+22*s,x+16*s,y+6*s,RGB(24,20,10));circ(x+16*s,y+5*s,3*s,RGB(31,20,24));}
 if(i==3){for(int j=-6;j<=6;j++)px(x+(15+(6-(j<0?-j:j))/2)*s,y+(14+j)*s,RGB(18,10,4));line(x+15*s,y+8*s,x+15*s,y+20*s,RGB(28,28,28));}
}
static void portrait(int x,int y,int i){Hero*h=&H[i];box(x,y,44,44);
 rect(x+8,y+4,28,34,h->hair);circ(x+22,y+12,14,h->hair);circ(x+22,y+18,11,RGB(31,24,19));
 rect(x+10,y+8,24,7,h->hair);tri(x+14,y+14,6,6,h->hair);tri(x+24,y+14,6,6,h->hair);
 rect(x+16,y+18,4,6,RGB(6,8,18));rect(x+25,y+18,4,6,RGB(6,8,18));px(x+17,y+19,RGB(31,31,31));px(x+26,y+19,RGB(31,31,31));
 ellip(x+14,y+26,3,2,RGB(31,18,18));ellip(x+31,y+26,3,2,RGB(31,18,18));rect(x+20,y+27,5,2,RGB(24,8,12));
 circ(x+34,y+8,4,h->acc);tri(x+8,y+32,28,10,h->dress);line(x+13,y+7,x+19,y+16,RGB(31,31,31));line(x+15,y+18,x+13,y+16,RGB(4,4,8));line(x+29,y+18,x+31,y+16,RGB(4,4,8));circ(x+22,y+34,3,h->acc);px(x+22,y+34,RGB(31,31,31));}
/* maps 30x20 */
static const char*TOWN[20]={
"TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
"T......F......,,,,......F....T",
"T..RRRRR......,,,,....RRRRR..T",
"T..RHHHR..TT..,,,,..T.RHHHR..T",
"T..RHHHR......,,,,....RHHHT..T",
"T..HHDHH..F...,,,,.F..HHSHH..T",
"T..........,,,,,,,,,,,,......T",
"T..F..TT...,,,,....TT...F....T",
"T......... ,,,,..............T",
"T..RRRR...,,,,...F...RRRR....T",
"T..RHHHR..,,,,.......RHHHR...T",
"T..HHHHH..,,,,..TT...HHHHH...T",
"T......F..,,,,...............T",
"T..TT.....,,,,.....F..TT.....T",
"T.........,,,,...............T",
"T..F......,,,,......C........T",
"T....WW...,,,,...WW..........T",
"T...WWWW..,,,,..WWWW..F......T",
"T.........,,,,...............T",
"TTTTTTTTTTTTTTEETTTTTTTTTTTTTT"};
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
"T..TT........,,..............T",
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
static char tileat(int x,int y){if(x<0||y<0||x>=30||y>=20)return 'T';return (mapid==2?CAVE:mapid?FIELD:TOWN)[y][x];}
static int solid(char t){return t=='T'||t=='H'||t=='R'||t=='W'||t=='C'||t=='D'||t=='S'||t=='X'||t=='#'||t=='K'||t=='B';}
static void drawtile(int sx,int sy,char t,int wx,int wy){
 int alt=(wx+wy)&1;
 if(mapid==2)rect(sx,sy,16,16,alt?RGB(7,7,12):RGB(9,8,14));else if(mapid==0)rect(sx,sy,16,16,alt?RGB(8,20,8):RGB(9,22,9));else rect(sx,sy,16,16,alt?RGB(6,16,10):RGB(7,18,11));
 if(t==','){rect(sx,sy,16,16,RGB(24,20,14));px(sx+3,sy+5,RGB(18,14,9));px(sx+11,sy+11,RGB(18,14,9));}
 if(t=='F'){if(((gframe>>4)+wx+wy)&3)px(sx+8,sy+2,RGB(31,31,20));px(sx+4,sy+6,RGB(31,14,22));px(sx+11,sy+10,RGB(31,26,8));px(sx+8,sy+3,RGB(28,20,31));px(sx+4,sy+7,RGB(6,20,6));px(sx+11,sy+11,RGB(6,20,6));}
 if(t=='T'){rect(sx+7,sy+10,3,6,RGB(14,8,4));circ(sx+8,sy+7,7,RGB(4,16,6));circ(sx+5,sy+9,5,RGB(6,20,8));circ(sx+11,sy+9,5,RGB(5,18,7));px(sx+5,sy+5,RGB(31,16,20));px(sx+11,sy+7,RGB(31,16,20));}
 if(t=='R'){rect(sx,sy,16,16,RGB(24,8,10));for(int i=0;i<4;i++)rect(sx,sy+i*4,16,1,RGB(16,5,7));}
 if(t=='H'){rect(sx,sy,16,16,RGB(28,24,18));rect(sx,sy+13,16,3,RGB(20,16,12));rect(sx+3,sy+4,5,6,RGB(12,24,30));frame(sx+3,sy+4,5,6,RGB(16,10,6));rect(sx+10,sy+4,4,6,RGB(31,26,14));frame(sx+10,sy+4,4,6,RGB(16,10,6));}
 if(t=='D'||t=='S'){rect(sx,sy,16,16,RGB(28,24,18));rect(sx+4,sy+2,8,14,RGB(14,8,4));frame(sx+4,sy+2,8,14,RGB(31,24,8));px(sx+10,sy+9,RGB(31,24,8));}
 if(t=='W'){int a=(gframe>>3)&3;rect(sx,sy,16,16,RGB(6,14,28));line(sx+1+a,sy+5,sx+6+a,sy+5,RGB(18,28,31));line(sx+9-a,sy+11,sx+14-a,sy+11,RGB(18,28,31));px(sx+4+a,sy+8,RGB(31,31,31));}
 if(t=='C'){tri(sx+3,sy+2,10,13,RGB(10,24,30));tri(sx+5,sy+5,6,10,RGB(18,30,31));px(sx+8,sy+4,RGB(31,31,31));}
 if(t=='X'){rect(sx,sy,16,16,RGB(10,10,14));ellip(sx+8,sy+10,6,7,RGB(2,2,5));tri(sx+2,sy,12,5,RGB(18,18,24));}
 if(t=='g'){rect(sx,sy,16,16,RGB(5,18,7));for(int i=0;i<6;i++){int gx=sx+2+i*2;line(gx,sy+15,gx-2,sy+4,RGB(10,26,10));line(gx,sy+15,gx+2,sy+5,RGB(14,28,12));}}
 if(t=='E'){rect(sx,sy,16,16,RGB(24,20,14));}
 if(t=='#'){rect(sx,sy,16,16,RGB(13,12,18));tri(sx,sy+4,16,12,RGB(18,17,24));px(sx+4,sy+6,RGB(24,23,30));px(sx+11,sy+10,RGB(8,8,12));}
 if(t=='K'){rect(sx+2,sy+6,12,9,RGB(18,10,4));rect(sx+2,sy+4,12,4,RGB(24,14,6));frame(sx+2,sy+4,12,11,RGB(31,24,8));rect(sx+7,sy+8,2,4,RGB(31,24,8));}
 if(t=='B'){tri(sx+2,sy+1,12,15,RGB(10,26,31));tri(sx+5,sy+5,6,11,RGB(20,31,31));px(sx+8,sy+4,RGB(31,8,16));}
}
/* Cache de tiles: cada tile (mapa, tipo, alternancia, animacion) se dibuja una vez
 * en un buffer y luego solo se copia; el mapa deja de redibujar cientos de primitivas por frame. */
#define TC_SLOTS 300
#define TC_BASE ((u16*)0x02013000)
static const char TCH[]=".,FTRHDSWCXgE#KB";
static short tc_slot[3*16*2*4];static int tc_n,tc_init;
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
 int alt=(wx+wy)&1,an=0;
 if(t=='F')an=(((gframe>>4)+wx+wy)&3)?1:0;else if(t=='W')an=(gframe>>3)&3;
 int key=((mapid*16+tid)*2+alt)*4+an;int sl=tc_slot[key];
 if(sl<0){
  if(tc_n>=TC_SLOTS){drawtile(sx,sy,t,wx,wy);return;}
  sl=tc_n++;tc_slot[key]=sl;
  u16*keep=BB;BB=scratch;drawtile(0,0,t,wx,wy);BB=keep;
  u16*d=TC_BASE+sl*256;for(int j=0;j<16;j++)for(int i=0;i<16;i++)d[j*16+i]=scratch[j*240+i];}
 blit_tile(sx,sy,TC_BASE+sl*256);}
typedef struct{int x,y,who;const char*line;}Npc;
static const char*NPC_DONE[4]={"Lyra: El cristal brilla de nuevo. Gracias, Aria!","Sana: Descansen en la posada, se lo ganaron.","Kaede: Dicen que hay mas cuevas al este...","Aria: Fue un gran viaje. Esto recien empieza."};
static const Npc NPCS[4]={{10,7,1,"Lyra: El cristal del cielo se apaga..."},{20,12,2,"Sana: La posada cura a todas."},{8,13,3,"Kaede: Al sur esta el campo."},{22,7,0,"Aria: La cueva esta al norte del campo."}};
static void drawmap(int frame){
 int camx=pxx*16-112,camy=pyy*16-72;if(camx<0)camx=0;if(camy<0)camy=0;if(camx>240)camx=240;if(camy>160)camy=160;
 for(int ty=0;ty<20;ty++)for(int tx=0;tx<30;tx++){int sx=tx*16-camx,sy=ty*16-camy;if(sx>-16&&sx<240&&sy>-16&&sy<160)drawtile(sx,sy,tileat(tx,ty),tx,ty);}
 if(!mapid)for(int i=0;i<4;i++)girl(NPCS[i].x*16-camx,NPCS[i].y*16-camy-14,NPCS[i].who,0,frame+i*3);
 girl(pxx*16-camx,pyy*16-camy-14,0,0,frame);
 box(4,4,150,18);text(10,9,mapid?"Campo Cristal":"Ciudad Aurora",RGB(31,28,16));
 char b[24];numstr(b,gold);text(112,9,b,RGB(31,24,8));text(140,9,"G",RGB(31,24,8));
}
/* battle */
typedef struct{const char*name;int hp,mhp,atk,def,xp,gold,type;}Enemy;
static Enemy E[3];static int ne,bossfight;
static void enemy_draw(int x,int y,int type,int t){
 ellip(x+16,y+34,15,3,RGB(2,6,4));
 if(type==0){ellip(x+16,y+24,14,11,RGB(10,24,30));ellip(x+12,y+19,6,4,RGB(20,30,31));circ(x+11,y+23,2,RGB(4,4,10));circ(x+21,y+23,2,RGB(4,4,10));tri(x+12,y+2,8,12,RGB(18,30,31));}
 if(type==1){int f=(t&8)?-3:3;tri(x-2,y+8+f,16,10,RGB(16,10,24));tri(x+18,y+8+f,16,10,RGB(16,10,24));circ(x+16,y+18,9,RGB(24,16,30));circ(x+12,y+16,2,RGB(31,10,10));circ(x+20,y+16,2,RGB(31,10,10));tri(x+10,y+4,4,7,RGB(24,16,30));tri(x+18,y+4,4,7,RGB(24,16,30));}
 if(type==2){rect(x+4,y+10,24,22,RGB(16,16,20));rect(x+8,y+2,16,12,RGB(20,20,24));circ(x+13,y+8,2,RGB(31,20,6));circ(x+20,y+8,2,RGB(31,20,6));rect(x-2,y+12,7,18,RGB(13,13,17));rect(x+27,y+12,7,18,RGB(13,13,17));tri(x+12,y-6,8,10,RGB(10,24,30));}
 if(type==3){ellip(x+16,y+24,13,8,RGB(28,14,4));circ(x+26,y+16,7,RGB(30,16,5));tri(x+21,y+4,5,8,RGB(28,14,4));tri(x+28,y+4,5,8,RGB(28,14,4));circ(x+28,y+15,2,RGB(4,4,4));tri(x-4,y+12,12,16,RGB(31,20,6));}
 if(type==4){int f=(t&8)?2:-2;ellip(x+6,y+12+f,8,4,RGB(24,28,31));ellip(x+26,y+12-f,8,4,RGB(24,28,31));circ(x+16,y+12,7,RGB(20,16,28));circ(x+16,y+13,5,RGB(28,24,26));tri(x+9,y+18,14,16,RGB(14,10,24));circ(x+14,y+12,1,RGB(31,10,20));circ(x+18,y+12,1,RGB(31,10,20));}
 if(type==5){rect(x-4,y+6,40,30,RGB(12,12,20));rect(x+2,y-8,28,18,RGB(16,16,26));circ(x+11,y+1,3,RGB(31,8,16));circ(x+22,y+1,3,RGB(31,8,16));tri(x+8,y-24,16,18,RGB(10,26,31));tri(x+12,y-20,8,14,RGB(20,31,31));rect(x-12,y+10,9,24,RGB(10,10,16));rect(x+35,y+10,9,24,RGB(10,10,16));}
}
static void battle_bg(int t){
 for(int y=0;y<160;y++){int r=6+y/12,g=8+y/10,b=24-y/14;rect(0,y,240,1,RGB(r>31?31:r,g>31?31:g,b<6?6:b));}
 for(int i=0;i<40;i++)px((i*53+t/8)%240,(i*29)%50,RGB(31,31,28));
 circ(208,26,13,RGB(30,28,22));circ(203,23,11,RGB(12,14,26));
 for(int i=0;i<5;i++){int mx=i*56-((t/4)%56);tri(mx,44,64,42,RGB(10,12,24));tri(mx+22,44,20,14,RGB(24,26,30));}
 for(int i=0;i<6;i++){int mx=i*48-((t/2)%48);tri(mx,66,52,34,RGB(8,16,16));}
 rect(0,98,240,62,RGB(7,18,9));
 for(int i=0;i<7;i++)rect(0,102+i*9,240,2,RGB(9,22,11)); /* pseudo Mode7 ground stripes */
 for(int i=0;i<26;i++){int gx=(i*37)%240,gy=104+(i*23)%50;px(gx,gy,RGB(31,20,24));px(gx+2,gy+1,RGB(31,27,10));}
}
static void bar(int x,int y,int w,int v,int mx,u16 c){rect(x,y,w,5,RGB(6,6,10));int f=mx?w*v/mx:0;if(f<0)f=0;if(f>w)f=w;rect(x,y,f,5,c);frame(x,y,w,5,RGB(24,24,24));}
static void battle_draw(int t,int selhero,int menu,int target,const char*log1){
 battle_bg(t);
 for(int i=0;i<ne;i++){if(E[i].hp<=0)continue;int ex=18+(i%2)*44,ey=34+i*30;enemy_draw(ex,ey,E[i].type,t+i*5);
  bar(ex,ey-8,34,E[i].hp,E[i].mhp,RGB(28,8,8));if(menu>=0&&target==i)text(ex+12,ey-18,"v",RGB(31,28,8));}
 for(int i=0;i<4;i++){int hx=176+(i%2)*30,hy=22+i*24;if(H[i].hp>0)girl(hx,hy,i,1,t+i*4);
  if(selhero==i)text(hx-12,hy+16,">",RGB(31,28,8));}
 box(4,112,232,44);
 for(int i=0;i<4;i++){int x=10+(i%2)*82,y=116+(i/2)*15;text(x,y,H[i].name,selhero==i?RGB(31,28,10):RGB(31,31,31));
  char b[16];numstr(b,H[i].hp);text(x+44,y,b,RGB(20,31,20));bar(x,y+9,64,H[i].hp,H[i].mhp,RGB(10,26,10));}
 if(menu>=0){box(158,104,78,52);const char*it[5]={"Atacar","Magia","Especial","Objeto","Huir"};
  for(int i=0;i<5;i++)text(168,108+i*9,it[i],i==menu?RGB(31,28,8):RGB(31,31,31));text(160,108+menu*9,">",RGB(31,28,8));}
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
static int alive_enemies(void){int n=0;for(int i=0;i<ne;i++)if(E[i].hp>0)n++;return n;}
static int alive_heroes(void){int n=0;for(int i=0;i<4;i++)if(H[i].hp>0)n++;return n;}
static int lvup[4];
static void gain_xp(int xp,int g){gold+=g;if(gold>9999)gold=9999;
 for(int i=0;i<4;i++){lvup[i]=0;if(H[i].hp<=0)continue;H[i].xp+=xp;
  while(H[i].lv<40&&H[i].xp>=H[i].lv*30){H[i].xp-=H[i].lv*30;H[i].lv++;H[i].mhp+=8;H[i].hp+=8;H[i].mmp+=3;H[i].mp+=3;H[i].atk+=2;H[i].def+=1;lvup[i]=H[i].lv;}}}
static int battle(int boss){
 bossfight=boss;musicmode=1;fade(0);
 const char*en[5]={"Slime Cristal","Murcielago Nube","Golem","Zorro Igneo","Hada Sombria"};
 int ehp[5]={30,24,58,38,34},eat[5]={9,11,13,14,12},edf[5]={2,1,6,3,2},exp_[5]={14,16,26,22,24},eg[5]={18,22,34,30,28};
 if(boss){ne=1;E[0].name="Guardian del Cristal";E[0].hp=E[0].mhp=260;E[0].atk=17;E[0].def=7;E[0].xp=160;E[0].gold=300;E[0].type=5;}
 else{ne=1+rndn(3);for(int i=0;i<ne;i++){int ty=mapid==2?2+rndn(3):rndn(5);int sc=1+(H[0].lv-1)/2;E[i].name=en[ty];E[i].hp=E[i].mhp=ehp[ty]*sc;E[i].atk=eat[ty]+H[0].lv-1;E[i].def=edf[ty];E[i].xp=exp_[ty];E[i].gold=eg[ty];E[i].type=ty;}}
 int t=0;char logb[48]="Aparecieron enemigos!";
  while(1){
  /* hero turns */
  for(int hi=0;hi<4;hi++){if(H[hi].hp<=0||!alive_enemies())continue;
   int menu=0,target=0;while(E[target].hp<=0)target++;
   while(1){poll();t++;
    if(HIT(K_U))menu=(menu+4)%5;if(HIT(K_D))menu=(menu+1)%5;
    if(HIT(K_L)||HIT(K_R)){do{target=(target+1)%ne;}while(E[target].hp<=0);}
    battle_draw(t,hi,menu,target,0);flip();
    if(HIT(K_A))break;}
   if(menu==4){if(boss){battle_draw(t,-1,-1,-1,"No puedes huir del jefe!");flip();waitkey();hi--;continue;}
    if(rndn(100)<70){battle_draw(t,-1,-1,-1,"Escaparon!");flip();waitkey();musicmode=mapid==2?3:0;return 0;}
    battle_draw(t,-1,-1,-1,"No pudieron escapar!");flip();waitkey();continue;}
   if(menu==3){int sel2=0,cancel=0;
    while(1){poll();t++;if(HIT(K_U)||HIT(K_D))sel2^=1;
     battle_draw(t,hi,-1,-1,0);box(150,66,86,34);
     char b1[20]="Pocion x",b2[20]="Eter x";ncat(b1,potions);ncat(b2,ethers);
     text(168,72,b1,sel2==0?RGB(31,28,8):RGB(31,31,31));text(168,84,b2,sel2==1?RGB(31,28,8):RGB(31,31,31));
     text(156,72+sel2*12,">",RGB(31,28,8));flip();
     if(HIT(K_B)){cancel=1;break;}if(HIT(K_A))break;}
    if(cancel){hi--;continue;}
    if(sel2==0){if(potions>0){potions--;H[hi].hp+=45;if(H[hi].hp>H[hi].mhp)H[hi].hp=H[hi].mhp;fx(190,40+hi*24,2);
      battle_draw(t,-1,-1,-1,"Pocion usada: +45 HP");flip();waitkey();}
     else{battle_draw(t,-1,-1,-1,"Sin pociones!");flip();waitkey();hi--;}continue;}
    if(ethers>0){ethers--;H[hi].mp+=20;if(H[hi].mp>H[hi].mmp)H[hi].mp=H[hi].mmp;fx(190,40+hi*24,2);
     battle_draw(t,-1,-1,-1,"Eter usado: +20 MP");flip();waitkey();}
    else{battle_draw(t,-1,-1,-1,"Sin eteres!");flip();waitkey();hi--;}continue;}
   int dmg=0;int ex=18+(target%2)*44,ey=34+target*30;
   if(menu==0){dmg=H[hi].atk*2-E[target].def+rndn(8);fx(ex,ey,0);}
   if(menu==1){if(H[hi].mp<6){battle_draw(t,-1,-1,-1,"Sin MP!");flip();waitkey();hi--;continue;}H[hi].mp-=6;dmg=H[hi].atk*2+14-E[target].def+rndn(10);fx(ex,ey,1);}
   if(menu==2){if(H[hi].mp<12){battle_draw(t,-1,-1,-1,"Especial cuesta 12 MP!");flip();waitkey();hi--;continue;}H[hi].mp-=12;
    if(hi==2){for(int i=0;i<4;i++){H[i].hp+=38;if(H[i].hp>H[i].mhp)H[i].hp=H[i].mhp;}fx(190,50,2);
     battle_draw(t,-1,-1,-1,"Luz Renaciente cura a todas");flip();waitkey();continue;}
    dmg=H[hi].atk*3+18-E[target].def+rndn(12);fx(ex,ey,hi==3?3:1);}
   if(rndn(100)<12){dmg=dmg*3/2;}
   if(dmg<1)dmg=1;E[target].hp-=dmg;show_dmg(ex,ey-14,dmg,RGB(31,28,10));
   char b[48];int o=0;const char*nm=H[hi].name;while(nm[o]){b[o]=nm[o];o++;}b[o++]=' ';b[o++]='-';char nb[12];numstr(nb,dmg);
   for(int i=0;nb[i];i++)b[o++]=nb[i];b[o]=0;
   battle_draw(t,-1,-1,-1,b);flip();waitkey();
   if(!alive_enemies())break;}
  if(!alive_enemies()){int xp=0,g=0;for(int i=0;i<ne;i++){xp+=E[i].xp;g+=E[i].gold;}gain_xp(xp,g);
   char b[48]="Victoria! +";ncat(b,xp);scat(b," XP +");ncat(b,g);scat(b," G");battle_draw(t,-1,-1,-1,b);flip();waitkey();
   for(int i=0;i<4;i++)if(lvup[i]){char lb[40];lb[0]=0;scat(lb,H[i].name);scat(lb," sube a Nv ");ncat(lb,lvup[i]);scat(lb,"!");
    beep(2093,9);battle_draw(t,-1,-1,-1,lb);flip();waitkey();}musicmode=mapid==2?3:0;return 1;}
  /* enemy turns */
  for(int ei=0;ei<ne;ei++){if(E[ei].hp<=0)continue;int th;do{th=rndn(4);}while(H[th].hp<=0);
   int atk=E[ei].atk;if(boss&&E[ei].hp<E[ei].mhp/2)atk+=6;
   int dmg=atk*2-H[th].def+rndn(7);if(dmg<1)dmg=1;H[th].hp-=dmg;if(H[th].hp<0)H[th].hp=0;
   fx(176+(th%2)*30,22+th*24,0);show_dmg(176+(th%2)*30,8+th*24,dmg,RGB(31,14,14));
   char b[48];int o=0;const char*nm=E[ei].name;while(nm[o]&&o<28){b[o]=nm[o];o++;}b[o++]=' ';b[o++]='-';char nb[12];numstr(nb,dmg);
   for(int i=0;nb[i];i++)b[o++]=nb[i];b[o]=0;battle_draw(t,-1,-1,-1,b);flip();waitkey();
   if(!alive_heroes()){musicmode=mapid==2?3:0;return -1;}}
 }
}
/* exploration: smooth pixel movement like Pokemon/FF */
static int ppx,ppy,face,walkf,moving; /* face 0up 1down 2left 3right */
static int npcpx[4],npcpy[4],npcdir[4],npct[4];
static void walker(int x,int y,int who,int f,int wf,int mv){
 Hero*h=&H[who];int bob=mv?((wf>>3)&1):0;int leg=mv?((wf>>2)&1):0;
 ellip(x+8,y+15,7,2,RGB(2,6,4));
 /* legs walking */
 rect(x+5+(leg?2:0),y+11,3,4,RGB(31,24,19));rect(x+9-(leg?2:0),y+11,3,4,RGB(31,24,19));
 rect(x+4+(leg?2:0),y+14,4,2,RGB(10,6,6));rect(x+9-(leg?2:0),y+14,4,2,RGB(10,6,6));
 tri(x+2,y+4-bob,12,9,h->dress);rect(x+6,y+4-bob,4,3,h->acc);
 /* arms swing */
 rect(x+1,y+5-bob+(leg?1:-0),3,5,RGB(31,24,19));rect(x+12,y+5-bob+(leg?0:1),3,5,RGB(31,24,19));
 if(f==0){circ(x+8,y+1-bob,6,h->hair);rect(x+2,y+1-bob,12,7,h->hair);}
 else{rect(x+2,y-4-bob,12,9,h->hair);circ(x+8,y-2-bob,6,h->hair);circ(x+8,y+1-bob,5,RGB(31,24,19));
  rect(x+2,y-4-bob,12,3,h->hair);
  if(f==1){px(x+6,y+1-bob,RGB(4,4,10));px(x+10,y+1-bob,RGB(4,4,10));px(x+5,y+3-bob,RGB(31,18,18));px(x+11,y+3-bob,RGB(31,18,18));}
  if(f==2)px(x+4,y+1-bob,RGB(4,4,10));if(f==3)px(x+11,y+1-bob,RGB(4,4,10));}
 circ(x+12,y-4-bob,2,h->acc);
}
static int blocked_px(int x,int y){
 int tx=x/16,ty=y/16;char t=tileat(tx,ty);if(solid(t))return 1;
 if(!mapid)for(int i=0;i<4;i++){int dx=npcpx[i]-x,dy=npcpy[i]-y;if(dx<10&&dx>-10&&dy<10&&dy>-10)return 1;}
 return 0;}
static void draw_world(int t){
 int camx=ppx-112,camy=ppy-72;if(camx<0)camx=0;if(camy<0)camy=0;if(camx>240)camx=240;if(camy>160)camy=160;
 for(int ty=0;ty<20;ty++)for(int tx=0;tx<30;tx++){int sx=tx*16-camx,sy=ty*16-camy;
  if(sx>-16&&sx<240&&sy>-16&&sy<160)drawtile_c(sx,sy,tileat(tx,ty),tx,ty);}
 if(mapid!=2)for(int i=0;i<3;i++){int cx=((t/2+i*130)%420)-90,cy=24+i*48;ellip(cx,cy,42,10,RGB(5,13,6));ellip(cx+24,cy+5,30,8,RGB(5,13,6));}
 if(!mapid){ /* signs */
  text(5*16-camx+2,6*16-camy-8,"POSADA",RGB(31,28,16));text(22*16-camx+2,6*16-camy-8,"TIENDA",RGB(31,28,16));
  for(int i=0;i<4;i++)walker(npcpx[i]-camx,npcpy[i]-camy,NPCS[i].who,npcdir[i],t+i*7,1);}
 walker(ppx-camx,ppy-camy,0,face,walkf,moving);
 box(4,4,158,18);text(10,9,mapid==2?"Cueva Cristal":mapid?"Campo Cristal":"Ciudad Aurora",RGB(31,28,16));
 char b[16];numstr(b,gold);text(118,9,b,RGB(31,24,8));text(146,9,"G",RGB(31,24,8));
}
static void shop_menu(int inn){
 int sel=0;while(1){poll();
  for(int y=0;y<160;y++)rect(0,y,240,1,RGB(8,8,18+y/16));
  box(14,24,212,104);ctext(32,inn?"POSADA AURORA":"TIENDA CRISTAL",RGB(31,28,12));
  portrait(22,48,inn?2:1);
  const char*it[4];int pr[4];
  if(inn){it[0]="Dormir y curar";pr[0]=30;it[1]="Guardar partida";pr[1]=0;it[2]="Salir";pr[2]=0;}
  else{it[0]="Pocion (+45 HP)";pr[0]=25;it[1]="Eter (+20 MP)";pr[1]=35;it[2]="Guardar partida";pr[2]=0;it[3]="Salir";pr[3]=0;}
  int n=inn?3:4;
  if(HIT(K_U))sel=(sel+n-1)%n;if(HIT(K_D))sel=(sel+1)%n;
  for(int i=0;i<n;i++){text(76,52+i*14,it[i],i==sel?RGB(31,28,8):RGB(31,31,31));
   if(pr[i]){char b[12];numstr(b,pr[i]);text(198,52+i*14,b,RGB(31,24,8));}}
  text(68,52+sel*14,">",RGB(31,28,8));
  char b[24];numstr(b,gold);text(76,112,"Oro:",RGB(31,31,31));text(114,112,b,RGB(31,24,8));
  flip();
  if(HIT(K_B))return;
  if(HIT(K_A)){if(sel==n-1)return;
   if(inn&&sel==0){if(gold>=30){gold-=30;for(int i=0;i<4;i++){H[i].hp=H[i].mhp;H[i].mp=H[i].mmp;}msg("Durmieron como reinas.","HP y MP restaurados!");}
    else msg("No tienes 30 de oro.","");continue;}
   if(!inn&&sel==0){if(gold>=25){gold-=25;potions++;msg("Pocion comprada!","");}else msg("Sin oro suficiente.","");continue;}
   if(!inn&&sel==1){if(gold>=35){gold-=35;ethers++;msg("Eter comprado!","");}else msg("Sin oro suficiente.","");continue;}
   save();msg("Partida guardada!","Continua desde el titulo.");}}
}
static void ending(void){
 for(int t=0;t<600;t++){poll();
  for(int y=0;y<160;y++)rect(0,y,240,1,RGB(6+y/14,8+y/12,22-y/16));
  for(int i=0;i<50;i++)px((i*47+t/6)%240,(i*31)%80,RGB(31,31,28));
  circ(120,52,20,RGB(14,26,30));tri(104,26,32,42,RGB(18,30,31));px(120,30,RGB(31,31,31));
  for(int i=0;i<4;i++)girl(52+i*38,92,i,1,t+i*6);
  ctext(10,"CAPITULO 1 COMPLETO!",RGB(31,28,12));
  ctext(132,"Cristales del Cielo",RGB(31,31,31));ctext(144,"por zakponeck",RGB(31,28,12));
  flip();if(HIT(K_A)&&t>60)break;}
}
static void gameover(void){
 for(int y=0;y<160;y++)rect(0,y,240,1,RGB(10,4,10));
 ctext(60,"FIN DEL JUEGO",RGB(31,12,16));ctext(80,"Las waifus vuelven al pueblo...",RGB(31,31,31));flip();waitkey();
 for(int i=0;i<4;i++){H[i].hp=H[i].mhp/2;H[i].mp=H[i].mmp/2;}gold=gold>50?gold-50:0;mapid=0;ppx=15*16;ppy=12*16;musicmode=0;}
static void explore(void){
 ppx=15*16;ppy=12*16;face=1;
 for(int i=0;i<4;i++){npcpx[i]=NPCS[i].x*16;npcpy[i]=NPCS[i].y*16;npcdir[i]=1;npct[i]=i*40;}
 int t=0,cool=0;
 while(1){poll();t++;moving=0;
  int dx=0,dy=0;
  if(DOWN(K_U)){dy=-1;face=0;}else if(DOWN(K_D)){dy=1;face=1;}
  else if(DOWN(K_L)){dx=-1;face=2;}else if(DOWN(K_R)){dx=1;face=3;}
  if(dx||dy){moving=1;walkf++;
   int nx=ppx+dx*2,ny=ppy+dy*2;
   if(!blocked_px(nx+8,ny+14)){ppx=nx;ppy=ny;
    int tx=(ppx+8)/16,ty=(ppy+14)/16;char tl=tileat(tx,ty);
    if(tl=='E'){fade(1);if(mapid==0){mapid=1;ppy=18*16;}else if(mapid==2){mapid=1;ppx=14*16;ppy=2*16;}else{mapid=0;ppy=1*16;}cool=30;musicmode=mapid==2?3:0;fade(0);}
    else if(mapid==1&&tl=='g'&&cool<=0){steps++;if(rndn(100)<7){int r=battle(0);if(r<0)gameover();cool=60;}}
    else if(mapid==2&&tl=='.'&&cool<=0&&!bossdone){steps++;if(rndn(1000)<18){int r=battle(0);if(r<0)gameover();cool=90;}}
   }}
  if(cool>0)cool--;
  /* NPCs wander */
  if(!mapid)for(int i=0;i<4;i++){npct[i]--;if(npct[i]<=0){npct[i]=40+rndn(80);npcdir[i]=rndn(4);}
   int nx=npcpx[i]+(npcdir[i]==3?1:npcdir[i]==2?-1:0),ny=npcpy[i]+(npcdir[i]==1?1:npcdir[i]==0?-1:0);
   char tl=tileat((nx+8)/16,(ny+14)/16);
   if(!solid(tl)&&tl!='E'){int ddx=nx-ppx,ddy=ny-ppy;if(ddx>14||ddx<-14||ddy>14||ddy<-14){npcpx[i]=nx;npcpy[i]=ny;}}}
  draw_world(t);flip();
  if(HIT(K_START)){ /* pantalla de equipo: A usa Pocion, R usa Eter en la heroina elegida */
   int cur=0;char note[28];note[0]=0;int nt=0;
   while(1){poll();for(int y=0;y<160;y++)rect(0,y,240,1,RGB(6,8,20));
    ctext(3,"EQUIPO",RGB(31,28,12));
    if(HIT(K_U)||HIT(K_D))cur^=2;if(HIT(K_L)||HIT(K_R))cur^=1;
    for(int i=0;i<4;i++){int cx=4+(i%2)*118,cy=14+(i/2)*58;
     if(i==cur)frame(cx-2,cy,116,58,RGB(31,28,8));
     portrait(cx+2,cy+6,i);
     text(cx+50,cy+4,H[i].name,RGB(31,31,31));
     char b[24];b[0]=0;scat(b,"Nv ");ncat(b,H[i].lv);text(cx+50,cy+14,b,RGB(31,28,12));
     b[0]=0;scat(b,"HP ");ncat(b,H[i].hp);scat(b,"/");ncat(b,H[i].mhp);text(cx+50,cy+24,b,RGB(20,31,20));
     bar(cx+50,cy+33,62,H[i].hp,H[i].mhp,RGB(10,26,10));
     b[0]=0;scat(b,"MP ");ncat(b,H[i].mp);scat(b,"/");ncat(b,H[i].mmp);text(cx+50,cy+40,b,RGB(14,22,31));
     bar(cx+50,cy+49,62,H[i].mp,H[i].mmp,RGB(10,18,30));}
    {char b[40];b[0]=0;scat(b,"Pociones ");ncat(b,potions);scat(b,"  Eteres ");ncat(b,ethers);scat(b,"  Oro ");ncat(b,gold);
     ctext(131,b,RGB(31,31,24));}
    ctext(141,bossdone?"Mision completa!":"Mision: el Guardian",RGB(28,28,20));
    if(nt>0){nt--;ctext(151,note,RGB(20,31,20));}else ctext(151,"A Pocion  R Eter  B Salir",RGB(24,24,28));
    flip();
    if(HIT(K_A)){if(potions<=0){note[0]=0;scat(note,"Sin pociones");nt=60;}
     else if(H[cur].hp>=H[cur].mhp){note[0]=0;scat(note,"Ya tiene el HP lleno");nt=60;}
     else{potions--;H[cur].hp+=45;if(H[cur].hp>H[cur].mhp)H[cur].hp=H[cur].mhp;beep(1568,7);note[0]=0;scat(note,H[cur].name);scat(note," +45 HP");nt=60;}}
    if(HIT(K_RT)){if(ethers<=0){note[0]=0;scat(note,"Sin eteres");nt=60;}
     else if(H[cur].mp>=H[cur].mmp){note[0]=0;scat(note,"Ya tiene el MP lleno");nt=60;}
     else{ethers--;H[cur].mp+=20;if(H[cur].mp>H[cur].mmp)H[cur].mp=H[cur].mmp;beep(1976,7);note[0]=0;scat(note,H[cur].name);scat(note," +20 MP");nt=60;}}
    if(HIT(K_B)||HIT(K_START))break;}}
  if(HIT(K_A)){
   int tx=(ppx+8)/16,ty=(ppy+14)/16;
   int fx=tx+(face==3?1:face==2?-1:0),fy=ty+(face==1?1:face==0?-1:0);
   char tl=tileat(fx,fy);
   if(!mapid&&tl=='D')shop_menu(1);
   else if(!mapid&&tl=='S')shop_menu(0);
   else if(mapid==1&&tl=='X'){fade(1);mapid=2;ppx=14*16;ppy=17*16;face=0;musicmode=3;fade(0);
    msg("Cueva del Cristal","Mision: busca al Guardian");}
   else if(mapid==2&&tl=='K'){if(chestdone)msg("Cofre vacio.","");else{chestdone=1;potions+=2;gold+=120;if(gold>9999)gold=9999;beep(1568,9);
     msg("Cofre: 2 pociones y 120G!","");save();}}
   else if(mapid==2&&tl=='B'){if(bossdone)msg("El cristal brilla en paz.","Capitulo completado!");
    else{msg("Guardian del Cristal:","Quien despierta mi sueno?!");int r=battle(1);
     if(r==1){bossdone=1;save();ending();}else if(r<0)gameover();}}
   else if(!mapid){for(int i=0;i<4;i++){int ddx=npcpx[i]-ppx,ddy=npcpy[i]-ppy;
     if(ddx<22&&ddx>-22&&ddy<22&&ddy>-22){draw_world(t);portrait(8,66,NPCS[i].who);box(56,116,176,40);
      text_wrap(64,122,20,bossdone?NPC_DONE[i]:NPCS[i].line,RGB(31,31,31));flip();waitkey();break;}}}}
 }
}
static void title(void){
 int sel=0,t=0;int has=SRAM[0]=='C'&&SRAM[1]=='C';
 while(1){poll();t++;
  for(int y=0;y<160;y++)rect(0,y,240,1,RGB(5+y/16,6+y/14,24-y/12));
  for(int i=0;i<60;i++)px((i*41+t/7)%240,(i*23)%90,RGB(31,31,28));
  circ(204,30,15,RGB(30,28,22));circ(198,27,13,RGB(10,12,26));
  /* floating island pseudo-3D parallax */
  int bob=(t>>4)&3;
  ellip(120,86+bob,74,14,RGB(8,20,10));tri(66,86+bob,108,40,RGB(14,10,8));tri(84,86+bob,72,30,RGB(18,13,9));
  for(int i=0;i<7;i++){int cx=62+i*18;tri(cx,58+bob-(i%3)*6,12,26,RGB(10,24,30));px(cx+6,60+bob-(i%3)*6,RGB(31,31,31));}
  rect(0,140,240,20,RGB(6,12,20));for(int i=0;i<8;i++)line(i*34-(t%34),140,i*34-(t%34)+16,160,RGB(10,18,28));
  text2(28,12,"CRISTALES",RGB(31,28,12),2);text2(52,30,"DEL CIELO",RGB(18,28,31),2);
  ctext(50,"GBA v1.2.0 - Capitulo 1",RGB(31,31,31));
  for(int i=0;i<4;i++)girl(56+i*36,96,i,1,t+i*6);
  if(HIT(K_U)||HIT(K_D))sel=sel?0:1;
  box(72,128,96,28);text(88,133,"Nueva partida",sel==0?RGB(31,28,8):RGB(31,31,31));
  text(88,144,"Continuar",has?(sel==1?RGB(31,28,8):RGB(31,31,31)):RGB(14,14,14));
  text(80,133+sel*11,">",RGB(31,28,8));
  flip();
  if(HIT(K_A)||HIT(K_START)){if(sel==1&&has){load();}else{newgame();
    for(int y=0;y<160;y++)rect(0,y,240,1,RGB(4,6,16));
    portrait(8,20,0);box(56,20,176,52);text_wrap(64,28,20,"Aria: El cristal se apaga... Vamos a la cueva, al norte del campo.",RGB(31,31,31));
    ctext(140,"Camina: cruceta  Hablar: A",RGB(28,28,28));flip();waitkey();}
   musicmode=0;fade(0);return;}}
}
int main(void){
 REG_DISPCNT=0x0403;*(volatile u16*)0x04000204=0x4317; /* WAITCNT: ROM 3/1 + prefetch */ snd_init();musicmode=2;
 newgame();title();explore();
 return 0;}
