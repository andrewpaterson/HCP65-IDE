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
#include <string.h>
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "ParameterPrefix.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CParameterPrefix::GetName(void)
{
	return "ParameterPrefix";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CParameterPrefix::GetFinds(void)
{
	return "A parameter whose prefix doesn't follow its type as a member's does (MemberPrefix's forms without the "
		"`#!text m`): `#!text pc` a pointer to a class, `#!text ps` to a struct or a value class, `#!text psz` "
		"to a [`CChars`], `#!text sz` text (or `#!text pc` for a `#!text char*` one char is read or written "
		"through), `#!text i` an int, `#!text ui` an unsigned one, `#!text pv` a `#!text void*`, `#!text pui` a "
		"byte pointer.  A parameter with no prefix (`#!text x`, `#!text index`) isn't looked at; an axis read as "
		"one stays in the name (`#!text x1` a float's is `#!text fX1`, `#!text xStart` an int's `#!text "
		"iXStart`), and so does a letter with only digits after it, a row's or a corner's label (`#!text c1` is "
		"`#!text fC1`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CParameterPrefix::GetDo(void)
{
	return "Rename it with the prefix the finding gives.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CParameterPrefix::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CParameterPrefix::IsInspectedKind(ECPPSymbolKind eKind)
{
	return eKind == CPPSK_Parameter;
}


//////////////////////////////////////////////////////////////////////////
//
// pcSymbol at its declaration in the analysed code.
//
//////////////////////////////////////////////////////////////////////////
void CParameterPrefix::InspectSymbol(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psPlace;

	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcSymbol);
	if (psPlace != NULL)
	{
		InspectParameter(pcSymbol, psPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's prefix against the forms its type gives, read from its
// declaration's own text (from the ( or , before it).
//
//////////////////////////////////////////////////////////////////////////
void CParameterPrefix::InspectParameter(CCPPIndexSymbol* pcParameter, SCPPIndexLocation* psPlace)
{
	SMemberDeclaration	sDeclaration;
	CArrayChars			aszLetters;
	CArrayChars			aszForms;
	CChars				szPrefix;
	CChars				szText;
	CChars				szSubject;
	const char*			szLine;
	int32				iStart;

	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || (psPlace->iColumn <= 0) || ((size)psPlace->iColumn > strlen(szLine)) || !ReadLowerPrefix(CAnalysis::GetLocalName(pcParameter), 0, &szPrefix))
	{
		return;
	}
	iStart = FindParameterStart(szLine, psPlace->iColumn);
	szText.Init(szLine, (size)iStart, (size)psPlace->iColumn);
	szText.Replace('&', ' ');
	if (ReadDeclaration(szText.Text(), psPlace->iColumn - iStart, &sDeclaration))
	{
		aszLetters.Init();
		if (GetLetters(pcParameter, &sDeclaration, &aszLetters))
		{
			aszForms.Init();
			MakeForms(&sDeclaration, &aszLetters, &aszForms);
			AddOneCharForm(&sDeclaration, &aszForms);
			if ((aszForms.NumElements() > 0) && !aszForms.Contains(szPrefix.Text()))
			{
				szSubject.Init("Parameter ");
				szSubject.Append(CAnalysis::GetLocalName(pcParameter));
				Report(pcParameter, szSubject.Text(), psPlace, &sDeclaration, "", szPrefix.Text(), aszForms.Get(0)->Text());
				szSubject.Kill();
			}
			aszForms.Kill();
		}
		aszLetters.Kill();
		sDeclaration.szType.Kill();
	}
	szText.Kill();
	szPrefix.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's char* may be one char read or written through it, pc, as
// well as text, sz (the user, 2026-12-18): pc added after the others, so
// a finding still names sz.  Only a char* itself, not char** or char[].
//
//////////////////////////////////////////////////////////////////////////
void CParameterPrefix::AddOneCharForm(SMemberDeclaration* psDeclaration, CArrayChars* paszForms)
{
	if (psDeclaration->szType.Equals("char") && !psDeclaration->bUnsigned && (psDeclaration->iPointers == 1) && (psDeclaration->iArrays == 0) && !paszForms->Contains("pc"))
	{
		paszForms->Add("pc");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the parameter whose name is at iColumn of szLine starts: after
// the ( or , before it, outside < >; 0 if the line has neither.
//
//////////////////////////////////////////////////////////////////////////
int32 CParameterPrefix::FindParameterStart(const char* szLine, int32 iColumn)
{
	int32	i;
	int		iDepth;

	iDepth = 0;
	for (i = iColumn - 1; i >= 0; i--)
	{
		if (szLine[i] == '>')
		{
			iDepth++;
		}
		else if (szLine[i] == '<')
		{
			iDepth--;
		}
		else if ((iDepth == 0) && ((szLine[i] == '(') || (szLine[i] == ',')))
		{
			return i + 1;
		}
	}
	return 0;
}

