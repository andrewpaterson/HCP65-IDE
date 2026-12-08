#include "Pump.h"


//The pump's hose's length, named only in a macro the index doesn't see into (IncludesPlan.txt E1).
#define STATION_LENGTH(p)	HoseLength(p)


int StationLength(CPump* pcPump)
{
	return STATION_LENGTH(pcPump->mpcHose);
}

