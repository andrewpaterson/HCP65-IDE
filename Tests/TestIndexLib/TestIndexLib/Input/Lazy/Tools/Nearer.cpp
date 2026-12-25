struct CNear { int i; };
class CShape;
int Area(CShape* pc);
#include "../Holder.h"


int Nearer(CHolder<CShape>* pc)
{
	return pc->Total() + pc->mp->Width();
}

