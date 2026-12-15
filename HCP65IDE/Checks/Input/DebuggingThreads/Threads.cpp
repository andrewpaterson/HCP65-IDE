//What the debugger's Threads window is checked on (IDEChecks.py's debug-threads): main starts a thread that sleeps a
//tick at a time and one that counts, lets them run, and stops at a breakpoint on line 40.  The line numbers are the
//check's.
#include "HCP65User.h"


volatile unsigned int	guiCount;
volatile bool			gbDone;


static void* Sleeper(void* pvArgument)
{
	while (!gbDone)
	{
		KernalSleep(1);
	}
	return pvArgument;
}


static void* Counter(void* pvArgument)
{
	while (!gbDone)
	{
		guiCount++;
	}
	return pvArgument;
}


int main(void)
{
	uint16	uiSleeper;
	uint16	uiCounter;
	void*	pvResult;

	KernalStartThread(Sleeper, NULL, 512, &uiSleeper);
	KernalStartThread(Counter, (void*)&guiCount, 512, &uiCounter);
	KernalSleep(10);
	gbDone = true;
	KernalWaitForThread(uiSleeper, KERNAL_WAIT_FOREVER, &pvResult);
	KernalWaitForThread(uiCounter, KERNAL_WAIT_FOREVER, &pvResult);
	return (guiCount != 0) ? 0 : 1;
}
