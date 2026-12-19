#ifndef SHARED_H
#define SHARED_H
#include "Inner.h"
#ifdef SHARED_WIDE
struct SShared
{
	SInner	msInner;
	long	mlWide;
};
#else
struct SShared
{
	SInner	msInner;
};
#endif
int SharedCount(SShared* psShared);
#endif
