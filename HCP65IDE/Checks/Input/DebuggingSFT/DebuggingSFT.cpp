//The IDE's SFT checks' program: built for the SFT board (SFT65C816) and debugged in the emulator that platform starts,
//with no run configuration naming one (SFT65/TargetPlan.txt step 3).
#include "SFTBoardLib/SFTBoard.h"


int Square(int iValue)
{
	int	iSquare;

	iSquare = iValue * iValue;
	return iSquare;
}


int main(void)
{
	int	iSum;
	int	i;

	iSum = 0;
	for (i = 1; i <= 4; i++)
	{
		iSum += Square(i);
	}
	return iSum;
}
