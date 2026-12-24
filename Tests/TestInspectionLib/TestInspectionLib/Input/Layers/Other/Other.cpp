#include "Other/Other.h"


bool IsOtherSlot(int iSlot)
{
	return (iSlot >= giFirst) && (iSlot < giSlots);
}


int CountOtherPort(int iPort)
{
	if ((iPort != giFirst) && (iPort != giSlots + 1))
	{
		return 1;
	}
	return 0;
}

