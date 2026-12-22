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
#include "BaseLib/Chars.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "UnusedLocal.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLocal::GetName(void)
{
	return "UnusedLocal";
}


//////////////////////////////////////////////////////////////////////////
//
// New: Review until a sample of its findings has been read.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedLocal::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Each local, in a file analysed, whose references are none or only
// writes.  A local a macro declares isn't judged, nor one of a class with
// a destructor: a guard or a holder does its work as it is made, assigned
// and destroyed (CMutexGuard cGuard(&mcLock), Ptr<CWindow> pHeld = this).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLocal::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	CArrayInt			aiLocals;
	CArrayInt			aiUses;
	CArrayInt			aiTypes;
	size				i;
	int					iUses;

	pcIndex = pcAnalysis->GetIndex();
	aiLocals.Init();
	aiUses.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Variable) || (pcSymbol->mszKey.Text()[0] != '@'))
		{
			continue;
		}
		psDeclaration = pcSymbol->GetDeclaration();
		if (!psDeclaration || (psDeclaration->uiFlags & CPPIF_MACRO) || (psDeclaration->iContainer < 0) || !pcAnalysis->IsAnalysed(pcIndex->GetFileName(psDeclaration->uiFile)))
		{
			continue;
		}
		iUses = CAnalysis::GetUses(pcSymbol, -1);
		if (!(iUses & ANALYSIS_USE_READ))
		{
			aiLocals.Add((int)i);
			aiUses.Add(iUses);
		}
	}

	aiTypes.Init();
	if (aiLocals.NumElements() > 0)
	{
		FindTypes(pcIndex, &aiLocals, &aiTypes);
	}
	for (i = 0; i < aiLocals.NumElements(); i++)
	{
		if ((aiTypes.GetValue(i) < 0) || !HasDestructor(pcIndex->GetSymbol((size)aiTypes.GetValue(i))))
		{
			AddFinding(pcAnalysis, pcIndex->GetSymbol((size)aiLocals.GetValue(i)), aiUses.GetValue(i));
		}
	}
	aiTypes.Kill();
	aiUses.Kill();
	aiLocals.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLocal::AddFinding(CAnalysis* pcAnalysis, CCPPIndexSymbol* pcLocal, int iUses)
{
	CCPPIndex*			pcIndex;
	SCPPIndexLocation*	psDeclaration;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	psDeclaration = pcLocal->GetDeclaration();
	szMessage.Init("Local ");
	szMessage.Append(CAnalysis::GetLocalName(pcLocal));
	szMessage.Append(" in ");
	szMessage.Append(pcIndex->GetSymbol((size)psDeclaration->iContainer)->mszKey);
	if (iUses & ANALYSIS_USE_WRITE)
	{
		szMessage.Append(" is assigned but never read.  Remove it and its assignments (Remove variable), keeping any calls in them.");
	}
	else
	{
		//Remove variable, not Safe Delete: it keeps a call its initialiser makes, as IntelliJ's fix for it does.
		szMessage.Append(" is never used.  Remove it (Remove variable), keeping any call in its initialiser.");
	}
	pcAnalysis->AddFinding(this, pcIndex->GetFileName(psDeclaration->uiFile), psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), IF_RemoveVariable, pcLocal->mszKey.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each local's class (paiDest, in the order of paiLocals), -1 if it has
// none: the class named as a local's type on its declaration's line,
// nearest before its name.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLocal::FindTypes(CCPPIndex* pcIndex, CArrayInt* paiLocals, CArrayInt* paiDest)
{
	CMapStringInt		cLines;
	CArrayInt			aiColumns;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SCPPIndexLocation*	psDeclaration;
	CChars				szLine;
	size				i;
	size				j;
	size				k;

	cLines.Init();
	aiColumns.Init();
	for (i = 0; i < paiLocals->NumElements(); i++)
	{
		psDeclaration = pcIndex->GetSymbol((size)paiLocals->GetValue(i))->GetDeclaration();
		AppendLine(psDeclaration, &szLine);
		cLines.Put(szLine.Text(), 1);
		szLine.Kill();
		paiDest->Add(-1);
		aiColumns.Add(-1);
	}
	for (i = 0; (i < pcIndex->NumSymbols()) && (paiLocals->NumElements() > 0); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPClassKind(pcSymbol->meKind))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage != CPPUT_Local))
			{
				continue;
			}
			AppendLine(psLocation, &szLine);
			if (cLines.Get(szLine.Text(), 0) != 0)
			{
				for (k = 0; k < paiLocals->NumElements(); k++)
				{
					psDeclaration = pcIndex->GetSymbol((size)paiLocals->GetValue(k))->GetDeclaration();
					if ((psDeclaration->uiFile == psLocation->uiFile) && (psDeclaration->iLine == psLocation->iLine) && (psLocation->iColumn < psDeclaration->iColumn) && (psLocation->iColumn > aiColumns.GetValue(k)))
					{
						aiColumns.SetValue(k, psLocation->iColumn);
						paiDest->SetValue(k, (int)i);
					}
				}
			}
			szLine.Kill();
		}
	}
	aiColumns.Kill();
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place's file and line as a key, "3:41", in pszDest (initialised).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLocal::AppendLine(SCPPIndexLocation* psLocation, CChars* pszDest)
{
	pszDest->Init();
	pszDest->Append(psLocation->uiFile);
	pszDest->Append(':');
	pszDest->Append(psLocation->iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class pcClass has a destructor.  The index keeps a
// destructor's name as its class's: a second definition of the class, its
// destructor's, in it or out of it.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedLocal::HasDestructor(CCPPIndexSymbol* pcClass)
{
	size	i;
	size	uiDefinitions;

	uiDefinitions = 0;
	for (i = 0; i < pcClass->NumLocations(); i++)
	{
		if (pcClass->GetLocation(i)->uiRole == CPPIR_Definition)
		{
			uiDefinitions++;
		}
	}
	return uiDefinitions > 1;
}
