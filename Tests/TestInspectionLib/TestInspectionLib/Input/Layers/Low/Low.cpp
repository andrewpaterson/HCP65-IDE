#include "Low/Low.h"


int	giFirst = 1;
int	giSlots = 8;


bool IsSlot(int iSlot)
{
	return (iSlot >= giFirst) && (iSlot < giSlots);
}


int CountPort(int iPort)
{
	if ((iPort != giFirst) && (iPort != giSlots + 1))
	{
		return 1;
	}
	return 0;
}

