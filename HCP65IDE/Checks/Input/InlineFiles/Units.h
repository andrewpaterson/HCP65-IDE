#ifndef __UNITS_H__
#define __UNITS_H__


#define UNIT_SHIFT	2


struct SUnit
{
	int		iScale;
	int		iOffset;
};


int UnitScale(int iValue);


#endif // __UNITS_H__
