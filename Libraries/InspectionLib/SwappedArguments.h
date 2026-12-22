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
#ifndef __SWAPPED_ARGUMENTS_H__
#define __SWAPPED_ARGUMENTS_H__
#include "BaseLib/HashMapString.h"
#include "BaseLib/ArrayChars.h"
#include "BodyPattern.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A call passing two arguments each named as the other's parameter (Copy(szSource, szDest) to Copy(szDest, szSource)):
//they look swapped.  Only a callee whose name no other function has, its parameters' names read from the index;
//an argument's name is a local's, a field's (its m taken off) or a member's last, with the house's prefix (MD5's
//rotated a, b, c, d aren't), and the two arguments members of the same object (psSite->uiEnd and psOther->uiStart
//are two things' ends).  Review.
class CSwappedArguments : public CBodyPattern
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	CHashMapString<int32>	mcCallees;	//Each function name only one function has, and its parameters (maszParameters).
	CArrayChars				maszParameters;	//A function's parameters' names, each followed by a comma.
	
	void			Inspect(CAnalysis* pcAnalysis) override;
	void			InspectToken(int32 iToken) override;
	void			FindCallees(void);
	void			GetArgumentName(int32 iFirst, int32 iLast, CChars* pszDest, CChars* pszObject);
	static bool	GetParameter(const char* szParameters, size uiIndex, CChars* pszDest);
};


#endif // __SWAPPED_ARGUMENTS_H__

