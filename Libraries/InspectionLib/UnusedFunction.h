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
#ifndef __UNUSED_FUNCTION_H__
#define __UNUSED_FUNCTION_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function nothing in the solution names but itself, declared in one of a program's files: no program calls a
//program's functions, so it is dead.  A static or private one is UnusedStaticFunction's or UnusedPrivateMember's; a
//library's is CUnusedLibraryFunction's.  Not a virtual one or an override, a constructor, destructor or operator,
//one with C linkage (assembly may call it), nor main.  The index misses some calls, so not one whose name another
//function's body has.
class CUnusedFunction : public CInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual bool	IsProgramCheck(void);
	virtual void	AppendMessage(CCPPIndexSymbol* pcFunction, CChars* pszDest);
	virtual void	Report(CAnalysis* pcAnalysis, CArrayInt* paiFound);
	bool			IsCandidate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction, SCPPIndexLocation** ppsPlace);
	bool			IsOverride(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction);
};


#endif // __UNUSED_FUNCTION_H__

