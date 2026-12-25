#ifndef __NAMES_H__
#define __NAMES_H__


class CLamp;


void Dim(CLamp* pcLamp, int iLevel);


#define LAMP_COUNT	4
#define Dim(x)		((x) / 2)


enum ELampState
{
	LS_Off,
	LS_On,
};


template<class M>
class CHolder
{
protected:
	M*		mpHeld;

public:
	M*		Take(void);
	void	Put(M* pHeld);
};


template<class M>
M* CHolder<M>::Take(void)
{
	return mpHeld;
}


class CLamp
{
protected:
	int		miLevel;

public:
			CLamp(void);
	void	Set(int iLevel);
	void	Set(const char* szLevel, int iLevel);
	int		Get(void) const;
	void	OnlyHere(void);
};


class CDeskLamp : public CLamp, public CHolder<CLamp>
{
public:
	int		Get(int iWhich);
};


class CTinyDeskLamp : public CDeskLamp
{
};


namespace Red { void Shine(void); class CBulb { public: void Glow(void); }; }
namespace Blue { void Shine(int iTimes); class CBulb { public: void Glow(void); }; }


#endif // __NAMES_H__
