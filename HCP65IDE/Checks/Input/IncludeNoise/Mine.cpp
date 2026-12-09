#include "Grid.h"


//A CPairs of its own, as TestMap.cpp declares its own CMapIntInt: Pairs.h's class of that name would conflict with it.
typedef CGrid<int> CPairs;


int Mine(void)
{
	CPairs	cPairs;

	cPairs.Init();
	return cPairs.NumElements();
}
