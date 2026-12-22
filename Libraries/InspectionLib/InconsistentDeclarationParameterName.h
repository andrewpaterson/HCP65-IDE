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
#ifndef __INCONSISTENT_DECLARATION_PARAMETER_NAME_H__
#define __INCONSISTENT_DECLARATION_PARAMETER_NAME_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"
#include "SourceLines.h"


#define PARAMETER_LIST_MOST_LINES	40	//A parameter list longer than this is not read.


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A function declaration whose parameters are named otherwise than its definition's (clang-tidy's
//readability-inconsistent-declaration-parameter-name): one was edited and the other left.  The names are read from
//the files, by position; a parameter one of them leaves unnamed, a macro's declaration and a list whose count differs
//aren't compared, nor names differing only in their prefix or case (iLen and uiLen).  One finding a declaration, naming every parameter that differs.  Review.
class CInconsistentDeclarationParameterName : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectFunction(CCPPIndexSymbol* pcFunction);
	bool			ReadParameterNames(SCPPIndexLocation* psLocation, CArrayChars* paszDest);
	bool			ReadParameterList(SCPPIndexLocation* psLocation, CChars* pszDest);
	void			ReadParameterName(const char* szParameter, size uiLength, CChars* pszDest);
};


#endif // __INCONSISTENT_DECLARATION_PARAMETER_NAME_H__
