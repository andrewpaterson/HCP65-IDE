#include "Maps.h"


void CTileGrid::Init(int iCount)
{
	mpsTiles = new STile[iCount];
	miCount = iCount;
}


bool CTileGrid::Place(int x, int y)
{
	return (x >= 0) && (y >= 0) && (x < miCount);
}


void CTileGrid::Clear(void)
{
	delete[] mpsTiles;
	miCount = 0;
}
