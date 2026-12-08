#ifndef __BOX_H__
#define __BOX_H__
#include "Count.h"

template<class T>
class CBox
{
public:
	T	mt;

	int	Add(void) { return CountOne(mt.Size()); }
};


#endif // __BOX_H__
