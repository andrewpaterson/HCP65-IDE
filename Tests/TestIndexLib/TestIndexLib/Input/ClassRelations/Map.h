#ifndef __MAP_H__
#define __MAP_H__


template<class M>
class CArrayTemplate
{
public:
	M*		mpvArray;
	int		miUsed;
};


template<class M>
class Ptr
{
public:
	M*		mpObject;
};


class CImage
{
public:
	int		miWidth;
};


class CCel
{
public:
	CImage*		mpcImage;
};


typedef CArrayTemplate<CCel>	CArrayCels;


class CBase
{
public:
	int		miBase;
};


class CMap : public CBase
{
public:
	CImage					mcBack;
	CImage*					mpcFront;
	const CImage*			mpcConst;
	Ptr<CCel>				mpCel;
	CArrayCels				macCels;
	CArrayTemplate<CImage>	macImages;
	CMap*					mpcNext;

	void	Draw(CImage* pcImage);
	CCel*	FirstCel(void);
	void	Add(Ptr<CImage> pImage);
};


#endif // __MAP_H__
