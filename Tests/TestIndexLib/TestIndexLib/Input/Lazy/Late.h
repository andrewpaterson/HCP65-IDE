#ifndef __LATE_H__
#define __LATE_H__
#include "Shape.h"


class CLate : public CRound
{
public:
	int		Area(void) { return Width(); }
};


#endif // __LATE_H__

