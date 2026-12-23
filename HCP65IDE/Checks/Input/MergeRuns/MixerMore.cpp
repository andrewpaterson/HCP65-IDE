#include "Mixer.h"


int CMixer::Later(int iLeft, int iRight)
{
	int	iLate;

	Set(miHigh, miLow);
	iLate = miLow + iLeft * iRight;
	miHigh += iLate >> 1;
	iLate = iLate ^ miHigh;
	iLate += iLeft - miLow;
	miLow = iLate & 15;
	iLate = iLate * 3 + iRight;
	return iLate - 1;
}


void CShaker::Set(int iLow, int iHigh)
{
	miHigh = iHigh;
	miLow = iLow + 1;
}


int CShaker::Shake(int iFirst, int iSecond)
{
	int	iMix;

	iMix = miLow + iFirst * iSecond;
	miHigh += iMix >> 1;
	iMix = iMix ^ miHigh;
	iMix += iFirst - miLow;
	miLow = iMix & 15;
	iMix = iMix * 3 + iSecond;
	return iMix + 5;
}

