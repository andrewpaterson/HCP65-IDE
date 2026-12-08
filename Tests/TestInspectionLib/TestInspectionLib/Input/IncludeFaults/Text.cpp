#include "Spare.h"


const char* gszText = "First\n\
#include \"Lost.h\"\n\
";
const char* gszMore = "\
#include \"Lost.h\"\n\
#include <Lost.h>\n";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int Sides(void)
{
	CShape	cShape;

	cShape.miSides = 3;
	return cShape.miSides;
}
