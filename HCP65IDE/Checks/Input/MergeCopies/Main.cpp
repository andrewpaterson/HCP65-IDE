#include <stdio.h>
#include "Tally.h"


int FarSum(int* aiValues, int iCount);
int FarMixed(int iFirst);


static int NearMixed(int iLeft, int iRight)
{
	int	iMixed;

	iMixed = iLeft ^ (iRight << 1);
	return iMixed + iLeft;
}


int main(void)
{
	int			aiValues[4];
	short		asValues[2];
	int			iCount;
	CTally		cTally;
	CTally*		pcTally;
	CWideTally	cWide;
	CGauge		cGauge;

	aiValues[0] = 1;
	aiValues[1] = 2;
	aiValues[2] = 3;
	aiValues[3] = 4;
	asValues[0] = 5;
	asValues[1] = 6;
	iCount = 2;
	printf("%d %d %d\n", Sum(aiValues, 4), Total(iCount++, aiValues), Total(3, &aiValues[1]));
	printf("%d %d %d\n", FarSum(aiValues, iCount), FarMixed(iCount), NearMixed(4, 5));
	printf("%d %d %d\n", Sum(aiValues, 1), Sum(aiValues, 2), SumShorts(asValues, 2));

	cTally.Set(5, 7);
	cWide.Set(6, 8);
	pcTally = &cWide;
	printf("%d %d %d %d\n", cTally.Peak(3), pcTally->Peak(9), cTally.PeakTwice(), cWide.Reach(2));
	printf("%d %d %d\n", cTally.Highest(1), cTally.Highest(2), cTally.Highest(8));
	printf("%d %d %d\n", cTally.Clamped(4, 1), cTally.Limited(2), pcTally->Limited(1, 3));
	printf("%d %d %d\n", cTally.Clamped(9, 2), cTally.Clamped(3, 2), pcTally->Clamped(5, 5));
	printf("%d %d\n", pcTally->Spread(2), pcTally->Width(3));
	cGauge.miLevel = 1;
	cGauge.miHigh = 2;
	printf("%d %d\n", cGauge.Highest(0), Doubled(aiValues, 2) + Tripled(aiValues, 2));
	PrintScales();
	return 0;
}

