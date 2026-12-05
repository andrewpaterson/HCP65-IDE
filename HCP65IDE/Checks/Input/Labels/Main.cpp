#include <stddef.h>
#include "Point.h"


int OffsetOfTop(void)
{
	return (int)offsetof(SPoint, iTop);
}


int Find(int* pai, int iCount)
{
	int	i;

	for (i = 0; i < iCount; i++)
	{
		if (pai[i] == 0)
		{
			goto found;
		}
		if (pai[i] < 0)
		{
			goto missing;
		}
	}
missing:
	return -1;
found:
	return i;
}


int Scan(int* pai)
{
	if (pai[0] == 0)
	{
		goto found;
	}
	return 0;
found:
	return 1;
}


int main(void)
{
	SPoint	sPoint;
	int		ai[2];

	sPoint.iTop = 1;
	ai[0] = 1;
	ai[1] = 0;
	return sPoint.iTop + OffsetOfTop() + Find(ai, 2) + Scan(ai);
}
