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


#endif // __SELF_H__

