typedef unsigned int u32;
static u32 udivmod(u32 n,u32 d,u32*r){if(!d){*r=0;return 0;}u32 q=0,rem=0;
 for(int i=31;i>=0;i--){rem=(rem<<1)|((n>>i)&1);if(rem>=d){rem-=d;q|=(1u<<i);}}*r=rem;return q;}
u32 __aeabi_uidiv(u32 n,u32 d){u32 r;return udivmod(n,d,&r);}
typedef struct{u32 q,r;}QR;
QR __aeabi_uidivmod(u32 n,u32 d){QR x;x.q=udivmod(n,d,&x.r);return x;}
int __aeabi_idiv(int n,int d){u32 r;int s=0;u32 un=n,ud=d;if(n<0){un=-n;s^=1;}if(d<0){ud=-d;s^=1;}
 u32 q=udivmod(un,ud,&r);return s?-(int)q:(int)q;}
typedef struct{int q,r;}IQR;
IQR __aeabi_idivmod(int n,int d){u32 r;int s=0;u32 un=n,ud=d;if(n<0){un=-n;s^=1;}if(d<0){ud=-d;s^=1;}
 u32 q=udivmod(un,ud,&r);IQR x;x.q=s?-(int)q:(int)q;x.r=n<0?-(int)r:(int)r;return x;}
