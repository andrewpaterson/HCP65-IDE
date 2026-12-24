#include "Low/Low.h"
#include "High/High.h"


bool IsHighPort(int iPort)
{
	return (iPort != giFirst) && (iPort != giSlots + 1);
}


bool IsHighSlot(int iSlot)
{
	return (iSlot >= giFirst) && (iSlot < giSlots);
}


int CountSlot(int iSlot)
{
	if ((iSlot >= giFirst) && (iSlot < giSlots))
	{
		return 1;
	}
	return 0;
}

