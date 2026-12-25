/* A trial of retro-trainer's (its PLAN RT-133), on its lane alone: the CV1000's drawing thread
   (devices/thready.h) in a workgroup of the frontend's, and what the emulation waited for it.

   A frontend calls these from the thread that runs the emulation, between frames, and they are
   answered for the game loaded. Exported by src/burner/libretro/libretro.cpp as `rt_drawing_group`
   and `rt_drawing_said`; not part of the libretro API. */
#ifndef RT_DRAWING_H
#define RT_DRAWING_H

#include <stdint.h>

struct rt_drawing_says
{
	uint64_t waited_ns; /* the emulation's waits for the thread, since the game was loaded */
	uint64_t drew_ns;   /* the thread's time drawing, from its waking to its answer */
	uint64_t lists;     /* the lists it drew */
	int32_t thread;     /* there is one; without it lists are drawn by the emulation */
	int32_t joined;     /* it is in a workgroup handed to it */
};

/* The thread leaves the workgroup it is in and joins `group` (an os_workgroup_t), or none for NULL.
   It has done so when this returns: 0, or the errno of what refused it, ENOTSUP with no thread.
   The thread keeps `group` until it leaves, and leaves before it ends. */
int32_t epic12_drawing_group(void *group);
void epic12_drawing_said(struct rt_drawing_says *says);

#endif
