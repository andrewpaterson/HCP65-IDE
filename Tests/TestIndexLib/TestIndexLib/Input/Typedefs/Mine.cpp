#include "Grid.h"


//A CPairs of its own, as HCP65-IDE IncludesPlan.txt fault 11's TestMap.cpp declares its own CMapIntInt.
typedef CGrid<int> CPairs;


int Mine(void)
{
	CPairs	cPairs;

	cPairs.Init();
	return cPairs.NumElements();
}
