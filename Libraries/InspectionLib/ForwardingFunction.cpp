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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "ForwardingFunction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CForwardingFunction::GetName(void)
{
	return "ForwardingFunction";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CForwardingFunction::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each body that only forwards its parameters, whose function one place
// calls, reported at the definition with its callee and its caller.
//
//////////////////////////////////////////////////////////////////////////
void CForwardingFunction::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexBodies*	pcBodies;
	SCPPIndexBody*		psBody;
	CCPPIndexSymbol*	pcFunction;
	CCPPIndexSymbol*	pcCaller;
	CMapStringInt		cFunctions;
	CMapStringInt		cNamed;
	size				i;
	int32				iFunction;
	int32				iCaller;
	size				uiOpen;
	size				uiParameters;
	const char*			szFileName;
	CChars				szCallee;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	pcBodies = pcIndex->GetBodies();
	cFunctions.Init();
	CAnalysis::FindBodyFunctions(pcIndex, &cFunctions);
	cNamed.Init();
	CAnalysis::FindNamesInBodies(pcBodies, -1, &cNamed);
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		szFileName = pcIndex->GetFileName(psBody->uiFile);
		if (!pcAnalysis->IsAnalysed(szFileName))
		{
			continue;
		}
		iFunction = cFunctions.Get(psBody->szName.Text(), -1);
		if (iFunction < 0)
		{
			continue;
		}
		pcFunction = pcIndex->GetSymbol((size)iFunction);
		CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
		uiParameters = CAnalysis::CountParameters(pcFunction->mszKey.Text(), uiOpen);
		szCallee.Init();
		if (IsForwarding(pcBodies, psBody, uiParameters, &szCallee) && IsCandidate(pcIndex, pcFunction) && !IsNamedInSeveral(&cNamed, pcFunction) && !CAnalysis::IsConditional(szFileName, psBody))
		{
			iCaller = FindOnlyCaller(pcFunction, iFunction);
			pcCaller = (iCaller >= 0) ? pcIndex->GetSymbol((size)iCaller) : NULL;
			if (pcCaller && IsInClassOf(pcFunction, pcCaller))
			{
				szMessage.Init();
				szMessage.Append(pcFunction->mszKey);
				szMessage.Append(" only calls ");
				szMessage.Append(szCallee);
				szMessage.Append((uiParameters > 0) ? " with its parameters, and only " : ", and only ");
				szMessage.Append(pcCaller->mszKey);
				szMessage.Append(" calls it.  Inline it (Inline Function), so that ");
				szMessage.Append(pcCaller->mszKey);
				szMessage.Append(" calls ");
				szMessage.Append(szCallee);
				szMessage.Append(".");
				pcAnalysis->AddFinding(this, szFileName, psBody->iLine, psBody->iColumn, szMessage.Text());
				szMessage.Kill();
			}
		}
		szCallee.Kill();
	}
	cNamed.Kill();
	cFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody is "{ return Callee(a, b); }" or "{ Callee(a, b); }",
