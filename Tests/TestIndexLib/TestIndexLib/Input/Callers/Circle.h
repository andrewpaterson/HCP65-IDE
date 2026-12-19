#ifndef __CIRCLE_H__
#define __CIRCLE_H__
#include "Callers.h"


//A square that grows round.
class CCircle : public CSquare
{
protected:
	int		miRadius;

public:
	int		Area(void) override;
	void	Grow(void);
};


#endif // __CIRCLE_H__
