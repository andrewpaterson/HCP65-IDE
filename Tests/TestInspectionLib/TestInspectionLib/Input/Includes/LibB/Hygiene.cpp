#include "LibB/B.h"
#include "LibB/Helpers.h"
#include "LibB/Sizes.h"


int UseHelpers(void)
{
	return Twice(SIZES_COUNT) + Thrice(1) + Half(2) + Square(3);
}

