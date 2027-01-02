#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "gekko/dol.h"
#include "gekko/elf.h"
#include "gekko/hardware_reg.h"
#include "gekko/interpreter.h"
#include "gekko/interpreter_reg.h"
#include "gekko/memory.h"
#include "gekko/opcode.h"
#include "global/type.h"
#include "global/endian.h"
#include "global/liybmp.h"
#include "graphics/xfb.h"

#ifdef SHITCUBE_SDL
#include <SDL2/SDL.h>
#endif

FILE * inrom;

int main(int argc, char ** argv) {
	u64 numblanks = 0;
	u32 opcode, swopcode;
	FILE * ramdump;

	if(argc != 2) {
		printf("Usage:\n%s input.dol\nor\n%s input.elf\n", argv[0], argv[0]);
		return -1;
	}

	int iself = 2;
	{
		int numchars = 0;
		char lastchar = 0, newchar = 0;
		while(1) {
			newchar = argv[1][numchars];
			if(newchar == '\0') break;
			numchars++;
			lastchar = newchar;
		}
		if(lastchar == 'F' || lastchar == 'f') iself = 1;
		if(lastchar == 'L' || lastchar == 'l') iself = 0;
	}
	if(iself == 2) {
		printf("I don't know what this file is!\n");
		return -2;
	}
	
	inrom = fopen(argv[1], "rb");
	if(!inrom) {
		printf("I can't open that!\n");
		return -1;
	}
	
	printf("huzzah\n");
	
	xfb_init();
	memory_setupArenas(SYSTEM_GAMECUBE);
	interpreter_setup();
	hardwarereg_setup();

	if(iself) elf_loadFromFile(inrom);
	else dol_loadFromFile(inrom);
	fclose(inrom);

	/* Start setup window now that We are READY to STARTTT */

	#ifdef SHITCUBE_SDL
	SDL_Surface * windowSurface = NULL;
	SDL_Window * window = NULL;
	if(SDL_Init(SDL_INIT_VIDEO) < 0) {
		printf("I couldn't init SDL... %s\n", SDL_GetError());
		return -3;
	}
	window = SDL_CreateWindow("SHIT CUBE", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 640, 480, SDL_WINDOW_SHOWN);
	if(!window) {
		printf("I couldn't create SDL window... %s\n", SDL_GetError());
		return -3;
	}
	windowSurface = SDL_GetWindowSurface(window);
	SDL_Event event;
	int exitrequest = 0;
	#endif

	struct timeval lastblank, thisblank, postconv, startcycle;
	gettimeofday(&startcycle, NULL);
	thisblank = startcycle;

	int statsupdate = 0;

	printf("Time to start cycling .. \n");
	while(1) {
		#ifndef SHITCUBE_SDL
			if(cycles > 486000000/30) break;
		#endif

		//Blanking interval in cycles
		//Gc ntsc  (1001/60000) * 486000000 = 8108100
		//Gc pal   (1/50)       * 486000000 = 9720000
		//Wii ntsc (1001/60000) * 729000000 = 12162150
		//Wii pal  (1/50)       * 729000000 = 14580000
		if(cycles > (8108100 * numblanks)) { //Time for blank
			printf("Blank\n");
			numblanks++;
			if((msr >> 15) & 1) { //exception enable bit 
				u32 interruptmask = memory_read32(0xcc003004);
				u32 interruptcause = memory_read32(0xcc003000);
				interruptcause |= 0x00000100 & interruptmask;
				memory_write32(0xcc003000, interruptcause);

				memory_write32(0xcc002030, 0x110701AE);
				memory_write32(0xcc002034, 0x00010001);
				memory_write32(0xcc002038, 0x00010001);
				memory_write32(0xcc002040, 0x00010001);

				if(interruptcause & 0x00000100) {
					srr[0] = nia;
					srr[1] = msr;
					nia = 0x80000500;
				}
			}

			lastblank = thisblank;
			gettimeofday(&thisblank, NULL);

			xfb_conv();

			gettimeofday(&postconv, NULL);

			double convtimems = (postconv.tv_sec - thisblank.tv_sec) +
			                   ((postconv.tv_usec - thisblank.tv_usec) * 0.000001);
			convtimems *= 1000;

			//double elapsedsec = (thisblank.tv_sec - startcycle.tv_sec) +
			//                   ((thisblank.tv_usec - startcycle.tv_usec) * 0.000001);

			double blanktimems = (thisblank.tv_sec - lastblank.tv_sec) +
			                    ((thisblank.tv_usec - lastblank.tv_usec) * 0.000001);
			blanktimems *= 1000;
			if(blanktimems < 16.83333f) {
				nanosleep(&((struct timespec){0, (16.83333f - (blanktimems + convtimems))*1000000}), NULL);
				gettimeofday(&thisblank, NULL);
				blanktimems = (thisblank.tv_sec - lastblank.tv_sec) +
				             ((thisblank.tv_usec - lastblank.tv_usec) * 0.000001);
				blanktimems *= 1000;
			}

			//char framedumpname[100];
			//snprintf(framedumpname, 100, "%llu.bmp", numblanks);
			//liybmp_save(framedumpname, 640, 480, xfbConv);

			#ifdef SHITCUBE_SDL
			char titlebuf[100];
			if(statsupdate == 50) {
				snprintf(titlebuf, 100, "SHIT CUBE - %03.1f%% %07.3f ms %03.3fms", 100.0f*(16.68333333f/blanktimems), blanktimems, convtimems);
				SDL_SetWindowTitle(window, titlebuf);
				statsupdate = 0;
			}
			statsupdate++;
		
			while(SDL_PollEvent(&event) != 0) {
				if(event.type == SDL_QUIT) exitrequest = 1;
				if(event.type == SDL_WINDOWEVENT) if(event.window.event == SDL_WINDOWEVENT_CLOSE) exitrequest = 1;
			}
			if(exitrequest) break;
			//printf("%s\n", SDL_GetError());
			windowSurface = SDL_GetWindowSurface(window);
			if(!windowSurface) {
				printf("I couldn't aquire SDL window surface... %s\n", SDL_GetError());
				return -3;
			}
			//SDL_FillRect(windowSurface, NULL, SDL_MapRGB(windowSurface->format, 0, 0, 0));
			for(int i = 0; i < (640*480); i++) {
				int i3 = i * 3;
				int i4 = i * 4; //i've only ever witnessed these two pixel formats
				#ifdef LE
				((u8 *)(windowSurface->pixels))[i4  ] = ((u8 *)xfbConv)[i3+2];
				((u8 *)(windowSurface->pixels))[i4+1] = ((u8 *)xfbConv)[i3+1];
				((u8 *)(windowSurface->pixels))[i4+2] = ((u8 *)xfbConv)[i3  ];
				((u8 *)(windowSurface->pixels))[i4+3] = 255;
				#endif
				#ifdef BE
				((u8 *)(windowSurface->pixels))[i4  ] = 255;
				((u8 *)(windowSurface->pixels))[i4+1] = ((u8 *)xfbConv)[i3  ];
				((u8 *)(windowSurface->pixels))[i4+2] = ((u8 *)xfbConv)[i3+1];
				((u8 *)(windowSurface->pixels))[i4+3] = ((u8 *)xfbConv)[i3+2];
				#endif
			}
			SDL_UpdateWindowSurface(window);
			#endif
		}

		tb = ~(u64)0 - cycles;
		tbl = tb & 0xFFFFFFFF;
		tbu = (tb >> 32) & 0xFFFFFFFF;

		opcode = memory_usread32(nia);
		pc = nia;
		nia = pc + 4;
		swopcode = swaponle_u32(opcode);
		#ifdef INTERPRETER_PRINT
		printf("%08x, %08x ", pc, swopcode);
		#endif
		if(swopcode == 0x48000000) cycles += (8108100 * numblanks) - cycles;
		opcode_execute(opcode, swopcode);
		#ifdef INTERPRETER_PRINT
		//putchar('\n');
		//for(int i = 0; i < 32; i++) printf("r%d %x, ", i, gpr[i]);
		putchar('\n');
		#endif
	}
	printf("I'm done cycling!!\n\n");

	ramdump = fopen("out.raw", "wb");
	fwrite(mem_arenaA, 24*1024, 1024, ramdump);
	fclose(ramdump);
	#ifndef SHITCUBE_SDL
		xfb_conv();
		liybmp_save("xfb.bmp", 640, 480, xfbConv);
	#endif

	/* hardwarereg_printall(); */

	memory_freeArenas();
	interpreter_free();
	hardwarereg_free();
	xfb_deinit();

	#ifdef SHITCUBE_SDL
	SDL_DestroyWindow(window);
	SDL_Quit();
	#endif
	return 0;
}
