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
#include "UnusedPrivateMember.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedPrivateMember::GetName(void)
{
	return "UnusedPrivateMember";
}


//////////////////////////////////////////////////////////////////////////
//
// All 11 of its findings in CommonLibraries and HCP65-IDE were read real
// (2026-12-07): the index answers it but for a use under another
// configuration's #if.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedPrivateMember::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Each private member, declared in a file analysed: a function with no
// call outside its own body, a field with no reference that reads it.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedPrivateMember::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	size				i;
	int					iUses;
	bool				bFunction;
	CArrayInt			aiOverrides;
	bool				bOverrides;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		bFunction = IsCPPFunctionKind(pcSymbol->meKind);
		if ((!bFunction && (pcSymbol->meKind != CPPSK_Field) && (pcSymbol->meKind != CPPSK_Variable)) || !IsPrivate(pcSymbol, &psDeclaration))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psDeclaration->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		iUses = CAnalysis::GetUses(pcSymbol, bFunction ? (int32)i : -1);
		if (iUses & ANALYSIS_USE_READ)
		{
			continue;
		}
		if (bFunction)
		{
			if (pcSymbol->mbVirtual || IsSpecial(pcSymbol))
			{
				continue;
			}
			aiOverrides.Init();
			bOverrides = pcIndex->FindOverrides(pcSymbol, &aiOverrides);
			aiOverrides.Kill();
			if (bOverrides)
			{
				continue;
			}
		}

		szMessage.Init(pcSymbol->mszKey);
		if (bFunction)
		{
			szMessage.Append(" is private and nothing calls it.  Delete it (Safe Delete).");
		}
		else if (iUses & ANALYSIS_USE_WRITE)
		{
			szMessage.Append(" is private and written but never read.  Delete it and its assignments, keeping any calls in them.");
		}
		else
		{
			szMessage.Append(" is private and never used.  Delete it (Safe Delete).");
		}
		pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class declares pcSymbol private (CPPIF_PRIVATE), and where.
// A macro's declaration isn't judged.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedPrivateMember::IsPrivate(CCPPIndexSymbol* pcSymbol, SCPPIndexLocation** ppsDeclaration)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiFlags & CPPIF_PRIVATE) && !(psLocation->uiFlags & CPPIF_MACRO))
		{
			*ppsDeclaration = psLocation;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A constructor, a destructor or an operator: made private to forbid it
// (copying, assigning, deleting), not to be called.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedPrivateMember::IsSpecial(CCPPIndexSymbol* pcSymbol)
{
	const char*	szKey;
	size		ui;
	size		uiStart;
	size		uiEnd;
	size		uiClass;
	size		uiClassEnd;
	int			iDepth;

	//The key is the class's, then ::, then the name and parameters: "CList<T>::CList(int)".  Each part's name ends
	//at its template arguments.
	szKey = pcSymbol->mszKey.Text();
	iDepth = 0;
	uiStart = 0;
	uiEnd = 0;
	uiClass = 0;
	uiClassEnd = 0;
	for (ui = 0; szKey[ui] != '\0'; ui++)
	{
		if (szKey[ui] == '<')
		{
			if ((iDepth == 0) && (uiEnd == 0))
			{
				uiEnd = ui;
			}
			iDepth++;
		}
		else if (szKey[ui] == '>')
		{
			iDepth--;
		}
		else if ((iDepth == 0) && (szKey[ui] == ':') && (szKey[ui + 1] == ':'))
		{
			uiClass = uiStart;
			uiClassEnd = (uiEnd != 0) ? uiEnd : ui;
			uiStart = ui + 2;
			uiEnd = 0;
			ui++;
		}
		else if ((iDepth == 0) && (szKey[ui] == '('))
		{
			break;
		}
	}
	if (uiEnd == 0)
	{
		uiEnd = ui;
	}
	if ((szKey[uiStart] == '~') || (strncmp(&szKey[uiStart], "operator", 8) == 0))
	{
		return true;
	}
	return (uiStart > 0) && ((uiEnd - uiStart) == (uiClassEnd - uiClass)) && (strncmp(&szKey[uiStart], &szKey[uiClass], uiEnd - uiStart) == 0);
}

