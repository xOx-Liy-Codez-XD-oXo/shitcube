#include <stdlib.h>
#include <stdio.h>
#include "xfb.h"
#include "../gekko/memory.h"
#include "../gekko/hardware_reg.h"
#include "../global/endian.h"

u8 * xfblutr = NULL;
u8 * xfblutb = NULL;
u8 * xfblutg = NULL;
u8 * xfblutgcb = NULL;
void * xfbConv = NULL;

void xfb_init(void) {
	xfb_generatelut();
	
	//Assume a large xfb area .. boo
	xfbConv = malloc(720*576*3);
}

void xfb_generatelut(void) {
	unsigned int i;
	float r1, g1, b1, y1, cb, cr;
	int ir1, ig1, ib1;
	if(!xfblutr) xfblutr = malloc(64*1024);
	if(!xfblutb) xfblutb = malloc(64*1024);
	if(!xfblutg) xfblutg = malloc(64*1024);
	if(!xfblutgcb) xfblutgcb = malloc(256);
	
	for(i = 0; i < 64*1024; i++) {
		y1 = i / 256;
		cr = i % 256;
		r1 = y1 + 1.371 * (cr - 128.0f);
		r1 = r1 > 255 ? 255 : r1;
		ir1 = r1 < 0 ? 0 : r1;
		xfblutr[i] = ir1;
	}

	for(i = 0; i < 64*1024; i++) {
		y1 = i / 256;
		cb = i % 256;
		b1 = y1 + 1.732 * (cb - 128.0f);
		b1 = b1 > 255 ? 255 : b1;
		ib1 = b1 < 0 ? 0 : b1;
		xfblutb[i] = ib1;
	}

	for(i = 0; i < 64*1024; i++) {
		y1 = i / 256;
		cr = i % 256;
		g1 = y1 - 0.698 * (cr - 128.0f);
		g1 = g1 > 255 ? 255 : g1;
		ig1 = g1 < 0 ? 0 : g1;
		xfblutg[i] = ig1;
	}

	for(i = 0; i < 256; i++) {
		cb = 0.336f * ((float)i - 128.0f);
		cb = cb > 255 ? 255 : cb;
		xfblutgcb[i] = cb < 0 ? 0 : cb;
	}
}

u8 xfb_lutlookupr(int y, int cr) {
	return xfblutr[(y << 8) | cr];
}

u8 xfb_lutlookupb(int y, int cb) {
	return xfblutb[(y << 8) | cb];
}

u8 xfb_lutlookupgcb(int cb) {
	return xfblutgcb[cb];
}

u8 xfb_lutlookupg(int y, signed int cr, int cb) {
	int a;
	a = xfblutg[(y << 8) | cr] - xfb_lutlookupgcb(cb);
	return a > 0 ? a : 0;
}

void xfb_conv(void) {
	int y1, y2, cb, cr;
	int ir1, ig1, ib1, ir2, ig2, ib2;
	int h, w;
	void * xfbbase;
	u32 swapaddr = swaponle_u32(viregs[7]);
	//if(swapaddr > 32 * 1280)swapaddr -= 32*1280;
	u8 page = (swapaddr & 0x10000000) >> 24;
	if(page) xfbbase = (u8 *)mem_arenaA + ((swapaddr & 0x00FFFFE0) << 5); /* page offset bit */
	else xfbbase = (u8 *)mem_arenaA + (swapaddr & 0x00FFFFE0);

	//printf("%08x\n", swaponle_u32(viregs[7]));

	//Assume 640x480 for now
	for(h = 0; h < 480; h++)
	for(w = 0; w < 320; w++) {
		int faralong = (h*320)+w;
		int ycbcrfaralong = faralong * 4;
		int rgbfaralong = faralong * 6;
		
		y1 = ((u8 *)((u8 *)xfbbase + ycbcrfaralong))[0];
		cb = ((u8 *)((u8 *)xfbbase + ycbcrfaralong))[1];
		y2 = ((u8 *)((u8 *)xfbbase + ycbcrfaralong))[2];
		cr = ((u8 *)((u8 *)xfbbase + ycbcrfaralong))[3];
		
		ir1 = xfb_lutlookupr(y1, cr);
		ig1 = xfb_lutlookupg(y1, cr, cb);
		ib1 = xfb_lutlookupb(y1, cb);
		ir2 = xfb_lutlookupr(y2, cr);
		ig2 = xfb_lutlookupg(y2, cr, cb);
		ib2 = xfb_lutlookupb(y2, cb);

		((u8 *)xfbConv + rgbfaralong)[0] = ir1;
		((u8 *)xfbConv + rgbfaralong)[1] = ig1;
		((u8 *)xfbConv + rgbfaralong)[2] = ib1;
		((u8 *)xfbConv + rgbfaralong)[3] = ir2;
		((u8 *)xfbConv + rgbfaralong)[4] = ig2;
		((u8 *)xfbConv + rgbfaralong)[5] = ib2;
	}
}

void xfb_freelut(void) {
	if(xfblutr) {free(xfblutr);xfblutr = NULL;}
	if(xfblutb) {free(xfblutb);xfblutb = NULL;}
	if(xfblutg) {free(xfblutg);xfblutg = NULL;}
	if(xfblutgcb) {free(xfblutgcb);xfblutgcb = NULL;}
}

void xfb_deinit(void) {
	xfb_freelut();
	free(xfbConv);
	xfbConv = NULL;
}