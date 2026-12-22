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
#ifndef __UNUSED_PRIVATE_MEMBER_H__
#define __UNUSED_PRIVATE_MEMBER_H__
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A class's private member function nothing calls, or private field nothing reads: only the class and its friends
//can use it, and all of them are in the solution.  Not a virtual one, a constructor, destructor or operator, nor a field of a class with a
//destructor, a reference, a volatile one or a union's (CVariableTypes).
class CUnusedPrivateMember : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			AddFinding(CAnalysis* pcAnalysis, CCPPIndexSymbol* pcSymbol, int iUses, bool bFix);
	bool			IsPrivate(CCPPIndexSymbol* pcSymbol, SCPPIndexLocation** ppsDeclaration);
};


#endif // __UNUSED_PRIVATE_MEMBER_H__

