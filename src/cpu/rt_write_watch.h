/* retro-trainer's write-watch: the instruction that wrote a watched byte of main RAM.

   A frontend calls the exported `rt_write_watch` (src/burner/libretro/libretro.cpp) with a range
   of the bytes `retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)` hands out, and a callback; every
   write a 68000 makes to one of those bytes then calls it once per byte, after the write, with
   the byte's host address, its new value and the address of the instruction that wrote it (the
   68000's PPC). Only the 68000's writes through its memory map are seen (SekWriteByte/Word/Long
   included): no other CPU of FBNeo calls it. With no watch set (the default, and
   `rt_write_watch(NULL, 0, NULL, NULL)`), every write site costs one test of `rt_ww.cb`, and
   nothing the machine does changes. */
#ifndef RT_WRITE_WATCH_H
#define RT_WRITE_WATCH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*rt_write_watch_cb)(void *user, const uint8_t *byte, uint8_t value, uint32_t pc,
                                  uint32_t flags);

struct rt_write_watch_state
{
	uintptr_t lo, hi; /* [lo, hi) */
	rt_write_watch_cb cb;
	void *user;
};

extern struct rt_write_watch_state rt_ww;

#ifdef __cplusplus
}
#endif

#endif