// its arguments each one of its uiParameters parameters once (a local of
// a body that declares nothing is a parameter), or none if it has none.  The callee, as written,
// goes in pszCallee.
//
//////////////////////////////////////////////////////////////////////////
bool CForwardingFunction::IsForwarding(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, size uiParameters, CChars* pszCallee)
{
	CArrayInt	aiArguments;
	int32		iTokens;
	int32		i;
	int32		iToken;
	const char*	szText;
	bool		bName;
	bool		bForwards;

	iTokens = (int32)psBody->maiTokens.NumElements();
	i = 1;
	if ((i < iTokens) && (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue(i)), "return") == 0))
	{
		i++;
	}
	bName = false;
	for (; i < iTokens; i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
		{
			return false;
		}
		szText = pcBodies->GetText(iToken);
		if (StringCompare(szText, "(") == 0)
		{
			break;
		}
		if (StringCompare(szText, "::") == 0)
		{
			if (!bName)
			{
				return false;
			}
			bName = false;
		}
		else if (bName || !CTextNavigation::IsWordChar(szText[0]) || ((szText[0] >= '0') && (szText[0] <= '9')))
		{
			return false;
		}
		else
		{
			bName = true;
		}
		pszCallee->Append(szText);
	}
	if (!bName || (i >= iTokens))
	{
		return false;
	}

	aiArguments.Init();
	bForwards = true;
	for (i++; (i < iTokens) && bForwards; i++)
	{
		iToken = psBody->maiTokens.GetValue(i);
		if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Local)
		{
			bForwards = (aiArguments.NumElements() == 0) && (StringCompare(pcBodies->GetText(iToken), ")") == 0);
			break;
		}
		if (aiArguments.Find(iToken) != ARRAY_ELEMENT_NOT_FOUND)
		{
			bForwards = false;
			break;
		}
		aiArguments.Add(iToken);
		i++;
		szText = (i < iTokens) ? pcBodies->GetText(psBody->maiTokens.GetValue(i)) : "";
		if (StringCompare(szText, ")") == 0)
		{
			break;
		}
		bForwards = StringCompare(szText, ",") == 0;
	}
	bForwards = bForwards && (aiArguments.NumElements() == uiParameters) && (i + 3 == iTokens);
	bForwards = bForwards && (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue(i + 1)), ";") == 0);
	aiArguments.Kill();
	return bForwards;
}


//////////////////////////////////////////////////////////////////////////
//
// Not a virtual function or an override, a special member, main, one with
// C linkage or one a macro wrote.
//
//////////////////////////////////////////////////////////////////////////
bool CForwardingFunction::IsCandidate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	CArrayInt			aiOverrides;
	bool				bOverrides;

	if (pcFunction->mbVirtual || pcFunction->mszKey.StartsWith("main(") || CAnalysis::IsSpecialMember(pcFunction->mszKey.Text()))
	{
		return false;
	}
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && (psLocation->uiFlags & (CPPIF_C_LINKAGE | CPPIF_MACRO)))
		{
			return false;
		}
	}
	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return !bOverrides;
}


//////////////////////////////////////////////////////////////////////////
//
// The function of pcFunction's one call, -1 if it has none, several, one
// outside a function, or another reference: a callback's address is taken,
// and its signature is the one its caller wants.
//
//////////////////////////////////////////////////////////////////////////
int32 CForwardingFunction::FindOnlyCaller(CCPPIndexSymbol* pcFunction, int32 iFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	int32				iCaller;
	size				uiCalls;

	iCaller = -1;
	uiCalls = 0;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation) || (psLocation->iContainer == iFunction))
		{
			continue;
		}
		if (psLocation->uiUsage != CPPUT_Call)
		{
			return -1;
		}
		uiCalls++;
		iCaller = psLocation->iContainer;
	}
	return (uiCalls == 1) ? iCaller : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether several bodies have pcFunction's name: the index may have missed
// a call.
//
//////////////////////////////////////////////////////////////////////////
bool CForwardingFunction::IsNamedInSeveral(CMapStringInt* pcNamed, CCPPIndexSymbol* pcFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	CChars		szName;
	int			iBody;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	szName.Init(szKey, uiName, uiOpen);
	iBody = pcNamed->Get(szName.Text(), -2);
	szName.Kill();
	return iBody == -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcCaller may call what pcFunction calls: pcFunction isn't a
// member, or pcCaller is a member of its class.  A member called from
// outside its class is the class's interface (a public one may pass on to
// a protected one).
//
//////////////////////////////////////////////////////////////////////////
bool CForwardingFunction::IsInClassOf(CCPPIndexSymbol* pcFunction, CCPPIndexSymbol* pcCaller)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	if (uiName == 0)
	{
		return true;
	}
	return strncmp(pcCaller->mszKey.Text(), szKey, uiName) == 0;
}
