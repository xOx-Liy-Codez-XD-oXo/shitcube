#ifndef XFB_H
#define XFB_H

#include "../global/type.h"

extern void * xfbConv; //rgb converted xfb

void xfb_generatelut(void);
u8 xfb_lutlookupr(int y, int cr);
u8 xfb_lutlookupb(int y, int cb);
u8 xfb_lutlookupgcb(int cb);
u8 xfb_lutlookupg(int y, signed int cr, int cb);
void xfb_conv(void);
void xfb_freelut(void);
void xfb_init(void);
void xfb_deinit(void);

#endif/* XFB */