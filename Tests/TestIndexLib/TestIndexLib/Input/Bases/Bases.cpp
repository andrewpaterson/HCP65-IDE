#include "Bases.h"


int CPlainBase::Count(void)
{
	return 0;
}


int CDerived::Shared(void)
{
	return Count();
}
