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
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "MemberPrefix.h"
#include "ObjectRules.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CObjectRules::GetName(void)
{
	return "ObjectRules";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CObjectRules::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Fields.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectRules::IsInspectedKind(ECPPSymbolKind eKind)
{
	return eKind == CPPSK_Field;
}


//////////////////////////////////////////////////////////////////////////
//
// pcField reported at its declaration if it holds a Ptr, a Weak or an
// object and its class, which the index has, isn't an object.
//
//////////////////////////////////////////////////////////////////////////
void CObjectRules::InspectSymbol(CCPPIndexSymbol* pcField)
{
	SCPPIndexLocation*	psPlace;
	CCPPIndexSymbol*	pcClass;
	const char*			szLine;
	const char*			szHeld;
	const char*			szKey;
	const char*			szName;
	CChars				szClass;

	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcField);
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	szKey = pcField->mszKey.Text();
	szName = CAnalysis::GetLocalName(pcField);
	if ((szLine == NULL) || (szName < &szKey[2]))
	{
		return;
	}
	szHeld = GetHeld(pcField, szLine, psPlace->iColumn);
	if (szHeld == NULL)
	{
		return;
	}
	szClass.Init(szKey, 0, (size)(szName - szKey) - 2);
	pcClass = mpcIndex->FindSymbol(szClass.Text());
	szClass.Kill();
	if ((pcClass != NULL) && IsCPPClassKind(pcClass->meKind) && !DerivesFrom(pcClass, OBJECT_RULES_OBJECT_BASE))
	{
		Report(pcField, pcClass, psPlace, szHeld);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the field declared on szLine (its name at iColumn) holds that only
// an object may: "a Ptr", "a Weak" or "an object", NULL if none of them.
// A pointer to an object isn't one.
//
//////////////////////////////////////////////////////////////////////////
const char* CObjectRules::GetHeld(CCPPIndexSymbol* pcField, const char* szLine, int32 iColumn)
{
	SMemberDeclaration	sDeclaration;
	CCPPIndexSymbol*	pcType;
	CChars				szName;
	const char*			szHeld;
	int					iOpen;

	if (!CMemberPrefix::ReadDeclaration(szLine, iColumn, &sDeclaration))
	{
		return NULL;
	}
	szHeld = NULL;
	if (sDeclaration.iPointers == 0)
	{
		if (sDeclaration.szType.StartsWith("Ptr<"))
		{
			szHeld = "a Ptr";
		}
		else if (sDeclaration.szType.StartsWith("Weak<"))
		{
			szHeld = "a Weak";
		}
		else
		{
			szName.Init(sDeclaration.szType);
			iOpen = szName.Find('<');
			if (iOpen >= 0)
			{
				szName.SetLength((size)iOpen);
			}
			pcType = FindType(pcField, szName.Text());
			if ((pcType != NULL) && IsCPPClassKind(pcType->meKind) && DerivesFrom(pcType, OBJECT_RULES_OBJECT_BASE))
			{
				szHeld = "an object";
			}
			szName.Kill();
		}
	}
	sDeclaration.szType.Kill();
	return szHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// The finding at pcField's declaration: it holds szHeld in pcClass, which
// isn't an object.
//
//////////////////////////////////////////////////////////////////////////
void CObjectRules::Report(CCPPIndexSymbol* pcField, CCPPIndexSymbol* pcClass, SCPPIndexLocation* psPlace, const char* szHeld)
{
	CChars	szMessage;

	szMessage.Init(pcField->mszKey);
	szMessage.AppendList(" holds ", szHeld, " in ", pcClass->mszKey.Text(), ", which isn't an object (no CObject or collection is its base): ", NULL);
	if (StringCompare(szHeld, "an object") == 0)
	{
		szMessage.Append("the object system knows an object only in its heap or embedded in another, so nothing reaches this one from the root, and what its Ptrs point at may be freed under it.");
	}
	else
	{
		szMessage.Append("the object system sees a Ptr only in an object's Class(), so it records no heap from on what this one points at, which may be freed while it is held.");
	}
	szMessage.AppendList("  Make ", pcClass->mszKey.Text(), " an object (OMalloc'd, its Ptrs in Class()), or hold a plain pointer.", NULL);
	mpcAnalysis->AddPlaceFinding(this, psPlace, szMessage.Text());
	szMessage.Kill();
}

