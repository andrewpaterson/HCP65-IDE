#include "Top.h"


int UseTop(STop* psTop)
{
	psTop->iCount = MidCount();
	return psTop->iCount;
}
