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
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "ConstantParameter.h"


#define CONSTANT_PARAMETER_DEFAULT	"=default"	//A call that leaves the argument out: the parameter's default.
#define CONSTANT_PARAMETER_CALLS	3			//Two calls agreeing is too little: of the samples read, every real one had four or more.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantParameter::GetName(void)
{
	return "ConstantParameter";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantParameter::GetFinds(void)
{
	return "A parameter of a program's function, or of a static or private one, that every call (three or more) "
		"passes the same constant or leaves to its default.  Not a test's helper, one whose files have an `#if`, "
		"nor one a sibling in its file or its partner (`iLow`, `iHigh`) varies.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantParameter::GetDo(void)
{
	return "Remove it, with [Change Signature](refactoring/change-signature.md), and use the constant in the body.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CConstantParameter::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The candidates' calls gathered from every body, each argument kept
// while every call passes the same constant; those with three calls or more
// (CONSTANT_PARAMETER_CALLS), all of them seen, are reported.
//
//////////////////////////////////////////////////////////////////////////
void CConstantParameter::Inspect(CAnalysis* pcAnalysis)
{
	SConstantCalls*		psCalls;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();
	mcNames.Init();
	mcEnumerators.Init();
	masCalls.Init();
	mcCalls.Init();

	maiParameters.Init();
	maiFirstParameter.Init();
	mcConditional.Init();
	CAnalysis::FindEnumerators(mpcIndex, &mcEnumerators);
	IndexNames();
	IndexParameters();
	FindCalls();
	for (i = 0; i < masCalls.NumElements(); i++)
	{
		if (pcAnalysis->IsCancelled())
		{
			break;
		}
		psCalls = masCalls.Get(i);
		if ((psCalls->iCalls >= CONSTANT_PARAMETER_CALLS) && (CountCalls(mpcIndex->GetSymbol((size)psCalls->iFunction)) == psCalls->iCalls) && !IsConfigured(psCalls))
		{
			Report(pcAnalysis, psCalls);
		}
	}

	for (i = 0; i < masCalls.NumElements(); i++)
	{
		masCalls.Get(i)->aszArguments.Kill();
		masCalls.Get(i)->aiFiles.Kill();
	}
	mcConditional.Kill();
	maiFirstParameter.Kill();
	maiParameters.Kill();
	mcCalls.Kill();
	masCalls.Kill();
	mcEnumerators.Kill();
	mcNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each symbol's name: a candidate function's to it, any other's to -1, so
// a name only a candidate has is its call wherever it is written.
//
//////////////////////////////////////////////////////////////////////////
void CConstantParameter::IndexNames(void)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	CChars				szName;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		szKey = pcSymbol->mszKey.Text();
		if (pcSymbol->meKind == CPPSK_Macro)
		{
			continue;
		}
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
			szName.Init(szKey, uiName, uiOpen);
			AddName(szName.Text(), IsCandidate(pcSymbol) ? (int32)i : -1);
			szName.Kill();
		}
		else
		{
			AddName(CAnalysis::GetLocalName(pcSymbol), -1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CConstantParameter::AddName(const char* szName, int32 iFunction)
{
	if (mcNames.Get(szName, -2) == -2)
	{
		mcNames.Put(szName, iFunction);
	}
	else
	{
		mcNames.Put(szName, -1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A function with parameters, not variadic, whose signature is its own
// (CAnalysis::IsOwnSignature), not a test's (a test's helpers are
// parameterised on purpose).
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::IsCandidate(CCPPIndexSymbol* pcFunction)
{
	const char*	szKey;
	size		uiOpen;

	szKey = pcFunction->mszKey.Text();
	CAnalysis::FindFunctionName(szKey, &uiOpen);
	if ((CAnalysis::CountParameters(szKey, uiOpen) == 0) || (strstr(szKey, "...") != NULL))
	{
		return false;
	}
	return CAnalysis::IsOwnSignature(mpcIndex, pcFunction) && IsEveryCallSeen(pcFunction) && !CAnalysis::IsTestSymbol(mpcIndex, pcFunction);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the solution has every call of pcFunction: it is a program's
// (no program calls another's), static or private.  Another solution may
// call a library's public function with other values.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::IsEveryCallSeen(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	bool				bProgram;

	bProgram = true;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) && (psLocation->uiRole != CPPIR_Definition))
		{
			continue;
		}
		if (psLocation->uiFlags & (CPPIF_INTERNAL | CPPIF_PRIVATE))
		{
			return true;
		}
		if (!mpcAnalysis->IsProgramFile(mpcIndex->GetFileName(psLocation->uiFile)))
		{
			bProgram = false;
		}
	}
	return bProgram;
}


//////////////////////////////////////////////////////////////////////////
//
// Each candidate's name written in a body: a call "Name(...)" adds its
// arguments; anything else (its address taken, a call not understood)
// leaves the function out (iCalls -1).
//
//////////////////////////////////////////////////////////////////////////
void CConstantParameter::FindCalls(void)
{
	SCPPIndexBody*		psBody;
	SConstantCalls*		psCalls;
	size				i;
	int32				j;
	int32				iToken;
	int32				iFunction;
	int32				iCalls;
	const char*			szText;
	bool				bCall;

	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		for (j = 0; j < (int32)psBody->maiTokens.NumElements(); j++)
		{
			iToken = psBody->maiTokens.GetValue((size)j);
			if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
			{
				continue;
			}
			szText = mpcBodies->GetText(iToken);
			iFunction = mcNames.Get(szText, -1);
			if (iFunction < 0)
			{
				continue;
			}
			iCalls = mcCalls.Get(szText, -1);
			if (iCalls < 0)
			{
				iCalls = (int32)masCalls.NumElements();
				psCalls = masCalls.Add();
				psCalls->iFunction = iFunction;
				psCalls->iCalls = 0;
				psCalls->aszArguments.Init();
				psCalls->aiFiles.Init();
				mcCalls.Put(szText, iCalls);
			}
			psCalls = masCalls.Get((size)iCalls);
			if (psCalls->iCalls < 0)
			{
				continue;
			}
			bCall = (j + 1 < (int32)psBody->maiTokens.NumElements()) && (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)j + 1)), "(") == 0);
			bCall = bCall && ((j == 0) || (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)j - 1)), "&") != 0));
			if (!bCall || !AddCall(psBody, j, psCalls))
			{
				psCalls->iCalls = -1;
			}
			else if (psCalls->aiFiles.Find((int32)psBody->uiFile) == ARRAY_ELEMENT_NOT_FOUND)
			{
				psCalls->aiFiles.Add((int32)psBody->uiFile);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The call whose name is psBody's token iName: its arguments, split at the
// commas outside brackets, merged into psCalls.  An argument that isn't a
// constant, or differs from what an earlier call passed, is cleared; one
// left out is the parameter's default.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::AddCall(SCPPIndexBody* psBody, int32 iName, SConstantCalls* psCalls)
{
	CArrayChars		aszArguments;
	CChars			szArgument;
	int32			iTokens;
	int32			i;
	int32			iFirst;
	int32			iDepth;
	const char*		szText;
	size			k;
	int32			iValue;
	CCPPIndexSymbol*	pcFunction;
	size			uiOpen;
	size			uiParameters;

	iTokens = (int32)psBody->maiTokens.NumElements();
	aszArguments.Init();
	iDepth = 0;
	iFirst = iName + 2;
	for (i = iFirst; i < iTokens; i++)
	{
		szText = mpcBodies->GetText(psBody->maiTokens.GetValue((size)i));
		if ((StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0) || (StringCompare(szText, "{") == 0))
		{
			iDepth++;
		}
		else if ((iDepth > 0) && ((StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0) || (StringCompare(szText, "}") == 0)))
		{
			iDepth--;
		}
		else if ((iDepth == 0) && ((StringCompare(szText, ",") == 0) || (StringCompare(szText, ")") == 0)))
		{
			if ((i > iFirst) || (StringCompare(szText, ",") == 0))
			{
				szArgument.Init();
				iValue = CAnalysis::FindConstant(mpcBodies, psBody, iFirst, i, &mcEnumerators);
				for (k = (size)iValue; (iValue >= 0) && (k < (size)i); k++)
				{
					szArgument.Append(mpcBodies->GetText(psBody->maiTokens.GetValue(k)));
				}
				aszArguments.Add(szArgument.Text());
				szArgument.Kill();
			}
			iFirst = i + 1;
			if (StringCompare(szText, ")") == 0)
			{
				break;
			}
		}
	}
	if (i >= iTokens)
	{
		aszArguments.Kill();
		return false;
	}

	pcFunction = mpcIndex->GetSymbol((size)psCalls->iFunction);
	CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	uiParameters = CAnalysis::CountParameters(pcFunction->mszKey.Text(), uiOpen);
	while (aszArguments.NumElements() < uiParameters)
	{
		aszArguments.Add(CONSTANT_PARAMETER_DEFAULT);
	}
	if (psCalls->iCalls == 0)
	{
		psCalls->aszArguments.Copy(&aszArguments);
	}
	else if (aszArguments.NumElements() != psCalls->aszArguments.NumElements())
	{
		aszArguments.Kill();
		return false;
	}
	else
	{
		for (k = 0; k < aszArguments.NumElements(); k++)
		{
			if (StringCompare(psCalls->aszArguments.GetText(k), aszArguments.GetText(k)) != 0)
			{
				psCalls->aszArguments.Get(k)->Set("");
			}
		}
	}
	psCalls->iCalls++;
	aszArguments.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many calls the index has of pcFunction, -1 if it has any other
// reference (its address taken, a name outside a body).
//
//////////////////////////////////////////////////////////////////////////
int32 CConstantParameter::CountCalls(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	int32				iCalls;

	iCalls = 0;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation))
		{
			continue;
		}
		if (psLocation->uiUsage != CPPUT_Call)
		{
			return -1;
		}
		iCalls++;
	}
	return iCalls;
}


