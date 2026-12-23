#ifndef __SELF_H__
#define __SELF_H__


//Gives itself to a function.
class CSelf
{
public:
	int		miWeight;

	int		Weigh(int iBy);
	int		Heft(void);

	static int	Grams(int iBy);
	static int	Doubled(int iBy);
};


//Points to one, and its & is what it points to, as its -> is.
class CSelfPointer
{
public:
	CSelf*	mpcSelf;

	CSelf*	operator -> (void);
	CSelf*	operator & (void);
};


//Points to one, and its & is where the pointer is kept.
class CSelfKeeper
{
public:
	CSelf*	mpcSelf;

	CSelf*	operator -> (void);
	CSelf**	operator & (void);
};


int WeighSelf(CSelf* pcSelf, int iBy);


//Gives and changes what is of a type of its own.
class CTin
{
private:
	enum ESeal
	{
		SEAL_Open,
		SEAL_Shut,
	};

public:
	enum EGrade
	{
		GRADE_Low,
		GRADE_High,
	};

	int		miHeld;
	ESeal	meSeal;

	EGrade	Grade(void)
	{
		miHeld++;
		return (miHeld > 3) ? GRADE_High : GRADE_Low;
	}

	int		Raised(EGrade eGrade)
	{
		if (miHeld > 3)
		{
			eGrade = GRADE_High;
		}
		return (int)eGrade + miHeld;
	}

	ESeal	Sealed(void)
	{
		miHeld++;
		return meSeal;
	}

	int		Both(void);
};


//What it gives is of its template's kind, or of a type of its own.
template<class M>
class CCrate
{
public:
	struct SLid
	{
		int		iWide;
	};

	M		mtItem;
	SLid	msLid;
	int		miUsed;

	M		Take(void)
	{
		miUsed++;
		return mtItem;
	}

	SLid	Lid(void)
	{
		miUsed++;
		return msLid;
	}

	static SLid	Spare(void)
	{
		SLid	sLid;

		sLid.iWide = 1;
		return sLid;
	}
};


int TinGrade(CTin* pcTin);
int TinRaised(CTin* pcTin);
int TinSealed(CTin* pcTin);
int CrateTake(CCrate<long>* pcCrate);
int CrateLid(CCrate<long>* pcCrate);
int CrateSpare(void);


#endif // __SELF_H__

