#include "Limits.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int main(void)
{
	int	aiHalf[HALF_ITEMS];

	aiHalf[0] = Count();
	return aiHalf[0] + MAX_ITEMS;
}

#undef MAX_ITEMS

#define JOIN(a, b)	a ## b
#define SIZE_A		2
int	giJoined = JOIN(SIZE, _A);
#ifdef LIST_CHECKED
int	giChecked;
#endif