//////////////////////////////////////////////////////////////////////////
//
// Each argument every call passes the same, at the function's first
// declaration (or its definition).
//
//////////////////////////////////////////////////////////////////////////
void CConstantParameter::Report(CAnalysis* pcAnalysis, SConstantCalls* psCalls)
{
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psPlace;
	const char*			szFileName;
	const char*			szValue;
	size				k;
	size				uiOpen;
	size				uiParameters;
	CChars				szMessage;
	CChars				szParameter;
	const char*			szName;

	pcFunction = mpcIndex->GetSymbol((size)psCalls->iFunction);
	psPlace = CAnalysis::GetFirstPlace(pcFunction);
	if (psPlace == NULL)
	{
		return;
	}
	szFileName = mpcIndex->GetFileName(psPlace->uiFile);
	if (!pcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}
	CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	uiParameters = CAnalysis::CountParameters(pcFunction->mszKey.Text(), uiOpen);
	for (k = 0; (k < psCalls->aszArguments.NumElements()) && (k < uiParameters); k++)
	{
		szValue = psCalls->aszArguments.GetText(k);
		if (szValue[0] == '\0')
		{
			continue;
		}
		szParameter.Init();
		szName = GetParameterName(psCalls->iFunction, k);
		if (szName)
		{
			szParameter.Append(szName);
		}
		else
		{
			szParameter.Append((int)(k + 1));
		}
		if (szName && (IsSiblingVaried(psCalls, szName) || IsPartnerVaried(psCalls, szName)))
		{
			szParameter.Kill();
			continue;
		}
		szMessage.Init();
		szMessage.Append("Every call of ");
		szMessage.Append(pcFunction->mszKey);
		szMessage.Append(" (");
		szMessage.Append(psCalls->iCalls);
		if (StringCompare(szValue, CONSTANT_PARAMETER_DEFAULT) == 0)
		{
			szMessage.Append(") leaves out its parameter ");
			szMessage.Append(szParameter);
			szMessage.Append(", so it is always its default.  Remove the parameter and use its default in the body (Change Signature).");
		}
		else
		{
			szMessage.Append(") passes ");
			szMessage.Append(szValue);
			szMessage.Append(" as its parameter ");
			szMessage.Append(szParameter);
			szMessage.Append(".  Remove the parameter and use ");
			szMessage.Append(szValue);
			szMessage.Append(" in the body (Change Signature).");
		}
		pcAnalysis->AddFinding(this, szFileName, psPlace->iLine, psPlace->iColumn, szMessage.Text());
		szMessage.Kill();
		szParameter.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each function's parameters in order, from its definition's (the
// parameters a definition declares have it as their container).
//
//////////////////////////////////////////////////////////////////////////
void CConstantParameter::IndexParameters(void)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiCounts;
	CArrayInt			aiPlaces;
	size				i;
	size				j;
	int32				iFunction;
	int32				iAt;
	int32				iSlot;
	SCPPIndexLocation*	psOther;

	maiFirstParameter.Resize(mpcIndex->NumSymbols());
	maiFirstParameter.SetArrayValues(-1);
	aiCounts.Init();
	aiCounts.Resize(mpcIndex->NumSymbols());
	aiCounts.SetArrayValues(0);
	aiPlaces.Init();
	aiPlaces.Resize(mpcIndex->NumSymbols());
	aiPlaces.SetArrayValues(-1);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (pcSymbol->meKind != CPPSK_Parameter)
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Declaration) && (psLocation->iContainer >= 0))
			{
				aiCounts.SetValue((size)psLocation->iContainer, aiCounts.GetValue((size)psLocation->iContainer) + 1);
				aiPlaces.SetValue(i, (int32)j);
				break;
			}
		}
	}
	iAt = 0;
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (aiCounts.GetValue(i) > 0)
		{
			maiFirstParameter.SetValue(i, iAt);
			iAt += aiCounts.GetValue(i);
		}
	}
	maiParameters.Resize((size)iAt);
	maiParameters.SetArrayValues(-1);
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (aiPlaces.GetValue(i) < 0)
		{
			continue;
		}
		psLocation = mpcIndex->GetSymbol(i)->GetLocation((size)aiPlaces.GetValue(i));
		iFunction = psLocation->iContainer;
		iAt = maiFirstParameter.GetValue((size)iFunction);
		for (iSlot = iAt; maiParameters.GetValue((size)iSlot) >= 0; iSlot++)
		{
			psOther = mpcIndex->GetSymbol((size)maiParameters.GetValue((size)iSlot))->GetLocation((size)aiPlaces.GetValue((size)maiParameters.GetValue((size)iSlot)));
			if ((psLocation->iLine < psOther->iLine) || ((psLocation->iLine == psOther->iLine) && (psLocation->iColumn < psOther->iColumn)))
			{
				break;
			}
		}
		for (j = (size)(iAt + aiCounts.GetValue((size)iFunction) - 1); j > (size)iSlot; j--)
		{
			maiParameters.SetValue(j, maiParameters.GetValue(j - 1));
		}
		maiParameters.SetValue((size)iSlot, (int32)i);
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (maiFirstParameter.GetValue(i) >= 0)
		{
			maiFirstParameter.SetValue(i, maiFirstParameter.GetValue(i) | (aiCounts.GetValue(i) << 20));
		}
	}
	aiPlaces.Kill();
	aiCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The name of iFunction's parameter uiParameter (from 0), NULL if its
