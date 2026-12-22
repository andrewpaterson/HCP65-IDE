#ifndef __RETURNS_H__
#define __RETURNS_H__


#define ReturnOnZero(x)	if ((x) == 0) { return 0; }
#define NOT_FOUND		-1


class CList
{
public:
	int		maiValues[8];
	int		miCount;

	void	Fill(int iCount);
	int		Find(int iValue);
	int*	FindPointer(int iValue);
	bool	Contains(int iValue);
	void	Limit(int iMost);
};


class CNamedList : public CList
{
public:
	int		miName;

	int		CountNamed(int iValue);
};


int		Clamp(int iValue, int iMost);
int		Grade(int iValue);
int		Nested(int iValue);
bool	IsPair(CList* pcList, int iSum);
int		CountUntil(CList* pcList, int iStop);
int		Kind(int iValue);
bool	IsUsable(int iValue);
bool	IsReady(int iValue);
int		Guarded(int iValue);
int		Conditional(int iValue);
void	Note(int iValue);
int		Next(void);
int		Late(int iValue, int iBy);
int		Doubled(int iValue);
int		Halved(int iValue);


#endif // __RETURNS_H__
