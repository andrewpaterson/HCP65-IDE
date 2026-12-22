/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ALLOCATION_SIZE_ARITHMETIC_H__
#define __ALLOCATION_SIZE_ARITHMETIC_H__
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An allocation whose size multiplies two values neither of which is a constant (malloc(a * b)), with no test in the
//function that could catch the product overflowing: a large count wraps to a small buffer (Blain).  A count times a
//sizeof is the usual form, and isn't reported.  Review.
class CAllocationSizeArithmetic : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			InspectToken(int32 iToken) override;
	bool			IsConstant(int32 iFirst, int32 iLast);
	bool			IsTested(int32 iFirst, int32 iLast);
};


#endif // __ALLOCATION_SIZE_ARITHMETIC_H__

