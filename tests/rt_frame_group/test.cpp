// The CV1000's drawing thread and the workgroup it is told to join (src/burn/devices/thready.h,
// src/burn/rt_frame_group.h), with a list that draws nothing much: test.sh.
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <atomic>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef int INT32;
typedef unsigned char UINT8;
#define _T(x) x
#define bprintf(...)
#define SCAN_VAR(x)
#if __has_feature(thread_sanitizer)
// The sanitizer doesn't know Apple's named semaphores: told what a post hands to the wait it ends.
#include <sanitizer/tsan_interface.h>
#include <semaphore.h>
static int told_post(sem_t *s) { __tsan_release(s); return sem_post(s); }
static int told_wait(sem_t *s) { int r = sem_wait(s); __tsan_acquire(s); return r; }
#define sem_post told_post
#define sem_wait told_wait
#endif
#include "devices/thready.h"

static int fails;
#define CHECK(what, ok) \
	do { if (!(ok)) { printf("FAIL %s (line %d)\n", what, __LINE__); fails++; } } while (0)

static os_workgroup_interval_t other;
static std::atomic<int> drawn, in_a_group;
static bool asks;
static int unguarded; // each side's work: the semaphores alone keep it to one thread at a time

// A thread in a group is refused another: that is how it is seen from outside to be in one.
static void draw()
{
	unguarded++;
	drawn++;
	if (!asks) return;
	os_workgroup_join_token_s token;
	int refused = os_workgroup_join(other, &token);
	in_a_group = refused == EALREADY;
	if (!refused) os_workgroup_leave(other, &token);
}

static bool drew_in_a_group()
{
	thready.notify();
	thready.notify_wait();
	return in_a_group;
}

int main()
{
	auto group = [] { return AudioWorkIntervalCreate("test", OS_CLOCK_MACH_ABSOLUTE_TIME, NULL); };
	other = group();
	os_workgroup_interval_t a = group(), b = group();
	CHECK("no thread yet", thready.set_group(a) == 0 && thready.joined == NULL);

	thready.init(draw);
	asks = true;
	CHECK("a thread", thready.thready_ok);
	CHECK("as before until told", !drew_in_a_group());
	CHECK("joins", thready.set_group(a) == 0 && drew_in_a_group());
	CHECK("and is in it", thready.joined == a);
	CHECK("changes groups", thready.set_group(b) == 0 && drew_in_a_group());
	CHECK("leaves", thready.set_group(NULL) == 0 && !drew_in_a_group());
	CHECK("and is in none", thready.joined == NULL);
	os_workgroup_cancel(b);
	CHECK("a refusal is told, and is in none", thready.set_group(b) == EINVAL && !drew_in_a_group());

	// Told at once after a list was handed over, over and over: no list is lost or drawn twice, and none
	// while the thread changes groups.
	asks = false;
	int from = drawn, lists = 0;
	for (int k = 0; k < 20000; k++) {
		if (k % 3) { thready.notify(); lists++; }
		if (k % 5 == 0) CHECK("told while drawing", thready.set_group(k % 2 ? a : NULL) == 0);
		thready.notify_wait();
		unguarded++;
	}
	CHECK("every list once", drawn - from == lists);

	// As on the phone: the emulation in the interval too, which it starts and finishes around a frame, and
	// the thread told just before the emulation runs, the interval under way. The first lists of a game are drawn by the emulation itself.
	os_workgroup_join_token_s token;
	CHECK("the emulation joins", os_workgroup_join(a, &token) == 0);
	thready.startup_frame = 100;
	from = drawn;
	for (int k = 0; k < 3000; k++) {
		uint64_t now = mach_absolute_time();
		CHECK("a frame starts", os_workgroup_interval_start(a, now, now + 100000, NULL) == 0);
		if (k % 500 == 0) CHECK("told in a frame", thready.set_group(k % 1000 ? NULL : a) == 0);
		thready.notify();
		thready.notify_wait();
		CHECK("a frame ends", os_workgroup_interval_finish(a, NULL) == 0);
	}
	CHECK("a list a frame", drawn - from == 3000);
	CHECK("leaves first", thready.set_group(NULL) == 0);
	os_workgroup_leave(a, &token);

	// It ends while joined, the frontend's own hold on the group given up already.
	for (int k = 0; k < 200; k++) {
		os_workgroup_interval_t mine = group();
		CHECK("joins", thready.set_group(mine) == 0);
		os_release(mine);
		if (k % 2) thready.notify(); // unloaded with a list being drawn
		thready.exit();
		CHECK("none after its end", thready.joined == NULL);
		thready.init(draw);
	}
	asks = true;
	CHECK("a new thread is in none", !drew_in_a_group());
	thready.exit();
	printf(fails ? "" : "the drawing thread: all as told\n");
	return fails != 0;
}
