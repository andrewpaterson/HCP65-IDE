#ifndef __SPRITES_H__
#define __SPRITES_H__
#include "Base/Base.h"
#include "Pixels.h"


class CImage : public CObject
{
public:
	CPixels*	mpcPixels;
	CFrame		mcFrame;

	void	Kill(void) override;
};


class CPalette
{
public:
	CPixels*	mpcColours;
};


class CCel
{
public:
	CFrame*		mpcFrame;
};


class CDrawer
{
public:
	static void	Draw(int iTimes);
};


class CSprite : public CObject
{
public:
	CImage*		mpcImage;
	CPalette	mcPalette;
	CCel*		mpcCel;
	CCel*		mpcLastCel;
	CChars		mszName;
	SInt32Vec2	msPosition;
	int			miLayer;
	int			miFlags;
	int			miWidth;
	int			miHeight;
	int			miFrame;
	int			miSpeed;
	int			miAlpha;
	int			miTint;

	void	Kill(void) override;
	void	SetImage(CImage* pcImage);
	CCel*	FirstCel(CPalette* pcPalette);
	void	Paint(void);
};


class CSpriteMap
{
public:
	CSprite*					mpcSprite;
	CSprite						mcBack;
	CArrayTemplate<CSprite*>	mapcSprites;
	CArrayTemplate<CSprite>		macSprites;
};


class CStage
{
public:
	void	Add(CSprite* pcSprite);
};


#endif // __SPRITES_H__
