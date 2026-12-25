/* retro-trainer's frame group: the core's own threads that a frame waits for, in the workgroup of
   the thread that runs the emulation. Apple's systems alone.

   iOS picks a thread's core by the workgroup it is in, so a helper thread left out of the
   frontend's stays on a slow core while the emulation waits for it. The exported
   `rt_frame_group(group)` (src/burner/libretro/libretro.cpp) has each such thread leave the group
   it is in and join `group`, an os_workgroup_t, or none for NULL. They have done so when it
   returns: how many are now in `group`, or minus the errno of what refused, and then in none.

   It is called on the thread that runs the emulation, outside retro_run; an interval of the group's may
   be under way. It is for the threads there
   are now: a game loaded later has new ones, in no group. A thread keeps the group until it leaves,
   and leaves before it ends, so a game may be unloaded with its threads in one.

   The threads: the CV1000's drawing thread (devices/epic12.cpp, devices/thready.h). */
#ifndef RT_FRAME_GROUP_H
#define RT_FRAME_GROUP_H

#ifdef __APPLE__
int epic12_frame_group(void *group);
#endif

#endif
