#include "Hall.h"
#include "Dark.h"


int Dim(void)
{
	return LampLevel() + DarkLevel() + HALL_LIGHTS;
}
