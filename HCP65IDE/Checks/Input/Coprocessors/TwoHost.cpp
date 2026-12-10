#include <stddef.h>
#include "UserLib/HCP65User.h"
#include "../CubesJob.h"


#define CUBES_TICKS		(KERNAL_DEVICE_TICKS_PER_SECOND * 4)
#define CUBES_HALF		(CUBES_COUNT / 2)


//////////////////////////////////////////////////////////////////////////
//
// The Coprocessor template's host made to use two coprocessors at once
// (debugger.py's profile-coprocessors-two): cubes.cop is loaded into the
// first board's coprocessors 0 and 1, each given half the values, both
// started before either is waited for.  Returns 0 if every value was
// squared, otherwise the step that went wrong plus 10 for coprocessor 1.
//
//////////////////////////////////////////////////////////////////////////
int main(void)
{
	CCoprocessor	acCoprocessors[2];
	int32			aiValues[CUBES_HALF];
	uint16			uiCount;
	uint16			i;
	uint16			c;
	int				iResult;

	iResult = 0;
	uiCount = CUBES_HALF;
	for (c = 0; c < 2; c++)
	{
		acCoprocessors[c].Init();
	}
	for (c = 0; (c < 2) && (iResult == 0); c++)
	{
		for (i = 0; i < uiCount; i++)
		{
			aiValues[i] = (int32)(c * CUBES_HALF + i) - 20;
		}
		if (acCoprocessors[c].Open(0, c) != KERNAL_DEVICE_SUCCESS)
		{
			iResult = 1 + c * 10;
		}
		else if (acCoprocessors[c].Load("\\cubes.cop", CUBES_ID, CUBES_VERSION, sizeof(SCubesJob), CUBES_TICKS) != KERNAL_DEVICE_SUCCESS)
		{
			iResult = 2 + c * 10;
		}
		else
		{
			acCoprocessors[c].WriteJob(offsetof(SCubesJob, uiCount), &uiCount, sizeof(uiCount));
			acCoprocessors[c].WriteJob(offsetof(SCubesJob, aiValues), aiValues, sizeof(aiValues));
			if (acCoprocessors[c].Start(CUBES_RUN) != KERNAL_DEVICE_SUCCESS)
			{
				iResult = 3 + c * 10;
			}
		}
	}
	for (c = 0; (c < 2) && (iResult == 0); c++)
	{
		if (acCoprocessors[c].Finish(CUBES_TICKS) != KERNAL_DEVICE_SUCCESS)
		{
			iResult = 4 + c * 10;
		}
		else
		{
			acCoprocessors[c].ReadJob(offsetof(SCubesJob, aiValues), aiValues, sizeof(aiValues));
			for (i = 0; (i < uiCount) && (iResult == 0); i++)
			{
				if (aiValues[i] != ((int32)(c * CUBES_HALF + i) - 20) * ((int32)(c * CUBES_HALF + i) - 20))
				{
					iResult = 5 + c * 10;
				}
			}
		}
	}
	for (c = 0; c < 2; c++)
	{
		acCoprocessors[c].Close();
		acCoprocessors[c].Kill();
	}
	return iResult;
}
