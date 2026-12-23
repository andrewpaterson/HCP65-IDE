#include "Mixer.h"


int Stretch(int iBase, int iTimes)
{
	int	iWide;

	iWide = iBase * iTimes;
	iWide += iBase / 2;
	iWide ^= iTimes << 1;
	iWide -= iBase % 3;
	iWide *= iTimes + 1;
	iWide += iBase;
	return iWide + 100;
}


int Squeeze(int iFrom, int iBy)
{
	int	iThin;

	iFrom++;
	iThin = iFrom * iBy;
	iThin += iFrom / 2;
	iThin ^= iBy << 1;
	iThin -= iFrom % 3;
	iThin *= iBy + 1;
	iThin += iFrom;
	return iThin - 100;
}


void CMixer::Set(int iLow, int iHigh)
{
	miLow = iLow;
	miHigh = iHigh;
}


int CMixer::Blend(int iFirst, int iSecond)
{
	int	iMix;

	iMix = miLow + iFirst * iSecond;
	miHigh += iMix >> 1;
	iMix = iMix ^ miHigh;
	iMix += iFirst - miLow;
	miLow = iMix & 15;
	iMix = iMix * 3 + iSecond;
	return iMix;
}


int CMixer::Fold(int iOne, int iTwo)
{
	int	iFold;

	iFold = miLow + iOne * iTwo;
	miHigh += iFold >> 1;
	iFold = iFold ^ miHigh;
	iFold += iOne - miLow;
	miLow = iFold & 15;
	iFold = iFold * 3 + iTwo;
	return iFold * 2;
}

