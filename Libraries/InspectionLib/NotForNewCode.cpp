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
#include "ChangedLines.h"
#include "Analysis.h"
#include "NotForNewCode.h"


//Choosing a Collection's "Not for new code" rows (CommonLibraries' Libraries/BaseLib/Docs/libraries/baselib/choosing.md).
static SNotForNewCodeClass gasNotForNewCodeClasses[] =
{
	{ "CMapStringInt", "CHashMapString" },
	{ "CMapStringIntAndPointer", "CHashMapString" },
	{ "CMapStringPrimitive", "CHashMapString" },
	{ "CMapStringString", "CHashMapString" },
	{ "CMapStringTemplate", "CHashMapString" },
	{ "CSetString", "CHashSetString" },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNotForNewCode::GetName(void)
{
	return "NotForNewCode";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNotForNewCode::GetFinds(void)
{
	return "A class Choosing a Collection marks \"not for new code\" (CMapStringInt and the other sorted maps of "
		"texts, CSetString) used on a line a change touches.  Only in a run with changed lines (`hcp65index "
		"-analyse -changed`): code that has one keeps it until it is changed for a reason.  Not BaseLib's own.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNotForNewCode::GetDo(void)
{
	return "Use the class the finding names: a [`CHashMapString`] or a [`CHashSetString`].";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNotForNewCode::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each use of a class of the table on a changed line of an analysed file
// outside BaseLib: a finding at it.  Nothing without changed lines.
//
//////////////////////////////////////////////////////////////////////////
void CNotForNewCode::Inspect(CAnalysis* pcAnalysis)
{
	CChangedLines*			pcChanged;
	CCPPIndexSymbol*		pcSymbol;
	SCPPIndexLocation*		psLocation;
	SNotForNewCodeClass*	psClass;
	const char*				szFileName;
	CChars					szMessage;
	size					i;
	size					j;

	pcChanged = pcAnalysis->GetChanged();
	if (pcChanged == NULL)
	{
		return;
	}
	for (i = 0; i < sizeof(gasNotForNewCodeClasses) / sizeof(SNotForNewCodeClass); i++)
	{
		psClass = &gasNotForNewCodeClasses[i];
		pcSymbol = pcAnalysis->GetIndex()->FindSymbol(psClass->szClass);
		if (pcSymbol == NULL)
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation))
			{
				continue;
			}
			szFileName = pcAnalysis->GetIndex()->GetFileName(psLocation->uiFile);
			if (!pcAnalysis->IsAnalysed(szFileName) || CAnalysis::HasPathPart(szFileName, "BaseLib", true) || !pcChanged->IsChanged(szFileName, psLocation->iLine))
			{
				continue;
			}
			szMessage.Init();
			szMessage.Append(psClass->szClass);
			szMessage.Append(" is not for new code (BaseLib's Choosing a Collection): use a ");
			szMessage.Append(psClass->szInstead);
			szMessage.Append(".");
			pcAnalysis->AddFinding(this, szFileName, psLocation->iLine, psLocation->iColumn, szMessage.Text());
			szMessage.Kill();
		}
	}
}