// definition doesn't name it.
//
//////////////////////////////////////////////////////////////////////////
const char* CConstantParameter::GetParameterName(int32 iFunction, size uiParameter)
{
	int32	iFirst;
	int32	iCount;

	iFirst = maiFirstParameter.GetValue((size)iFunction);
	if (iFirst < 0)
	{
		return NULL;
	}
	iCount = iFirst >> 20;
	iFirst &= 0xFFFFF;
	if ((int32)uiParameter >= iCount)
	{
		return NULL;
	}
	return CAnalysis::GetLocalName(mpcIndex->GetSymbol((size)maiParameters.GetValue((size)(iFirst + (int32)uiParameter))));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another function declared in psCalls' function's file has a
// parameter named szParameter that its calls pass different values or no
// constant: one of a family (an instruction's encoders, each a field).
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::IsSiblingVaried(SConstantCalls* psCalls, const char* szParameter)
{
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psOtherPlace;
	SConstantCalls*		psOther;
	CCPPIndexSymbol*	pcOther;
	const char*			szName;
	size				i;
	size				k;

	psPlace = mpcIndex->GetSymbol((size)psCalls->iFunction)->GetDeclaration();
	if (psPlace == NULL)
	{
		psPlace = mpcIndex->GetSymbol((size)psCalls->iFunction)->GetDefinition();
	}
	for (i = 0; i < masCalls.NumElements(); i++)
	{
		psOther = masCalls.Get(i);
		if ((psOther == psCalls) || (psOther->iCalls <= 0))
		{
			continue;
		}
		pcOther = mpcIndex->GetSymbol((size)psOther->iFunction);
		psOtherPlace = CAnalysis::GetFirstPlace(pcOther);
		if ((psOtherPlace == NULL) || (psPlace == NULL) || (psOtherPlace->uiFile != psPlace->uiFile))
		{
			continue;
		}
		for (k = 0; k < psOther->aszArguments.NumElements(); k++)
		{
			szName = GetParameterName(psOther->iFunction, k);
			if (szName && (StringCompare(szName, szParameter) == 0) && (psOther->aszArguments.GetText(k)[0] == '\0'))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szParameter's partner (iLow's iHigh, eFirst's eSecond, iX1's
// iX2) is a parameter of the same function that the calls vary.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::IsPartnerVaried(SConstantCalls* psCalls, const char* szParameter)
{
	static const char*	aszPairs[] = { "Low", "High", "Min", "Max", "First", "Second", "Source", "Destination", "Left", "Right", "Start", "End", "From", "To", "Width", "Height", "Expected", "Actual", "1", "2", "X", "Y", NULL };
	size				uiLength;
	size				uiSuffix;
	size				i;
	size				k;
	CChars				szPartner;
	const char*			szName;
	bool				bVaried;

	uiLength = StrLen(szParameter);
	bVaried = false;
	for (i = 0; aszPairs[i] && !bVaried; i++)
	{
		uiSuffix = StrLen(aszPairs[i]);
		if ((uiSuffix >= uiLength) || (StringCompare(szParameter + uiLength - uiSuffix, aszPairs[i]) != 0))
		{
			continue;
		}
		szPartner.Init(szParameter, 0, uiLength - uiSuffix);
		szPartner.Append(aszPairs[i ^ 1]);
		for (k = 0; k < psCalls->aszArguments.NumElements(); k++)
		{
			szName = GetParameterName(psCalls->iFunction, k);
			if (szName && szPartner.Equals(szName) && (psCalls->aszArguments.GetText(k)[0] == '\0'))
			{
				bVaried = true;
			}
		}
		szPartner.Kill();
	}
	return bVaried;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psCalls' function's files, or its calls', have an #if: under
// another configuration a call may be compiled out, or another compiled
// in (CAnalysis::HasConditional).
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::IsConfigured(SConstantCalls* psCalls)
{
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psLocation;
	size				i;

	pcFunction = mpcIndex->GetSymbol((size)psCalls->iFunction);
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && HasConditional(mpcIndex->GetFileName(psLocation->uiFile)))
		{
			return true;
		}
	}
	for (i = 0; i < psCalls->aiFiles.NumElements(); i++)
	{
		if (HasConditional(mpcIndex->GetFileName((size)psCalls->aiFiles.GetValue(i))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// CAnalysis::HasConditional, each file read once.
//
//////////////////////////////////////////////////////////////////////////
bool CConstantParameter::HasConditional(const char* szFileName)
{
	int32	iConditional;

	iConditional = mcConditional.Get(szFileName, -1);
	if (iConditional < 0)
	{
		iConditional = CAnalysis::HasConditional(szFileName) ? 1 : 0;
		mcConditional.Put(szFileName, iConditional);
	}
	return iConditional == 1;
}
