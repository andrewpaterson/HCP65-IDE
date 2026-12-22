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
#ifndef __CONSTANT_RESULT_H__
#define __CONSTANT_RESULT_H__
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function that does some work and returns success on every path ("return true;" or TRITRUE at each return): its
//result tells its callers nothing, so a caller's test of it is dead.  Not one that always fails (an error's reporter),
//nor a constant count.  Not one whose body is only its return (a
//constant's getter), one whose signature isn't its own (CAnalysis::IsOwnSignature), one inside an #if or with one in
//its body (under another configuration it may return otherwise), a callback (its address is taken), nor an error
//helper a caller returns ("return Fail(...);": its constant is that caller's result).
class CConstantResult : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			FindResult(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, CMapStringInt* pcEnumerators, CChars* pszDest);
	bool			IsOnlyCalled(CCPPIndexSymbol* pcFunction);
	void			FindReturnedCalls(CCPPIndexBodies* pcBodies, CMapStringInt* pcDest);
	bool			IsReturned(CCPPIndexSymbol* pcFunction, CMapStringInt* pcReturned);
};


#endif // __CONSTANT_RESULT_H__

