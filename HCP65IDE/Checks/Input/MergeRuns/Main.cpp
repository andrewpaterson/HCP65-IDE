#include <stdio.h>
#include "Mixer.h"


int main(void)
{
	CMixer	cMixer;
	CShaker	cShaker;

	cMixer.Set(3, 9);
	cShaker.Set(4, 8);
	printf("%d\n", cMixer.Blend(2, 5));
	printf("%d\n", cMixer.Fold(7, 6));
	printf("%d\n", cMixer.Later(1, 8));
	printf("%d\n", cMixer.Blend(3, 3));
	printf("%d\n", cShaker.Shake(2, 5));
	printf("%d %d\n", Stretch(7, 3), Squeeze(9, 4));
	return 0;
}

