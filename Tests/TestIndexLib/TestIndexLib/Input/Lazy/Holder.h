#ifndef __HOLDER_H__
#define __HOLDER_H__
#include "Shape.h"


template<class M> class CHolder
{
public:
	M*		mp;
	CRound	mcOwn;

	int		Total(void) { mcOwn.Init(3); return mp->Area() + mcOwn.Area(); }
	void	Never(void) { mcOwn.Init(SHAPE_ROUND); }
};


namespace Draw
{


struct SPoint { int x; int y; };
struct SPen { CShape* pc; int Ink(void) { return pc->Width(); } };


inline int Length(const SPoint& s) { SPen sPen; sPen.pc = 0; return s.x + sPen.Ink(); }


}


#endif // __HOLDER_H__

