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


void CLeaf::Count(void)
{
	CImage*		pcImage;
	Ptr<CBase>	pBase;

	pcImage = (CImage*)mcCel.mpcImage;
	pcImage->miWidth = sizeof(CMap) + CHelper::Help();
	mcCel.mpcImage->miWidth = 0;
	pBase.mpObject = 0;
}
