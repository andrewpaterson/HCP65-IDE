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
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "DeadCluster.h"


#define DEAD_CLUSTER_RUN		0	//Not a candidate, or shown to be run.
#define DEAD_CLUSTER_CANDIDATE	1	//A program's function nothing run is yet known to call.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadCluster::GetName(void)
{
	return "DeadCluster";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CDeadCluster::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The program's functions are candidates; each one a reference from run
// code reaches is run, and so is each a run function calls.  The
// candidates left with a caller are reported.
//
//////////////////////////////////////////////////////////////////////////
void CDeadCluster::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	size				i;
	CMapStringInt		cNamed;

	pcIndex = pcAnalysis->GetIndex();
	maiState.Init();
	maiCalls.Init();
	mcBodyNames.Init();
	maiState.Resize(pcIndex->NumSymbols());
	maiState.SetArrayValues(DEAD_CLUSTER_RUN);
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			AddBodyName(pcSymbol, (int32)i);
			if (IsCandidate(pcAnalysis, pcIndex, pcSymbol))
			{
				maiState.SetValue(i, DEAD_CLUSTER_CANDIDATE);
			}
		}
	}

	cNamed.Init();
	CAnalysis::FindNamesInBodies(pcIndex->GetBodies(), -1, &cNamed);
	FindCalls(pcIndex, &cNamed);
	cNamed.Kill();
	MarkRun();

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if (maiState.GetValue(i) == DEAD_CLUSTER_CANDIDATE)
		{
			Report(pcAnalysis, pcIndex, (int32)i);
		}
	}
	mcBodyNames.Kill();
	maiCalls.Kill();
	maiState.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function of the program's files, with a declaration or a definition,
// that UnusedFunction would judge (but static and private ones too).
//
//////////////////////////////////////////////////////////////////////////
bool CDeadCluster::IsCandidate(CAnalysis* pcAnalysis, CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	bool				bPlaced;
	CArrayInt			aiOverrides;
	bool				bOverrides;

	if (pcFunction->mbVirtual || pcFunction->mszKey.StartsWith("main(") || CAnalysis::IsSpecialMember(pcFunction->mszKey.Text()))
	{
		return false;
	}
	bPlaced = false;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) && (psLocation->uiRole != CPPIR_Definition))
		{
			continue;
		}
		if ((psLocation->uiFlags & (CPPIF_C_LINKAGE | CPPIF_MACRO)) || !pcAnalysis->IsProgramFile(pcIndex->GetFileName(psLocation->uiFile)))
		{
			return false;
		}
		bPlaced = true;
	}
	if (!bPlaced)
	{
		return false;
	}
	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return !bOverrides;
}


