//The checks' input for merging runs of statements: six or more written again in one file, in a class's other file, and
//in another class.  Main.cpp prints what they give.
#ifndef __MIXER_H__
#define __MIXER_H__


class CMixer
{
protected:
	int	miLow;
	int	miHigh;

public:
	void	Set(int iLow, int iHigh);
	int		Blend(int iFirst, int iSecond);
	int		Fold(int iOne, int iTwo);
	int		Later(int iLeft, int iRight);
};


class CShaker
{
protected:
	int	miLow;
	int	miHigh;

public:
	void	Set(int iLow, int iHigh);
	int		Shake(int iFirst, int iSecond);
};


int	Stretch(int iBase, int iTimes);
int	Squeeze(int iFrom, int iBy);


#endif // __MIXER_H__

