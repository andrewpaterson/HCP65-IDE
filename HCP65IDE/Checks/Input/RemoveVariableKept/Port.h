#ifndef __PORT_H__
#define __PORT_H__


class CGuard
{
public:
	CGuard(void);
	~CGuard(void);
};


template<class T>
class CKeeper
{
public:
	T*	mpcT;

	~CKeeper(void) { mpcT = 0; }
};


union UBits
{
	float	fValue;
	int		iBits;
};


struct SPort
{
	volatile int	iControl;
	int				iStatus;
	CGuard			cGuard;
	CGuard*			pcGuard;
	CKeeper<UBits>	cKeeper;
};


//Given its values in order.
struct SRow
{
	int		iFirst;
	int		iMiddle;
	int		iLast;
};


//Given only zeros.
struct SZero
{
	int		iFirst;
	int		iKept;
};


//Only a pointer's size is taken.
struct SPlain
{
	int		iKept;
	int		iGone;
};


//Its size is taken, and nothing names iNever.
struct SSized
{
	int		iKept;
	int		iNever;
};


//Nothing names it but a sizeof in a comment: sizeof(SUnused).
struct SUnused
{
	int		iOnly;
};


class CPort
{
public:
	int		miSize;
	int		miFlag;
	int		miLoop;
	int		miLine;

	int		First(void);
	int		Second(void);
	void	Tick(bool bFlag);
	int		Run(int* piOut, float fValue, SPort* psPort);
	int		Sizes(SPlain* psPlain, SSized* psSized);
};


#endif // __PORT_H__

