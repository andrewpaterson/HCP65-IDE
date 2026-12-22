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
#ifndef __UNUSED_LIBRARY_FUNCTION_H__
#define __UNUSED_LIBRARY_FUNCTION_H__
#include "BaseLib/MapStringInt.h"
#include "UnusedFunction.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A library's function nothing in the open solution calls: another solution may, so it
//is Review, not a Warning.  A family's unused functions (one class's, their names the same but for type words and
//digits: PutKeyShort and PutKeyInt, the Vec2 to Vec4 functions, overloads) are one finding naming them (question 11).
class CUnusedLibraryFunction : public CUnusedFunction
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	bool			IsProgramCheck(void) override;
	void			AppendMessage(CCPPIndexSymbol* pcFunction, CChars* pszDest) override;
	void			Report(CAnalysis* pcAnalysis, CArrayInt* paiFound) override;
	void			ReportFamily(CAnalysis* pcAnalysis, CArrayInt* paiFound, size uiFirst, CMapStringInt* pcFamilies);
	void			GetFamily(const char* szKey, CChars* pszDest);
};


#endif // __UNUSED_LIBRARY_FUNCTION_H__

