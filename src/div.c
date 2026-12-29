/* Division por software (el ARM7TDMI no tiene instruccion de division).
 * ABI EABI: __aeabi_uidivmod/idivmod devuelven cociente en r0 y resto en r1,
 * es decir un entero de 64 bits (r0 = bajo, r1 = alto). Devolver una struct
 * de 8 bytes usaria puntero oculto en r0 y rompia el programa segun la version
 * de clang (v1.1.0 solo funcionaba por casualidad del compilador). */
typedef unsigned int u32; typedef unsigned long long u64; typedef long long s64;
static u32 udivmod(u32 n,u32 d,u32*r){
 if(!d){*r=0;return 0;}
 if(n<d){*r=n;return 0;}
 int i=31;while(!((n>>i)&1))i--;      /* empezar en el bit mas alto de n */
 u32 q=0,rem=0;
 for(;i>=0;i--){rem=(rem<<1)|((n>>i)&1);if(rem>=d){rem-=d;q|=(1u<<i);}}
 *r=rem;return q;}
u32 __aeabi_uidiv(u32 n,u32 d){u32 r;return udivmod(n,d,&r);}
u64 __aeabi_uidivmod(u32 n,u32 d){u32 r;u32 q=udivmod(n,d,&r);return (u64)q|((u64)r<<32);}
int __aeabi_idiv(int n,int d){u32 r;int s=0;u32 un=n,ud=d;if(n<0){un=-n;s^=1;}if(d<0){ud=-d;s^=1;}
 u32 q=udivmod(un,ud,&r);return s?-(int)q:(int)q;}
s64 __aeabi_idivmod(int n,int d){u32 r;int s=0;u32 un=n,ud=d;if(n<0){un=-n;s^=1;}if(d<0){ud=-d;s^=1;}
 u32 q=udivmod(un,ud,&r);int qq=s?-(int)q:(int)q;int rr=n<0?-(int)r:(int)r;
 return (s64)(u32)qq|((s64)(u32)rr<<32);}
