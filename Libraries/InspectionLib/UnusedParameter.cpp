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
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedParameter::GetFinds(void)
{
	return "A parameter of a function's definition that the body never names.  Not a virtual function's or an "
		"override's; one whose address is taken; `main`'s; one of an overload with as many parameters (its type "
		"chooses the overload); or one of a member whose name and parameters another class has too, whose "
		"definition uses that parameter (a template or macro calls them all alike, as `Load(CFileReader*)`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedParameter::GetDo(void)
{
	return "Remove it, with [Change Signature](refactoring/change-signature.md).";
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
	CCPPIndex*				pcIndex;
	CCPPIndexSymbol*		pcSymbol;
	CCPPIndexSymbol*		pcFunction;
	SCPPIndexLocation*		psDeclaration;
	SDefinitionParameter*		psParameter;
	size					i;
	CArrayDefinitionParameters	asParameters;
	CMapStringInt			cShapes;
	CMapStringInt			cUsedPositions;
	CChars					szMessage;

	pcIndex = pcAnalysis->GetIndex();
	asParameters.Init();
	CAnalysis::FindDefinitionParameters(pcIndex, &asParameters);
	cShapes.Init();
	cUsedPositions.Init();
	CountShapes(pcIndex, &cShapes);
	FindUsedPositions(pcIndex, &asParameters, &cUsedPositions);
	for (i = 0; i < asParameters.NumElements(); i++)
	{
		psParameter = asParameters.Get(i);
		if (!IsCandidate(pcAnalysis, psParameter))
		{
			continue;
		}
		pcSymbol = pcIndex->GetSymbol((size)psParameter->iSymbol);
		pcFunction = pcIndex->GetSymbol((size)psParameter->iFunction);
		if (IsSharedShape(&cShapes, &cUsedPositions, pcFunction, psParameter->iPosition) || pcAnalysis->IsNamedUnseen(pcSymbol, pcFunction))
		{
			//(Named in a unit that didn't parse with its function: a definition there may use it.)
			continue;
		}
		psDeclaration = pcSymbol->GetDeclaration();
		szMessage.Init("Parameter ");
		szMessage.Append(CAnalysis::GetLocalName(pcSymbol));
		szMessage.Append(" of ");
		szMessage.Append(pcFunction->mszKey);
		szMessage.Append(" is never used.  Remove it (Change Signature).");
		pcAnalysis->AddFinding(this, pcIndex->GetFileName(psDeclaration->uiFile), psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), IF_RemoveParameter, pcFunction->mszKey.Text(), psParameter->iPosition);
		szMessage.Kill();
	}
	cUsedPositions.Kill();
	cShapes.Kill();
	asParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter is one to report: unused, in a file analysed, its
// signature not fixed.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedParameter::IsCandidate(CAnalysis* pcAnalysis, SDefinitionParameter* psParameter)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;

	pcIndex = pcAnalysis->GetIndex();
	pcSymbol = pcIndex->GetSymbol((size)psParameter->iSymbol);
	psDeclaration = pcSymbol->GetDeclaration();
	return !(psDeclaration->uiFlags & CPPIF_MACRO) && pcAnalysis->IsAnalysed(pcIndex->GetFileName(psDeclaration->uiFile)) && (CAnalysis::GetUses(pcSymbol, -1) == 0) && !CAnalysis::IsSignatureFixed(pcIndex, pcIndex->GetSymbol((size)psParameter->iFunction));
}


//////////////////////////////////////////////////////////////////////////
//
// The functions' overload shapes counted (pcDest): each function adds one
// to its overloads' ("CFoo::Make/2": its name with as many parameters).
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
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For each member signature ("::Load(CFileReader*)"), the positions of the
// parameters some definition of it uses, as bits (pcDest).  A position
// past the 31st isn't counted.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedParameter::FindUsedPositions(CCPPIndex* pcIndex, CArrayDefinitionParameters* pasParameters, CMapStringInt* pcDest)
{
	SDefinitionParameter*	psParameter;
	CChars				szShape;
	size				i;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		if ((psParameter->iPosition >= 31) || (CAnalysis::GetUses(pcIndex->GetSymbol((size)psParameter->iSymbol), -1) == 0))
		{
			continue;
		}
		if (AppendSignatureShape(pcIndex->GetSymbol((size)psParameter->iFunction), &szShape))
		{
			pcDest->Put(szShape.Text(), pcDest->Get(szShape.Text(), 0) | (1 << psParameter->iPosition));
		}
		szShape.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's parameter at iPosition is another's too: an overload
// with as many parameters is chosen by their types (CObjectsGuard(const
// void*) beside CObjectsGuard(const CObjects*)), and a member's signature
// another class has, which uses that parameter, is a template's or a
// macro's contract (Load(CFileReader*)).  Another class's that doesn't use
// it either is no reason to keep it.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedParameter::IsSharedShape(CMapStringInt* pcShapes, CMapStringInt* pcUsedPositions, CCPPIndexSymbol* pcFunction, int32 iPosition)
{
	CChars	szShape;
	bool	bShared;

	AppendOverloadShape(pcFunction, &szShape);
	bShared = pcShapes->Get(szShape.Text(), 0) > 1;
	szShape.Kill();
	if (bShared || (iPosition >= 31))
	{
		return bShared;
	}
	if (AppendSignatureShape(pcFunction, &szShape))
	{
		bShared = (pcUsedPositions->Get(szShape.Text(), 0) & (1 << iPosition)) != 0;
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

