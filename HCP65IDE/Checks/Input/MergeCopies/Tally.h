//The Merge Duplicates checks' input: functions whose bodies are the same, each pair for its own reason.  Main.cpp prints
//what they give, so that what is merged can be built and compared.
#ifndef __TALLY_H__
#define __TALLY_H__


//Sum and Total are one but for their parameters' order; Total is called with fewer arguments too.
int	Sum(int* aiValues, int iCount);
int	Total(int iNumber, int* aiData);
int	SumShorts(short* asValues, int iCount);

//Another literal.
int	Doubled(int* aiValues, int iCount);
int	Tripled(int* aiValues, int iCount);


class CTally
{
protected:
	int	miLevel;
	int	miHigh;

public:
	void			Set(int iLevel, int iHigh);
	int				Highest(int iFloor) const;
	int				Peak(int iLowest) const;
	int				PeakTwice(void) const;
	int				Clamped(int iMost, int iLeast);
	int				Limited(int iLowest, int iBiggest = 9);
	virtual int		Spread(int iScale);
	int				Width(int iTimes);
};


class CWideTally : public CTally
{
public:
	int		Spread(int iScale) override;
	int		Reach(int iLowest) const;
};


//Its miLevel and miHigh are its own.
class CGauge
{
public:
	int	miLevel;
	int	miHigh;

	int	Highest(int iFloor) const;
};


//Scales.h's functions' (Weigh.cpp).
void	PrintScales(void);


#endif // __TALLY_H__

