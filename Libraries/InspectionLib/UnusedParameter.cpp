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
#include "BaseLib/ArrayInt.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "UnusedParameter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedParameter::GetName(void)
{
	return "UnusedParameter";
}


//////////////////////////////////////////////////////////////////////////
//
// New: Review until a sample of its findings has been read.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedParameter::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each parameter of a function's definition, in a file analysed, that
// nothing in the function names.  A parameter in a declaration that isn't
// a definition has no container, or its class.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedParameter::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	size				i;
	CArrayInt			aiParameters;
	CMapStringInt		cShapes;
	CChars				szMessage;

	pcIndex = pcAnalysis->GetIndex();
	aiParameters.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Parameter) || (pcSymbol->mszKey.Text()[0] != '@'))
		{
			continue;
		}
		psDeclaration = pcSymbol->GetDeclaration();
		if (!psDeclaration || (psDeclaration->uiFlags & CPPIF_MACRO) || (psDeclaration->iContainer < 0))
		{
			continue;
		}
		pcFunction = pcIndex->GetSymbol((size)psDeclaration->iContainer);
		if (IsCPPFunctionKind(pcFunction->meKind) && pcAnalysis->IsAnalysed(pcIndex->GetFileName(psDeclaration->uiFile)) && (CAnalysis::GetUses(pcSymbol, -1) == 0) && !IsInFunctionType(pcSymbol, pcFunction) && !IsSignatureFixed(pcIndex, pcFunction))
		{
			aiParameters.Add((int)i);
		}
	}

	cShapes.Init();
	if (aiParameters.NumElements() > 0)
	{
		CountShapes(pcIndex, &cShapes);
	}
	for (i = 0; i < aiParameters.NumElements(); i++)
	{
		pcSymbol = pcIndex->GetSymbol((size)aiParameters.GetValue(i));
		psDeclaration = pcSymbol->GetDeclaration();
		pcFunction = pcIndex->GetSymbol((size)psDeclaration->iContainer);
		if (IsSharedShape(&cShapes, pcFunction))
		{
			continue;
		}
		szFileName = pcIndex->GetFileName(psDeclaration->uiFile);
		szMessage.Init("Parameter ");
		szMessage.Append(CAnalysis::GetLocalName(pcSymbol));
		szMessage.Append(" of ");
		szMessage.Append(pcFunction->mszKey);
		szMessage.Append(" is never used.  Remove it (Change Signature).");
		pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	cShapes.Kill();
	aiParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The functions' shapes counted (pcDest): each function adds one to its
// overloads' ("CFoo::Make/2": its name with as many parameters) and, a
// member, to its signature's ("Load(CFileReader*)": its name and
// parameters in any class).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedParameter::CountShapes(CCPPIndex* pcIndex, CMapStringInt* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	CChars				szShape;
	size				i;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		AppendOverloadShape(pcSymbol, &szShape);
		pcDest->Put(szShape.Text(), pcDest->Get(szShape.Text(), 0) + 1);
		szShape.Kill();
		if (AppendSignatureShape(pcSymbol, &szShape))
		{
			pcDest->Put(szShape.Text(), pcDest->Get(szShape.Text(), 0) + 1);
		}
		szShape.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's parameters are another's too: an overload with as
// many parameters is chosen by their types (CObjectsGuard(const void*)
// beside CObjectsGuard(const CObjects*)), and a member's signature that
// another class has is a template's or a macro's contract
// (Load(CFileReader*)).
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedParameter::IsSharedShape(CMapStringInt* pcShapes, CCPPIndexSymbol* pcFunction)
{
	CChars	szShape;
	bool	bShared;

	AppendOverloadShape(pcFunction, &szShape);
	bShared = pcShapes->Get(szShape.Text(), 0) > 1;
	szShape.Kill();
	if (!bShared && AppendSignatureShape(pcFunction, &szShape))
	{
		bShared = pcShapes->Get(szShape.Text(), 0) > 1;
	}
	szShape.Kill();
	return bShared;
}


//////////////////////////////////////////////////////////////////////////
//
// "CFoo::Make/2" in pszDest (initialised).
//
//////////////////////////////////////////////////////////////////////////
void CUnusedParameter::AppendOverloadShape(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	size	uiOpen;

	CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	pszDest->Init();
	pszDest->Append(pcFunction->mszKey.Text(), (int)uiOpen);
	pszDest->Append('/');
	pszDest->Append((uint32)CAnalysis::CountParameters(pcFunction->mszKey.Text(), uiOpen));
}


//////////////////////////////////////////////////////////////////////////
//
// A member's "::Load(CFileReader*)" in pszDest (initialised); false for a
// free function.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedParameter::AppendSignatureShape(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	size	uiOpen;
	size	uiName;

	uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	pszDest->Init("::");
	pszDest->Append(&pcFunction->mszKey.Text()[uiName]);
	return uiName > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcParameter names a parameter of a function type in one of
// pcFunction's parameters, void (M::*)(int x, int y): its name is in the
// function's key, which has only types but for those.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedParameter::IsInFunctionType(CCPPIndexSymbol* pcParameter, CCPPIndexSymbol* pcFunction)
{
	const char*	szName;
	const char*	szKey;
	const char*	szFound;
	size		uiLength;

	szName = CAnalysis::GetLocalName(pcParameter);
	uiLength = strlen(szName);
	szKey = pcFunction->mszKey.Text();
	for (szFound = strstr(szKey, szName); szFound; szFound = strstr(szFound + 1, szName))
	{
		if (((szFound == szKey) || !CTextNavigation::IsWordChar(szFound[-1])) && !CTextNavigation::IsWordChar(szFound[uiLength]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something else sets pcFunction's parameters: it is virtual or
// overrides or is overridden, its address is taken (a reference that
// isn't a call: a function pointer's type is its signature), or it is
// main.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedParameter::IsSignatureFixed(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiOverrides;
	bool				bOverrides;
	size				i;

	if (pcFunction->mbVirtual || pcFunction->mszKey.StartsWith("main("))
	{
		return true;
	}
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Call) && (psLocation->uiUsage != CPPUT_Documentation))
		{
			return true;
		}
	}
	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return bOverrides;
}

