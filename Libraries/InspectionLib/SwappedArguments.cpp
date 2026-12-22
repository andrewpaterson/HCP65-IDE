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
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"
#include "SwappedArguments.h"


//A parameter of a function, where it is declared.
struct SSwappedArgumentsParameter
{
	int32		iFunction;
	uint32		uiFile;
	int32		iLine;
	//noinspection UnusedField: CAnalysis::CompareStructPlaces, a template, reads it.
	int32		iColumn;
	const char*	szName;
};


//////////////////////////////////////////////////////////////////////////
//
// Parameters in order of their function, then file, then place.
//
//////////////////////////////////////////////////////////////////////////
static int CompareSwappedArgumentsParameters(const void* pvLeft, const void* pvRight)
{
	SSwappedArgumentsParameter*	psLeft;
	SSwappedArgumentsParameter*	psRight;
	int							iCompare;

	psLeft = (SSwappedArgumentsParameter*)pvLeft;
	psRight = (SSwappedArgumentsParameter*)pvRight;
	iCompare = CAnalysis::CompareInts(psLeft->iFunction, psRight->iFunction);
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareStructPlaces(psLeft, psRight);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwappedArguments::GetName(void)
{
	return "SwappedArguments";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwappedArguments::GetFinds(void)
{
	return "A call passing two arguments each named as the other's parameter (`#!text Copy(mszSource, szDest)` to "
		"`#!text Copy(szDest, szSource)`).  Only a callee whose name no other function has, defined in the "
		"solution; a field's `#!text m` is taken off; both names the house's (`#!text a`, `#!text c` say "
		"nothing), both one object's members.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSwappedArguments::GetDo(void)
{
	return "Swap them, or rename what was named for the other.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSwappedArguments::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The bodies, with the callees found first.
//
//////////////////////////////////////////////////////////////////////////
void CSwappedArguments::Inspect(CAnalysis* pcAnalysis)
{
	mpcAnalysis = pcAnalysis;
	mcCallees.Init();
	maszParameters.Init();
	FindCallees();
	CBodyPattern::Inspect(pcAnalysis);
	maszParameters.Kill();
	mcCallees.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each function name only one function has, with its parameters' names
// in order: one file's parameters of it (a declaration's, or the
// definition's), all of them.
//
//////////////////////////////////////////////////////////////////////////
void CSwappedArguments::FindCallees(void)
{
	CCPPIndex*									pcIndex;
	CCPPIndexSymbol*							pcSymbol;
	CCPPIndexSymbol*							pcFunction;
	SCPPIndexLocation*							psDeclaration;
	CArrayTemplate<SSwappedArgumentsParameter>	asParameters;
	SSwappedArgumentsParameter*					psParameter;
	SSwappedArgumentsParameter*					psFirst;
	CChars										szName;
	CChars										szNames;
	size										i;
	size										j;
	size										uiOpen;
	size										uiName;
	size										uiCount;
	int32										iFound;

	pcIndex = mpcAnalysis->GetIndex();
	asParameters.Init();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		psDeclaration = CAnalysis::GetDefinitionParameter(pcIndex, i, &pcSymbol);
		if (!psDeclaration || !IsCPPFunctionKind(pcIndex->GetSymbol((size)psDeclaration->iContainer)->meKind))
		{
			continue;
		}
		psParameter = asParameters.Add();
		psParameter->iFunction = psDeclaration->iContainer;
		psParameter->uiFile = psDeclaration->uiFile;
		psParameter->iLine = psDeclaration->iLine;
		psParameter->iColumn = psDeclaration->iColumn;
		psParameter->szName = CAnalysis::GetLocalName(pcSymbol);
	}
	asParameters.TimSort(CompareSwappedArgumentsParameters);

	//Each name's functions: one, or -1 for more.
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcFunction = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcFunction->meKind))
		{
			continue;
		}
		uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
		szName.Init(pcFunction->mszKey.Text(), uiName, uiOpen);
		iFound = (CAnalysis::GetInt(&mcCallees, szName.Text(), -2) == -2) ? -(int32)i - 3 : -1;
		mcCallees.Put(szName.Text(), &iFound);
		szName.Kill();
	}

	//The first file's parameters of each, if they are all of them.
	for (i = 0; i < asParameters.NumElements(); i = j)
	{
		psFirst = asParameters.Get(i);
		for (j = i + 1; j < asParameters.NumElements(); j++)
		{
			psParameter = asParameters.Get(j);
			if ((psParameter->iFunction != psFirst->iFunction) || (psParameter->uiFile != psFirst->uiFile))
			{
				break;
			}
		}
		pcFunction = pcIndex->GetSymbol((size)psFirst->iFunction);
		uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
		uiCount = CAnalysis::CountParameters(pcFunction->mszKey.Text(), uiOpen);
		szName.Init(pcFunction->mszKey.Text(), uiName, uiOpen);
		if ((uiCount == j - i) && (uiCount >= 2) && (CAnalysis::GetInt(&mcCallees, szName.Text(), -1) == -psFirst->iFunction - 3))
		{
			szNames.Init();
			for (; i < j; i++)
			{
				szNames.Append(asParameters.Get(i)->szName);
				szNames.Append(',');
			}
			iFound = (int32)maszParameters.NumElements();
			mcCallees.Put(szName.Text(), &iFound);
			maszParameters.Add(szNames.Text());
			szNames.Kill();
		}
		szName.Kill();
		while ((j < asParameters.NumElements()) && (asParameters.Get(j)->iFunction == psFirst->iFunction))
		{
			j++;
		}
	}
	asParameters.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A call of a function found, two of whose arguments are each named as
// the other's parameter.
//
//////////////////////////////////////////////////////////////////////////
void CSwappedArguments::InspectToken(int32 iToken)
{
	int32		iCallee;
	const char*	szParameters;
	CChars		aszArguments[8];
	CChars		aszObjects[8];
	CChars		szLeft;
	CChars		szRight;
	size		i;
	size		j;
	size		uiCount;
	int32		iFirst;
	int32		iLast;
	bool		bSwapped;
	CChars		szMessage;

	if (!IsName(iToken) || IsLocal(iToken) || !Is(iToken + 1, "("))
	{
		return;
	}
	iCallee = CAnalysis::GetInt(&mcCallees, Text(iToken), -1);
	if (iCallee < 0)
	{
		return;
	}
	szParameters = maszParameters.GetText((size)iCallee);
	uiCount = 0;
	for (i = 0; (i < 8) && ((iFirst = FindArgument(iToken + 1, (int32)i, &iLast)) >= 0); i++)
	{
		aszArguments[i].Init();
		aszObjects[i].Init();
		GetArgumentName(iFirst, iLast, &aszArguments[i], &aszObjects[i]);
		uiCount++;
	}
	bSwapped = false;
	for (i = 0; (i < uiCount) && !bSwapped; i++)
	{
		for (j = i + 1; (j < uiCount) && !bSwapped; j++)
		{
			szLeft.Init();
			szRight.Init();
			if (!aszArguments[i].Empty() && !aszArguments[j].Empty() && !aszArguments[i].Equals(aszArguments[j]) && aszObjects[i].Equals(aszObjects[j]) && GetParameter(szParameters, i, &szLeft) && GetParameter(szParameters, j, &szRight) &&
				aszArguments[i].Equals(szRight) && aszArguments[j].Equals(szLeft))
			{
				bSwapped = true;
				szMessage.Init("The arguments ");
				szMessage.Append(aszArguments[i]);
				szMessage.Append(" and ");
				szMessage.Append(aszArguments[j]);
				szMessage.Append(" look swapped: ");
				szMessage.Append(Text(iToken));
				szMessage.Append("'s parameters there are ");
				szMessage.Append(szLeft);
				szMessage.Append(" and ");
				szMessage.Append(szRight);
				szMessage.Append(".  Swap them, or rename what was named for the other.");
				Report(iToken, szMessage.Text());
				szMessage.Kill();
			}
			szRight.Kill();
			szLeft.Kill();
		}
	}
	for (i = 0; i < uiCount; i++)
	{
		aszObjects[i].Kill();
		aszArguments[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An argument's name (pszDest) and the object it is a member of
// (pszObject, its tokens before the name): a local's, a name's, or a
// member's last, a field's m taken off; nothing for anything else, nor
// for a name without the house's prefix (a capital after its first
// letter), whose letters say nothing of its role.
//
//////////////////////////////////////////////////////////////////////////
void CSwappedArguments::GetArgumentName(int32 iFirst, int32 iLast, CChars* pszDest, CChars* pszObject)
{
	const char*	szName;
	int32		i;

	if (Is(iFirst, "&") || Is(iFirst, "*"))
	{
		iFirst++;
	}
	for (i = iFirst; i < iLast; i += 2)
	{
		if (!IsName(i) || !(Is(i + 1, "->") || Is(i + 1, ".")))
		{
			return;
		}
	}
	if ((i != iLast) || !IsName(iLast))
	{
		return;
	}
	szName = Text(iLast);
	if ((szName[0] == 'm') && (szName[1] >= 'a') && (szName[1] <= 'z'))
	{
		szName++;
	}
	for (i = 1; (szName[i] != '\0') && !((szName[i] >= 'A') && (szName[i] <= 'Z')); i++)
	{
	}
	if (szName[i] == '\0')
	{
		return;
	}
	pszDest->Append(szName);
	if (iLast > iFirst)
	{
		AppendTokens(pszObject, iFirst, iLast - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The uiIndex'th of a comma separated list of names (pszDest); false if
// it has fewer.
//
//////////////////////////////////////////////////////////////////////////
bool CSwappedArguments::GetParameter(const char* szParameters, size uiIndex, CChars* pszDest)
{
	const char*	szEnd;

	for (; uiIndex > 0; uiIndex--)
	{
		szParameters = strchr(szParameters, ',');
		if (szParameters == NULL)
		{
			return false;
		}
		szParameters++;
	}
	szEnd = strchr(szParameters, ',');
	if ((szEnd == NULL) || (szEnd == szParameters))
	{
		return false;
	}
	pszDest->Append(szParameters, (size)(szEnd - szParameters));
	return true;
}

