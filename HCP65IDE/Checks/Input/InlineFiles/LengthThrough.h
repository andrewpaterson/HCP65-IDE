#ifndef __LENGTH_THROUGH_H__
#define __LENGTH_THROUGH_H__
#include <string.h>
#include "Length.h"
#include "LengthTo.h"


//How long something is, from where.
struct SSpan
{
	int		iFrom;
	int		iLength;
};


int SpanEnd(SSpan* psSpan);
inline int LengthRooms(void) { return LengthRoom() * 2; }


#endif // __LENGTH_THROUGH_H__

