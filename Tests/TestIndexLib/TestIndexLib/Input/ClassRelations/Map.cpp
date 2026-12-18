#include "Map.h"
#include "Tests/TestMap.h"


void CMap::Draw(CImage* pcImage)
{
	mpcFront = pcImage;
}


CCel* CMap::FirstCel(void)
{
	return mpCel.mpObject;
}


void CMap::Add(Ptr<CImage> pImage)
{
	mpcFront = pImage.mpObject;
}
