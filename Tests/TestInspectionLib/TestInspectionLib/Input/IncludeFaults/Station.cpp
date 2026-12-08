#include "Pump.h"


//The pump's hose's length, its name made by ## pasting, which the index doesn't see (IncludesPlan.txt E1).
#define STATION_CALL(a, b, p)	a##b(p)


int StationLength(CPump* pcPump)
{
	return STATION_CALL(Hose, Length, pcPump->mpcHose);
}

