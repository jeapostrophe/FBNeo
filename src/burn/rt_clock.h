/* retro-trainer's clock: the clock an emulated machine reads, set by the frontend.

   libretro hands a core no clock, so a clock chip here reads the host's, and a replay of a game
   that reads the date plays another game on another day. A frontend calls the exported
   `rt_clock_set` (src/burner/libretro/libretro.cpp) with the wall clock the machine is to read:
   seconds since 1970-01-01 00:00:00 of its civil time, with no zone, so gmtime() of it is the
   broken-down time a game sees. It stands until the next call and does not move by itself: a chip
   that is asked the time at every read (the v3021, the MSM6242s) reads that instant each time,
   and one that takes the time once and counts on (the uPD4990A, the RTC9701) starts from it.
   retro-trainer sets one date for every run, so a recording replays on the date it was played
   on. RT_CLOCK_HOST, the value before any call, gives the host's clock back.

   BurnGetLocalTime (every clock chip that asks it: PGM's v3021, the Neo Geo's uPD4990A, CV1000's
   RTC9701, the TimeKeepers, the DS2404, the Super Kaneko Nova's MSM6242), BurnRandomInit's seed and
   Seta's MSM6242 read it. A netgame's fixed date stands over it. Not read through it: the SNES
   and GBA drivers' cartridge clocks, and the libretro port's file names. */
#ifndef RT_CLOCK_H
#define RT_CLOCK_H

#include <stdint.h>
#include <time.h>

#define RT_CLOCK_HOST INT64_MIN

#ifdef __cplusplus
extern "C" {
#endif

extern int64_t rt_clock_wall;

/* time(NULL), or the frontend's clock. */
time_t rt_clock_time(void);
/* A time rt_clock_time gave, broken down: localtime(), or gmtime() of the frontend's clock. */
struct tm *rt_clock_localtime(const time_t *t);

#ifdef __cplusplus
}
#endif

#endif
