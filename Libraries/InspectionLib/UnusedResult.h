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
#ifndef __UNUSED_RESULT_H__
#define __UNUSED_RESULT_H__
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"
#include "SourceLines.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function that returns a value no call reads: every call of its name is a statement of its own, "F(...);" or
//"pcObject->F(...);".  Calls are judged by name, so a name read anywhere (any class's function of that name) leaves
//them all out.  Not one whose signature isn't its own (CAnalysis::IsOwnSignature), one returning a pointer or
//reference to its own class or to a parameter's type (chained calls), one returning a pointer of a family whose
//results are read (a class's functions whose names start with the same word: a builder's Add...), one whose address is taken (what it is
//given to may read the result), a test's, nor one returning void.  A library's may be read by a program
//not in the solution, so its finding says "in this solution".
class CUnusedResult : public CInspection
{
protected:
	CCPPIndex*			mpcIndex;
	CCPPIndexBodies*	mpcBodies;
	CSourceLines		mcLines;
	CMapStringInt		mcNames;	//A name called: 1 if every call of it is a statement of its own, 0 if one is read.
	CMapStringInt		mcFamilies;	//GetFamily's names of the families with a function whose result is read.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindCalls(void);
	void			FindReadFamilies(void);
	bool			IsInReadFamily(CCPPIndexSymbol* pcFunction);
	static void		GetFamily(CCPPIndexSymbol* pcFunction, CChars* pszDest);
	bool			IsAddressTaken(CCPPIndexSymbol* pcFunction);
	void			FindDiscarded(SCPPIndexBody* psBody, CArrayInt* paiDest);
	bool			ReturnsValue(CCPPIndexSymbol* pcFunction, SCPPIndexLocation* psDeclaration, bool* pbPointer);
	static bool		IsParameterReturned(const char* szParameters, CChars* pszType);
	size			CountCalls(CCPPIndexSymbol* pcFunction);
};


#endif // __UNUSED_RESULT_H__

