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

#include "BaseLib/FileUtil.h"
#include "BaseLib/Chars.h"
#include "Analysis.h"
#include "EnumFactScatter.h"


//////////////////////////////////////////////////////////////////////////
//
// Two bodies by where they are (pvContext is the index).
//
//////////////////////////////////////////////////////////////////////////
static int CompareEnumFactBodies(const void* pvLeft, const void* pvRight, void* pvContext)
{
	CCPPIndex*		pcIndex;
	SCPPIndexBody*	psLeft;
	SCPPIndexBody*	psRight;

	pcIndex = (CCPPIndex*)pvContext;
	psLeft = pcIndex->GetBodies()->GetBody((size)*((int*)pvLeft));
	psRight = pcIndex->GetBodies()->GetBody((size)*((int*)pvRight));
	return CAnalysis::ComparePlaces(pcIndex->GetFileName(psLeft->uiFile), psLeft->iLine, psLeft->iColumn, pcIndex->GetFileName(psRight->uiFile), psRight->iLine, psRight->iColumn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CEnumFactScatter::GetName(void)
{
	return "EnumFactScatter";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CEnumFactScatter::GetFinds(void)
{
	return "An enum whose values' facts are written in four or more functions outside its own files (those of its "
		"file's name): `switch`es on it whose cases return or set something that calls nothing (a size, a name, "
		"another value), or `||` chains of its values.  Not an enum that is mostly a result, one that more "
		"functions return than fields, locals, parameters, globals and aliases declare together "
		"([`ETristate`]).  It is listed once, at the enum.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CEnumFactScatter::GetDo(void)
{
	return "Keep the facts beside the enum, in a table or functions of it, and use them there.";
}


//////////////////////////////////////////////////////////////////////////
//
// Repeated switches are often how a compiler is written: Review.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CEnumFactScatter::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each body's enums, then each enum's bodies outside its files.  The
// tests are in order of body.
//
//////////////////////////////////////////////////////////////////////////
void CEnumFactScatter::Inspect(CAnalysis* pcAnalysis)
{
	CArrayInt	aiEnumBodies;	//Pairs: an enum's symbol, a body.
	CArrayInt	aiBodies;
	size		i;
	size		j;
	int32		iEnum;

	mpcAnalysis = pcAnalysis;
	mcTests.Init(pcAnalysis->GetIndex());
	aiEnumBodies.Init();
	i = 0;
	while (i < mcTests.NumTests())
	{
		for (j = i; (j < mcTests.NumTests()) && (mcTests.GetTest(j)->iBody == mcTests.GetTest(i)->iBody); j++)
		{
		}
		AddBodyFacts(i, j, &aiEnumBodies);
		i = j;
	}

	aiBodies.Init();
	while (aiEnumBodies.NumElements() > 0)
	{
		iEnum = aiEnumBodies.GetValue(0);
		aiBodies.ReInit();
		j = 0;
		for (i = 0; i < aiEnumBodies.NumElements(); i += 2)
		{
			if (aiEnumBodies.GetValue(i) == iEnum)
			{
				aiBodies.Add(aiEnumBodies.GetValue(i + 1));
			}
			else
			{
				aiEnumBodies.SetValue(j, aiEnumBodies.GetValue(i));
				aiEnumBodies.SetValue(j + 1, aiEnumBodies.GetValue(i + 1));
				j += 2;
			}
		}
		aiEnumBodies.SetUsedElements(j);
		Report(iEnum, &aiBodies);
	}
	aiBodies.Kill();
	aiEnumBodies.Kill();
	mcTests.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The enums a body's tests (uiFirst to before uiEnd, all one body's)
// state facts of, outside the enum's files: two or more case groups that
// each return or assign an expression calling nothing (a switch of
// facts, not of work), or a chain testing two or more of its values (a
// set of them).
//
//////////////////////////////////////////////////////////////////////////
void CEnumFactScatter::AddBodyFacts(size uiFirst, size uiEnd, CArrayInt* paiEnumBodies)
{
	CArrayInt			aiEnums;	//Each enum the body has a fact of, once.
	CArrayInt			aiFacts;	//Its fact case groups, by enum.
	CArrayInt			aiChains;	//Its chains of two or more of an enum's values, by enum.
	size				i;
	size				uiEnum;
	int32				j;
	SValueTest*			psTest;
	int32				iEnum;
	int32				iValues;
	CCPPIndex*			pcIndex;
	const char*			szFile;
	SCPPIndexLocation*	psDefinition;

	aiEnums.Init();
	aiFacts.Init();
	aiChains.Init();
	for (i = uiFirst; i < uiEnd; i++)
	{
		psTest = mcTests.GetTest(i);
		if (!((psTest->eKind == VTK_CaseGroup) && psTest->bFact) && (psTest->eKind != VTK_Chain))
		{
			continue;
		}
		iEnum = -1;
		iValues = 0;
		for (j = 0; j < psTest->iNumValues; j++)
		{
			if (mcTests.GetEnum(mcTests.GetValue(psTest, j)) >= 0)
			{
				iEnum = mcTests.GetEnum(mcTests.GetValue(psTest, j));
				iValues++;
			}
		}
		if ((iEnum < 0) || ((psTest->eKind == VTK_Chain) && (iValues < 2)))
		{
			continue;
		}
		uiEnum = aiEnums.Find(iEnum);
		if (uiEnum == ARRAY_ELEMENT_NOT_FOUND)
		{
			uiEnum = aiEnums.NumElements();
			aiEnums.Add(iEnum);
			aiFacts.Add(0);
			aiChains.Add(0);
		}
		if (psTest->eKind == VTK_Chain)
		{
			aiChains.SetValue(uiEnum, aiChains.GetValue(uiEnum) + 1);
		}
		else
		{
			aiFacts.SetValue(uiEnum, aiFacts.GetValue(uiEnum) + 1);
		}
	}

	pcIndex = mpcAnalysis->GetIndex();
	psTest = mcTests.GetTest(uiFirst);
	szFile = pcIndex->GetFileName(pcIndex->GetBodies()->GetBody((size)psTest->iBody)->uiFile);
	for (i = 0; i < aiEnums.NumElements(); i++)
	{
		iEnum = aiEnums.GetValue(i);
		if ((aiFacts.GetValue(i) < ENUM_FACT_SCATTER_MINIMUM_FACTS) && (aiChains.GetValue(i) == 0))
		{
			continue;
		}
		psDefinition = pcIndex->GetSymbol((size)iEnum)->GetDefinition();
		if (IsOwnFile(pcIndex->GetFileName(psDefinition->uiFile), szFile))
		{
			continue;
		}
		paiEnumBodies->Add(iEnum);
		paiEnumBodies->Add(psTest->iBody);
	}
	aiChains.Kill();
	aiFacts.Kill();
	aiEnums.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An enum used in enough functions: a finding at its definition, naming
// the first functions in order of file.
//
//////////////////////////////////////////////////////////////////////////
void CEnumFactScatter::Report(int32 iEnum, CArrayInt* paiBodies)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcEnum;
	SCPPIndexLocation*	psDefinition;
	SCPPIndexBody*		psBody;
	CChars				szMessage;
	size				i;

	if ((paiBodies->NumElements() < ENUM_FACT_SCATTER_MINIMUM_FUNCTIONS))
	{
		return;
	}
	pcIndex = mpcAnalysis->GetIndex();
	pcEnum = pcIndex->GetSymbol((size)iEnum);
	psDefinition = pcEnum->GetDefinition();
	if (!mpcAnalysis->IsAnalysed(pcIndex->GetFileName(psDefinition->uiFile)))
	{
		return;
	}
	if (IsResultEnum(pcEnum))
	{
		return;
	}

	paiBodies->TimSort(&CompareEnumFactBodies, pcIndex);

	szMessage.Init(pcEnum->mszKey.Text());
	szMessage.Append(" has facts of its values written in ");
	szMessage.Append((int)paiBodies->NumElements());
	szMessage.Append(" functions outside its files: ");
	for (i = 0; (i < paiBodies->NumElements()) && (i < 3); i++)
	{
		psBody = pcIndex->GetBodies()->GetBody((size)paiBodies->GetValue(i));
		if (i > 0)
		{
			szMessage.Append(", ");
		}
		CAnalysis::AppendPlace(psBody->szName.Text(), pcIndex->GetFileName(psBody->uiFile), psBody->iLine, &szMessage);
	}
	if (paiBodies->NumElements() > 3)
	{
		szMessage.Append(" and ");
		szMessage.Append((int)paiBodies->NumElements() - 3);
		szMessage.Append(" more");
	}
	szMessage.Append(".  Keep the facts those functions know about its values beside it, in a table or functions of it, and use them.");
	mpcAnalysis->AddFinding(this, pcIndex->GetFileName(psDefinition->uiFile), psDefinition->iLine, psDefinition->iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcEnum is a result's type (ETristate): more functions return it
// than fields, locals, parameters, globals and aliases declare it
// together.  Its values are tested where each call returns, by design.
//
//////////////////////////////////////////////////////////////////////////
bool CEnumFactScatter::IsResultEnum(CCPPIndexSymbol* pcEnum)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	size				uiReturns;
	size				uiDeclarations;

	uiReturns = 0;
	uiDeclarations = 0;
	for (i = 0; i < pcEnum->NumLocations(); i++)
	{
		psLocation = pcEnum->GetLocation(i);
		if (psLocation->uiRole != CPPIR_Reference)
		{
			continue;
		}
		if (psLocation->uiUsage == CPPUT_Function)
		{
			uiReturns++;
		}
		else if ((psLocation->uiUsage == CPPUT_Field) || (psLocation->uiUsage == CPPUT_Local) || (psLocation->uiUsage == CPPUT_Parameter) || (psLocation->uiUsage == CPPUT_Global) || (psLocation->uiUsage == CPPUT_Alias))
		{
			uiDeclarations++;
		}
	}
	return uiReturns > uiDeclarations;
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the enum's file's name, its header or its source.
//
//////////////////////////////////////////////////////////////////////////
bool CEnumFactScatter::IsOwnFile(const char* szEnumFile, const char* szFile)
{
	CChars	szEnumName;
	CChars	szName;
	bool	bOwn;

	szEnumName.Init();
	szName.Init();
	GetBaseName(szEnumFile, &szEnumName);
	GetBaseName(szFile, &szName);
	bOwn = szEnumName.Equals(szName.Text());
	szName.Kill();
	szEnumName.Kill();
	return bOwn;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's name without its folder or extension.
//
//////////////////////////////////////////////////////////////////////////
void CEnumFactScatter::GetBaseName(const char* szFile, CChars* pszDest)
{
	const char*	szStart;

	szStart = FindPathFileName(szFile);
	pszDest->AppendSubString(szStart, FindPathStemEnd(szStart));
}
