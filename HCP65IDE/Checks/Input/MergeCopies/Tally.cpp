#include "Tally.h"


//Adds a list up.
int Sum(int* aiValues, int iCount)
{
	int	iSum;
	int	i;

	iSum = 0;
	for (i = 0; i < iCount; i++)
	{
		iSum += aiValues[i] * 2;
	}
	return iSum;
}


//Adds a list up too.
int Total(int iNumber, int* aiData)
{
	int	iTotal;
	int	j;

	iTotal = 0;
	for (j = 0; j < iNumber; j++)
	{
		iTotal += aiData[j] * 2;
	}
	return iTotal;
}


int SumShorts(short* asValues, int iCount)
{
	int	iSum;
	int	i;

	iSum = 0;
	for (i = 0; i < iCount; i++)
	{
		iSum += asValues[i] * 2;
	}
	return iSum;
}


int Doubled(int* aiValues, int iCount)
{
	aiValues[0] = iCount * 2;
	return aiValues[0] + 1;
}


int Tripled(int* aiValues, int iCount)
{
	aiValues[0] = iCount * 3;
	return aiValues[0] + 1;
}


void CTally::Set(int iLevel, int iHigh)
{
	miLevel = iLevel;
	miHigh = iHigh;
}


int CTally::Highest(int iFloor) const
{
	if (miLevel > iFloor)
	{
		return miLevel + miHigh;
	}
	return iFloor;
}


int CTally::Peak(int iLowest) const
{
	if (miLevel > iLowest)
	{
		return miLevel + miHigh;
	}
	return iLowest;
}


int CTally::PeakTwice(void) const
{
	return Peak(Peak(1)) + this->Peak(2);
}


int CTally::Clamped(int iMost, int iLeast)
{
	miHigh = (miLevel > iMost) ? iMost : miLevel;
	return (miHigh < iLeast) ? iLeast : miHigh;
}


int CTally::Limited(int iLowest, int iBiggest)
{
	miHigh = (miLevel > iBiggest) ? iBiggest : miLevel;
	return (miHigh < iLowest) ? iLowest : miHigh;
}


int CTally::Spread(int iScale)
{
	miHigh += iScale;
	return (miHigh - miLevel) * iScale;
}


int CTally::Width(int iTimes)
{
	miHigh += iTimes;
	return (miHigh - miLevel) * iTimes;
}


int CWideTally::Spread(int iScale)
{
	return CTally::Spread(iScale) + 100;
}


int CWideTally::Reach(int iLowest) const
{
	if (miLevel > iLowest)
	{
		return miLevel + miHigh;
	}
	return iLowest;
}


int CGauge::Highest(int iFloor) const
{
	if (miLevel > iFloor)
	{
		return miLevel + miHigh;
	}
	return iFloor;
}

