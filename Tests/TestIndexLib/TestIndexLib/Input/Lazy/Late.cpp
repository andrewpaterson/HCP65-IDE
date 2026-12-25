#include "Late.h"
#include "Holder.h"


int Late(void)
{
	CHolder<CLate>	c;

	return c.Total() + SHAPE_SIDES(4);
}

