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


class CHelper
{
public:
	static int	Help(void);
};


class CRoot
{
public:
	virtual void	Free(void);
	virtual void	Kill(int i);
	void			Plain(void);
};


class CMiddle : public CRoot
{
public:
	virtual void	Free(void);
	virtual bool	Show(void);
};


class CLeaf : public CMiddle
{
public:
	CCel	mcCel;

	void	Free(void) override;
	bool	Show(void) override;
	void	Kill(char c);
	void	Plain(void);
	void	Count(void);
	int		Inline(void) { return sizeof(CBase); }
};


#endif // __MAP_H__
