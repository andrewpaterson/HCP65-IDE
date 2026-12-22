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
#include "BaseLib/Chars.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "ClassFieldsMissing.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassFieldsMissing::GetName(void)
{
	return "ClassFieldsMissing";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassFieldsMissing::GetFinds(void)
{
	return "A [`Ptr`] or [`Weak`] field (its declaration starts `#!text Ptr<` or `#!text Weak<`) of a class with a "
		"`Class()` defined that `Class()` doesn't name: the object system doesn't know where that pointer is.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassFieldsMissing::GetDo(void)
{
	return "Declare it in `Class()` with [`M_Pointer`] (a [`Ptr`]) or [`W_Pointer`] (a [`Weak`]).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CClassFieldsMissing::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Fields.
//
//////////////////////////////////////////////////////////////////////////
bool CClassFieldsMissing::IsInspectedKind(ECPPSymbolKind eKind)
{
	return eKind == CPPSK_Field;
}


//////////////////////////////////////////////////////////////////////////
//
// pcField reported at its declaration if it is a Ptr or a Weak, its
// class has a Class() defined, and Class()'s body doesn't name it.
//
//////////////////////////////////////////////////////////////////////////
void CClassFieldsMissing::InspectSymbol(CCPPIndexSymbol* pcField)
{
	SCPPIndexLocation*	psPlace;
	CCPPIndexSymbol*	pcClassFunction;
	const char*			szKey;
	const char*			szLine;
	const char*			szName;
	size				uiScope;
	CChars				szClassFunction;
	CChars				szMessage;
	int					iClassFunction;
	bool				bWeak;

	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcField);
	if (psPlace == NULL)
	{
		return;
	}
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || !ReadManagedType(szLine, psPlace->iColumn, &bWeak))
	{
		return;
	}
	szKey = pcField->mszKey.Text();
	szName = CAnalysis::GetLocalName(pcField);
	if (szName < &szKey[2])
	{
		return;
	}
	uiScope = (size)(szName - szKey) - 2;
	szClassFunction.Init(szKey, 0, uiScope);
	szClassFunction.Append("::Class()");
	iClassFunction = mpcIndex->FindSymbolIndex(szClassFunction.Text());
	pcClassFunction = (iClassFunction >= 0) ? mpcIndex->GetSymbol((size)iClassFunction) : NULL;
	if ((pcClassFunction != NULL) && (pcClassFunction->GetDefinition() != NULL) && !IsNamedIn(pcField, iClassFunction))
	{
		szMessage.Init(szKey);
		szMessage.Append(bWeak ? ", a Weak, " : ", a Ptr, ");
		szMessage.Append("isn't named in ");
		szMessage.Append(szClassFunction);
		szMessage.Append(bWeak ? ": the object system doesn't know where it is, so records no weak from on what it points at." : ": the object system doesn't know it is a pointer, so records no heap from on what it points at, doesn't walk it and doesn't save it.");
		szMessage.Append("  Declare it there with ");
		szMessage.Append(bWeak ? "W_Pointer(" : "M_Pointer(");
		szMessage.Append(szName);
		szMessage.Append(").");
		mpcAnalysis->AddPlaceFinding(this, psPlace, szMessage.Text());
		szMessage.Kill();
	}
	szClassFunction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place of pcField is in the body of the function iFunction.
//
//////////////////////////////////////////////////////////////////////////
bool CClassFieldsMissing::IsNamedIn(CCPPIndexSymbol* pcField, int iFunction)
{
	size	i;

	for (i = 0; i < pcField->NumLocations(); i++)
	{
		if (pcField->GetLocation(i)->iContainer == iFunction)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the declaration on szLine, its name at iColumn, starts (after
// spaces and tabs) Ptr< or Weak<; *pbWeak says which.
//
//////////////////////////////////////////////////////////////////////////
bool CClassFieldsMissing::ReadManagedType(const char* szLine, int32 iColumn, bool* pbWeak)
{
	int32	i;

	for (i = 0; (i < iColumn) && CTextNavigation::IsSpaceOrTab(szLine[i]); i++)
	{
	}
	if ((i + 4 <= iColumn) && (strncmp(&szLine[i], "Ptr<", 4) == 0))
	{
		*pbWeak = false;
		return true;
	}
	if ((i + 5 <= iColumn) && (strncmp(&szLine[i], "Weak<", 5) == 0))
	{
		*pbWeak = true;
		return true;
	}
	return false;
}

