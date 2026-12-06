#ifndef __LIMITS_H__
#define __LIMITS_H__


#define MAX_ITEMS	16	//The most a list holds.
#define HALF_ITEMS	(MAX_ITEMS / 2)
#define USE_CHECKS
#if defined(USE_CHECKS)
#define LIST_SIZE	MAX_ITEMS
#else
#define LIST_SIZE	4
#endif

//Nothing uses it: its #define is two lines.
#define UNUSED_PAIR(a, b)	\
	((a) + (b))


int Count(void);


#endif // __LIMITS_H__
