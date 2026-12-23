#include "Scales.h"


int	giUnit = 3;


int Ones(void)
{
	return giUnit * 1;
}


int Tens(void)
{
	return giUnit * 10;
}


int Score(int iHits, int iMisses)
{
	iHits = iHits * 10 + iMisses * -1;
	return iHits / 10;
}


int ScoreHard(int iShots, int iWide)
{
	iShots = iShots * 25 + iWide * -4;
	return iShots / 25;
}


int Share(int iWhole)
{
	return iWhole / 2 + iWhole * 3 - 1;
}


int ShareTwice(int iWhole)
{
	return iWhole / 4 + iWhole * 3 - 1;
}


int ShareThrice(int iWhole)
{
	return iWhole / 2 + iWhole * 5 - 1;
}


int FarShare(int iWhole)
{
	return iWhole / 2 + iWhole * 3 - 8;
}


const char* Answer(bool bYes)
{
	return bYes ? "yes" : "no";
}


const char* AnswerLoud(bool bYes)
{
	return bYes ? "YES" : "NO";
}


int Mixture(int iPart)
{
	return iPart * 2 + (iPart >> 3) - 4;
}


int MixtureToo(int iPart)
{
	return iPart * 5 + (iPart >> 1) - 7;
}


int Chosen(int iWhich)
{
	switch (iWhich)
	{
		case 2:
			return iWhich;
	}
	return 0;
}


int ChosenToo(int iWhich)
{
	switch (iWhich)
	{
		case 3:
			return iWhich;
	}
	return 0;
}


int Level(int iFrom)
{
	return iFrom * 6;
}


int LevelToo(int iFrom)
{
	return iFrom * 6U;
}


int Stepped(int iFrom, int iTimes)
{
	return iFrom + iTimes * 12;
}


int SteppedFar(int iFrom, int iTimes)
{
	return iFrom + iTimes * 13;
}

