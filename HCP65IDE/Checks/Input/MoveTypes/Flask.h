#ifndef __FLASK_H__
#define __FLASK_H__


class CFlask
{
protected:
	int		miNeck;

public:
	//What a flask is made of.
	enum EMade
	{
		EM_Glass,
		EM_Clay,
	};

	struct SStain
	{
		int		iColour;
		int		iDepth;
	};

	class CLid
	{
	public:
		int		Turn(void);
	};

	int		Pour(void);
	int		Neck(void) { return miNeck; }

	template<class T>
	using TShelf = T*;
};


int	Weigh(int iMade);


#endif // __FLASK_H__
