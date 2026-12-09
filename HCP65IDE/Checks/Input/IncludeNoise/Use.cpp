#include "Noisy.h"


//NoisyValue is called by a name made by ## pasting, which the index doesn't see: nothing named here comes from Noisy.h.
#define NOISE_CALL(a, b)	a##b()


int Use(void)
{
	return NOISE_CALL(Noisy, Value);
}
