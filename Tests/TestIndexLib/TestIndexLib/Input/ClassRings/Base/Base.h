#ifndef __BASE_H__
#define __BASE_H__


class CObject
{
public:
	virtual void	Kill(void);
};


class CChars
{
public:
	char*	mszText;
};


template<class M>
class CArrayTemplate
{
public:
	M*		mpvArray;
};


struct SInt32Vec2
{
	int		x;
	int		y;
};


#endif // __BASE_H__
