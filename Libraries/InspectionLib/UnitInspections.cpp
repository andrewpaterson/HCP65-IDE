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
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "CppCompilerLib/CPPSyntaxTree.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "Analysis.h"
#include "IntegerWidth.h"
#include "FlowGraph.h"
#include "UninitialisedLocal.h"
#include "KillPaths.h"
#include "DeadStore.h"
#include "UnguardedParameter.h"
#include "UnboundedIndex.h"
#include "UnitInspections.h"


//Every function definition with a body in a unit's tree, but those a function's body has (a lambda's, a local
//class's): the flows within a function look at each once.
class CUnitFunctionFinder : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcFunctions;

	void	Visit(CCPPSyntax* pcChild) override
	{
		CCPPSyntaxFunctionDefinition*	pcFunction;

		if (pcChild->GetKind() == CPPS_FunctionDefinition)
		{
			pcFunction = (CCPPSyntaxFunctionDefinition*)pcChild;
			if ((pcFunction->meBody == CPPFB_Body) && pcFunction->mpcBody)
			{
				apcFunctions.Add(pcChild);
			}
			return;
		}
		pcChild->VisitFields(this);
	}
};


//The one the indexes are given: it keeps nothing.
static CUnitInspections	gcUnitInspections;


//////////////////////////////////////////////////////////////////////////
//
// The checks of a unit gathered into pcDest (CCPPIndexUnitChecks).
//
//////////////////////////////////////////////////////////////////////////
void CUnitInspections::CheckUnit(CCPPTokeniser* pcTokeniser, CCPPSyntaxTree* pcTree, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CCPPIndexedFiles* pcIndexed)
{
	CUnitFunctionFinder				cFinder;
	CCPPSyntaxFunctionDefinition*	pcFunction;
	CArrayKillBodies				asBodies;
	CSourceFile*					pcFile;
	int32							iLine;
	int32							iColumn;
	size							i;

	CIntegerWidth::CheckUnit(pcTokeniser, pcPass, pcDest, pcIndexed);
	if ((pcTree == NULL) || (pcTree->GetRoot() == NULL) || (pcPass == NULL))
	{
		return;
	}

	cFinder.apcFunctions.Init();
	cFinder.Visit(pcTree->GetRoot());
	asBodies.Init();
	CKillPathsFlow::FindKillBodies(pcTokeniser, &asBodies);
	for (i = 0; i < cFinder.apcFunctions.NumElements(); i++)
	{
		pcFunction = (CCPPSyntaxFunctionDefinition*)cFinder.apcFunctions.GetPtr(i);
		if (!FindPlace(pcTokeniser, pcFunction->miFirstToken, &pcFile, &iLine, &iColumn))
		{
			continue;
		}
		if (pcIndexed && pcIndexed->IsIndexed(pcFile))
		{
			continue;
		}
		CheckFunction(pcFunction, pcTokeniser, pcPass, pcDest, &asBodies);
	}
	asBodies.Kill();
	cFinder.apcFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The flows within a function over its body's graph: UninitialisedLocal
// and KillPaths.  A body with a statement the parser skipped isn't
// looked at, as a path through it isn't known.
//
//////////////////////////////////////////////////////////////////////////
void CUnitInspections::CheckFunction(CCPPSyntaxFunctionDefinition* pcFunction, CCPPTokeniser* pcTokeniser, CCPPSemanticPass* pcPass, CCPPIndexUnit* pcDest, CArrayKillBodies* pasBodies)
{
	CFlowGraph					cGraph;
	CUninitialisedLocalFlow		cUninitialised;
	CKillPathsFlow				cKillPaths;
	CDeadStoreFlow				cDeadStore;
	CUnguardedParameterFlow		cUnguarded;
	SLocalFlowUnit				sUnit;

	sUnit.pcTokeniser = pcTokeniser;
	sUnit.pcPass = pcPass;
	sUnit.pcDest = pcDest;
	CUnguardedParameterFlow::FindPasses(pcFunction, &sUnit);
	CUnboundedIndex::CheckFunction(pcFunction, pcTokeniser, pcDest);
	if (!cGraph.Init(pcFunction, pcTokeniser) || cGraph.IsSkipped())
	{
		cGraph.Kill();
		return;
	}

	cUninitialised.Init(&cGraph, &sUnit, "UninitialisedLocal", 1, true, false, LOCAL_FLOW_CONDITIONS);
	if (cUninitialised.NumLocals() > 0)
	{
		cUninitialised.Solve();
		cUninitialised.Report();
	}
	cUninitialised.Kill();

	cKillPaths.SetKillName(pcTokeniser->GetIdentifierID("Kill"), pasBodies);
	cKillPaths.Init(&cGraph, &sUnit, "KillPaths", 3, true, false, LOCAL_FLOW_CONDITIONS);
	if (cKillPaths.NumLocals() > 0)
	{
		cKillPaths.Solve();
		cKillPaths.Report();
	}
	cKillPaths.Kill();

	cDeadStore.Init(&cGraph, &sUnit);
	if (cDeadStore.NumLocals() > 0)
	{
		cDeadStore.Solve();
		cDeadStore.Report();
	}
	cDeadStore.Kill();

	cUnguarded.Init(&cGraph, &sUnit);
	if (cUnguarded.NumLocals() > 0)
	{
		cUnguarded.Solve();
		cUnguarded.Report();
	}
	cUnguarded.Kill();
	cGraph.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the token at iToken is in its file, 0 based; one a macro's
// expansion made is where the outermost macro was used, as the
// compiler's "at" says (a header's macro is the unit's that uses it).
// False if it is in no file.
//
//////////////////////////////////////////////////////////////////////////
bool CUnitInspections::FindPlace(CCPPTokeniser* pcTokeniser, int iToken, CSourceFile** ppcFile, int32* piLine, int32* piColumn)
{
	SPreprocessedToken*	psSource;
	SPreprocessedToken	sUse;

	if ((iToken < 0) || ((size)iToken >= pcTokeniser->NumTokens()))
	{
		return false;
	}
	psSource = pcTokeniser->GetSource(pcTokeniser->Get((size)iToken));
	if (psSource == NULL)
	{
		return false;
	}
	if ((psSource->iExpansion >= 0) && CCPPIndex::GetMacroUse(pcTokeniser, psSource, &sUse))
	{
		psSource = &sUse;
	}
	*ppcFile = psSource->pcFile;
	*piLine = psSource->iLine;
	*piColumn = psSource->iColumn;
	return *ppcFile != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding of szCheck at the token at iToken, kept in pcDest.
//
//////////////////////////////////////////////////////////////////////////
void CUnitInspections::AddFindingAt(CCPPTokeniser* pcTokeniser, int iToken, const char* szCheck, const char* szMessage, CCPPIndexUnit* pcDest)
{
	CSourceFile*	pcFile;
	int32			iLine;
	int32			iColumn;

	if (FindPlace(pcTokeniser, iToken, &pcFile, &iLine, &iColumn))
	{
		pcDest->AddFinding(pcFile, iLine, iColumn, szCheck, szMessage);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The findings the index keeps named as pcInspection is, in the analysed
// files, added to the run.
//
//////////////////////////////////////////////////////////////////////////
void CUnitInspections::ReportFindings(CInspection* pcInspection, CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	SCPPIndexFinding*	psFinding;
	const char*			szFileName;
	size				i;

	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumFindings(); i++)
	{
		psFinding = pcIndex->GetFinding(i);
		if (!psFinding->szCheck.Equals(pcInspection->GetName()))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psFinding->uiFile);
		if ((szFileName != NULL) && pcAnalysis->IsAnalysed(szFileName))
		{
			pcInspection->AddUnitFinding(pcAnalysis, psFinding, szFileName);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CUnitInspections* GetUnitInspections(void)
{
	return &gcUnitInspections;
}
