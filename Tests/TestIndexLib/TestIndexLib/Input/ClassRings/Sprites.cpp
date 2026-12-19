#include "Sprites.h"
#include "Game.h"
#include "Tests/TestSprite.h"


void CImage::Kill(void)
{
}


void CSprite::Kill(void)
{
}


void CSprite::SetImage(CImage* pcImage)
{
	mpcImage = pcImage;
}


CCel* CSprite::FirstCel(CPalette* pcPalette)
{
	return mpcCel;
}


void CSprite::Paint(void)
{
	CDrawer::Draw(1);
	CDrawer::Draw(2);
}


void CStage::Add(CSprite* pcSprite)
{
}
