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
#include "CppCompilerLib/CPPIndex.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/CPPWarnings.h"
#include "Analysis.h"
#include "IntegerWidth.h"
#include "UnitInspections.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerWidth::GetName(void)
{
	return "IntegerWidth";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerWidth::GetFinds(void)
{
	return "In an HCP65 configuration only, the compiler's 16 bit warnings, as it words them: a constant that "
		"doesn't fit what it is converted to, arithmetic widened after it may have wrapped, a shift by the width "
		"or more, a loop counter narrower than its bound, a comparison always true or false.  A host "
		"configuration's int is 32 bits, so it has none.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntegerWidth::GetDo(void)
{
	return "Widen the operand or the counter first, or convert the bound if it always fits.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CIntegerWidth::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each width warning the index keeps in an analysed file (CheckUnit), as
// the compiler words it.
//
//////////////////////////////////////////////////////////////////////////
void CIntegerWidth::Inspect(CAnalysis* pcAnalysis)
{
	CUnitInspections::ReportFindings(this, pcAnalysis);
}


//////////////////////////////////////////////////////////////////////////
//
// As a unit is gathered: the width warnings its check gave
// (CCPPWarnings::IsWidthWarning) kept in pcDest, each at its token's
// place with its message alone (not its place or the source text the
// diagnostics put after it), but in the files pcIndexed says are indexed
// already.  A warning in a macro's expansion is where the macro was used
// (the outermost expansion's name, as the diagnostics' "at" says): the
// unit's own, where a header's body would be skipped as indexed by the
// unit that indexed the header first, which may not expand it alike.
//
//////////////////////////////////////////////////////////////////////////
void CIntegerWidth::CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CCPPErrors*			pcWarnings;
	SPreprocessedToken*	psSource;
	CSourceFile*		pcFile;
	int32				iLine;
	int32				iColumn;
	const char*			szMessage;
	CChars				szText;
	size				uiDetail;
	size				uiUse;
	size				uiAt;
	size				i;
	int					iToken;

	if (pcPass == NULL)
	{
		return;
	}
	pcWarnings = pcPass->GetWarnings();
	for (i = 0; i < pcWarnings->NumErrors(); i++)
	{
		szMessage = pcWarnings->Get(i);
		iToken = pcWarnings->GetToken(i);
		if (!CCPPWarnings::IsWidthWarning(szMessage) || (iToken < 0) || ((size)iToken >= pcTokeniser->NumTokens()))
		{
			continue;
		}
		psSource = pcTokeniser->GetSource(pcTokeniser->Get((size)iToken));
		if ((psSource == NULL) || !CUnitInspections::FindPlace(pcTokeniser, iToken, &pcFile, &iLine, &iColumn))
		{
			continue;
		}
		if ((pcFile == NULL) || (pcIndexed && pcIndexed->IsIndexed(pcFile)))
		{
			continue;
		}
		szText.Init(CCPPWarnings::WithoutPrefix(szMessage));
		uiDetail = szText.EndsWith(']') ? szText.FindFromEnd(" [") : ARRAY_ELEMENT_NOT_FOUND;
		if (uiDetail != ARRAY_ELEMENT_NOT_FOUND)
		{
			szText.SetLength(uiDetail);
		}
		if (psSource->iExpansion >= 0)
		{
			//" (in NAME at File.cpp (5, 9))": the place is the finding's own.
			uiUse = szText.FindFromEnd(" (in ");
			uiAt = (uiUse != ARRAY_ELEMENT_NOT_FOUND) ? szText.Find(uiUse, " at ") : ARRAY_ELEMENT_NOT_FOUND;
			if (uiAt != ARRAY_ELEMENT_NOT_FOUND)
			{
				szText.SetLength(uiAt);
				szText.Append(')');
			}
		}
		pcDest->AddFinding(pcFile, iLine, iColumn, "IntegerWidth", szText.Text());
		szText.Kill();
	}
}