//////////////////////////////////////////////////////////////////////////
//
// Each candidate's callers.  A reference outside a function, or in one
// that isn't a candidate, makes it run at once.  The index misses some
// calls, so a body naming it counts as a call from that body's function;
// from several bodies, or one whose function is unknown, it is run.
//
//////////////////////////////////////////////////////////////////////////
void CDeadCluster::FindCalls(CCPPIndex* pcIndex, CMapStringInt* pcNamed)
{
	CCPPIndexBodies*	pcBodies;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	size				j;
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	CChars				szName;
	int					iBody;
	int32				iCaller;

	pcBodies = pcIndex->GetBodies();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		if (maiState.GetValue(i) != DEAD_CLUSTER_CANDIDATE)
		{
			continue;
		}
		pcSymbol = pcIndex->GetSymbol(i);
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation) || (psLocation->iContainer == (int32)i))
			{
				continue;
			}
			AddCall(psLocation->iContainer, (int32)i);
		}

		szKey = pcSymbol->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		szName.Init(szKey, uiName, uiOpen);
		iBody = pcNamed->Get(szName.Text(), -2);
		szName.Kill();
		if (iBody == -1)
		{
			AddCall(-1, (int32)i);
		}
		else if (iBody >= 0)
		{
			szName.Init(pcBodies->GetBody((size)iBody)->szName);
			if (!szName.Equals(szKey, uiOpen))
			{
				iCaller = mcBodyNames.Get(szName.Text(), -1);
				AddCall(iCaller, (int32)i);
			}
			szName.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// iCaller calls iCalled.  A caller that isn't a candidate (-1 for none
// known) is run, so iCalled is.
//
//////////////////////////////////////////////////////////////////////////
void CDeadCluster::AddCall(int32 iCaller, int32 iCalled)
{
	if ((iCaller < 0) || (maiState.GetValue((size)iCaller) != DEAD_CLUSTER_CANDIDATE))
	{
		maiState.SetValue((size)iCalled, DEAD_CLUSTER_RUN);
	}
	else
	{
		maiCalls.Add(iCaller);
		maiCalls.Add(iCalled);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a run function calls is run, until nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CDeadCluster::MarkRun(void)
{
	bool	bChanged;
	size	i;

	do
	{
		bChanged = false;
		for (i = 0; i < maiCalls.NumElements(); i += 2)
		{
			if ((maiState.GetValue((size)maiCalls.GetValue(i)) == DEAD_CLUSTER_RUN) && (maiState.GetValue((size)maiCalls.GetValue(i + 1)) == DEAD_CLUSTER_CANDIDATE))
			{
				maiState.SetValue((size)maiCalls.GetValue(i + 1), DEAD_CLUSTER_RUN);
				bChanged = true;
			}
		}
	}
	while (bChanged);
}


//////////////////////////////////////////////////////////////////////////
//
// A dead function with callers, all dead: reported at its first
// declaration (or its definition), naming the first of its callers.  One
// with no caller is the unused checks'.
//
//////////////////////////////////////////////////////////////////////////
void CDeadCluster::Report(CAnalysis* pcAnalysis, CCPPIndex* pcIndex, int32 iFunction)
{
	CCPPIndexSymbol*	pcFunction;
	CCPPIndexSymbol*	pcCaller;
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psCallerPlace;
	SCPPIndexLocation*	psFirstPlace;
	CCPPIndexSymbol*	pcFirst;
	size				i;
	size				uiCallers;
	CArrayInt			aiCallers;
	CChars				szMessage;
	const char*			szFileName;

	aiCallers.Init();
	for (i = 0; i < maiCalls.NumElements(); i += 2)
	{
		if ((maiCalls.GetValue(i + 1) == iFunction) && (aiCallers.Find(maiCalls.GetValue(i)) == ARRAY_ELEMENT_NOT_FOUND))
		{
			aiCallers.Add(maiCalls.GetValue(i));
		}
	}
	uiCallers = aiCallers.NumElements();
	if (uiCallers == 0)
	{
		aiCallers.Kill();
		return;
	}

	pcFirst = NULL;
	psFirstPlace = NULL;
	for (i = 0; i < uiCallers; i++)
	{
		pcCaller = pcIndex->GetSymbol((size)aiCallers.GetValue(i));
		psCallerPlace = pcCaller->GetDefinition();
		if (psCallerPlace == NULL)
		{
			psCallerPlace = pcCaller->GetDeclaration();
		}
		if ((psCallerPlace != NULL) && ((psFirstPlace == NULL) || (CAnalysis::ComparePlaces(pcIndex->GetFileName(psCallerPlace->uiFile), psCallerPlace->iLine, psCallerPlace->iColumn, pcIndex->GetFileName(psFirstPlace->uiFile), psFirstPlace->iLine, psFirstPlace->iColumn) < 0)))
		{
			pcFirst = pcCaller;
			psFirstPlace = psCallerPlace;
		}
	}
	aiCallers.Kill();

	pcFunction = pcIndex->GetSymbol((size)iFunction);
	psPlace = pcFunction->GetDeclaration();
	if (psPlace == NULL)
	{
		psPlace = pcFunction->GetDefinition();
	}
	szFileName = pcIndex->GetFileName(psPlace->uiFile);
	if ((pcFirst == NULL) || !pcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}

	szMessage.Init();
	szMessage.Append(pcFunction->mszKey);
	szMessage.Append(" is called only by functions that are never run: ");
	CAnalysis::AppendPlace(pcFirst->mszKey.Text(), pcIndex->GetFileName(psFirstPlace->uiFile), psFirstPlace->iLine, &szMessage);
	CAnalysis::AppendOtherPlaces(uiCallers - 1, &szMessage);
	szMessage.Append(".  Delete them together (Safe Delete).");
	pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction's name as a body has it, its class's and its own without its
// parameters, so a body's calls are its function's.
//
//////////////////////////////////////////////////////////////////////////
void CDeadCluster::AddBodyName(CCPPIndexSymbol* pcFunction, int32 iSymbol)
{
	const char*	szKey;
	size		uiOpen;
	CChars		szName;
	int32		iFound;

	szKey = pcFunction->mszKey.Text();
	CAnalysis::FindFunctionName(szKey, &uiOpen);
	szName.Init(szKey, 0, uiOpen);
	iFound = mcBodyNames.Get(szName.Text(), -2);
	if (iFound == -2)
	{
		mcBodyNames.Put(szName.Text(), iSymbol);
	}
	else if (iFound != iSymbol)
	{
		mcBodyNames.Put(szName.Text(), -1);
	}
	szName.Kill();
}
