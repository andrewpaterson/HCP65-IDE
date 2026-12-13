struct SEntry
{
	const char*	szName;
	int			iValue;
};


struct SPlace
{
	const int*	piValue;
};


static int		giValue;
static SEntry	gsOne = { "one", 1 };
static SEntry	gasTable[] = { { "one", 1 }, { "two", 2 } };
static SPlace	gsPlace = { &giValue };


int TableValue(int iRow)
{
	return gasTable[iRow].iValue + gsOne.iValue + *gsPlace.piValue;
}
