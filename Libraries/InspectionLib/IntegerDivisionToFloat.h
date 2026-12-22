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
#ifndef __INTEGER_DIVISION_TO_FLOAT_H__
#define __INTEGER_DIVISION_TO_FLOAT_H__
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An integer divided by an integer where the result is put in a float: the division drops the fraction first (the MS
//linter's C6232-like slip).  The operands' types are read from the house's prefixes (i, ui; f, d), as the index's
//tokens carry none: fX = iA / iB, and (float)(iA / iB).  Review.
class CIntegerDivisionToFloat : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			InspectToken(int32 iToken) override;
	bool			IsIntegerOperand(int32 iFirst, int32 iLast);
	int32			FindTarget(int32 iFrom);
	static const char*	GetPrefix(const char* szName, CChars* pszDest);
};


#endif // __INTEGER_DIVISION_TO_FLOAT_H__

