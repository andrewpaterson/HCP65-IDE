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
#include "DataClump.h"


//The stems of a buffer's plumbing: a pointer's size or stride, its data, an address.
static const char*	gaszDataClumpPlumbing[] = { "Size", "Length", "Len", "Count", "Stride", "Data", "Address", "Buffer", "Bytes", NULL };

//The stems of an output's name (IsOutput): where a function writes isn't one of the values it is given.
static const char*	gaszDataClumpOutputs[] = { "Dest", "Out", "Status", "Result", NULL };


//A parameter's stem that makes it one of a value's parts.
static const char*	gaszDataClumpComponents[] = { "r", "g", "b", "a", "x", "y", "z", "w", "u", "v", "h", "s", "l", "in", "out", NULL };


//////////////////////////////////////////////////////////////////////////
//
// Parameters by their function, then their place.
//
//////////////////////////////////////////////////////////////////////////
static int CompareDataClumpParameters(const void* pvLeft, const void* pvRight)
{
	SDataClumpParameter*	psLeft;
	SDataClumpParameter*	psRight;

	psLeft = (SDataClumpParameter*)pvLeft;
	psRight = (SDataClumpParameter*)pvRight;
	if (psLeft->iFunction != psRight->iFunction)
	{
		return (psLeft->iFunction < psRight->iFunction) ? -1 : 1;
	}
	if (psLeft->iLine != psRight->iLine)
	{
		return (psLeft->iLine < psRight->iLine) ? -1 : 1;
	}
	if (psLeft->iColumn != psRight->iColumn)
	{
		return (psLeft->iColumn < psRight->iColumn) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Each top-level parameter's type in a function's key, appended to
// paszDest.
//
//////////////////////////////////////////////////////////////////////////
static void FindDataClumpTypes(const char* szKey, CArrayChars* paszDest)
{
	size	uiOpen;
	size	ui;
	size	uiStart;
	int		iDepth;

	CAnalysis::FindFunctionName(szKey, &uiOpen);
	if ((szKey[uiOpen] != '(') || (szKey[uiOpen + 1] == ')'))
	{
		return;
	}
	iDepth = 0;
	uiStart = uiOpen + 1;
	for (ui = uiStart; szKey[ui] != '\0'; ui++)
	{
		if ((szKey[ui] == '<') || (szKey[ui] == '('))
		{
			iDepth++;
		}
		else if ((szKey[ui] == '>') || (szKey[ui] == ')'))
		{
			if (iDepth == 0)
			{
				paszDest->Add(szKey, uiStart, ui);
				return;
			}
			iDepth--;
		}
		else if ((szKey[ui] == ',') && (iDepth == 0))
		{
			paszDest->Add(szKey, uiStart, ui);
			uiStart = ui + 1;
			while (szKey[uiStart] == ' ')
			{
				uiStart++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDataClump::GetName(void)
{
	return "DataClump";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDataClump::GetFinds(void)
{
	return "Three parameters or more, the same types and names, passed together to three functions or more; a "
		"function is in its largest clump only, a virtual family and a name's overloads count once.  Not a "
		"buffer's pointer and size; a value's components (x, y, z; psA, psB); an output (`pszDest`); a test's; a "
		"family whose names begin with one word ([`LoadBMP`], [`LoadPNG`]); nor fewer than five passed between "
		"fewer than six functions of one class or one file.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDataClump::GetDo(void)
{
	return "Group them into a struct and pass that (Introduce Parameter Object); use the struct that already holds "
		"them, if there is one.";
}


//////////////////////////////////////////////////////////////////////////
//
// New: Review until a sample of its findings has been read.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CDataClump::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function's parameters ("type name") in threes, each three's
// functions, then the threes passed to the same functions joined into
// clumps, each reported once.
//
//////////////////////////////////////////////////////////////////////////
void CDataClump::Inspect(CAnalysis* pcAnalysis)
{
	CArrayDataClumpParameters	asParameters;
	SDataClumpParameter*		psParameter;
	CCPPIndexSymbol*			pcFunction;
	CArrayChars					aszTypes;
	CArrayChars					aszParameters;
	CChars*						pszParameter;
	size						i;
	size						j;
	size						k;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mcIdentities.Init();
	maiIdentityFunctions.Init();
	mcTriples.Init();
	maszTriples.Init();
	maaiSlots.Init();
	maaiSlotFunctions.Init();

	asParameters.Init();
	FindParameters(&asParameters);
	i = 0;
	while (i < asParameters.NumElements())
	{
		psParameter = asParameters.Get(i);
		for (j = i; (j < asParameters.NumElements()) && (asParameters.Get(j)->iFunction == psParameter->iFunction); j++)
		{
		}
		pcFunction = mpcIndex->GetSymbol((size)psParameter->iFunction);
		aszTypes.Init();
		FindDataClumpTypes(pcFunction->mszKey.Text(), &aszTypes);
		if ((aszTypes.NumElements() == j - i) && (j - i >= DATA_CLUMP_MINIMUM_PARAMETERS))
		{
			aszParameters.Init();
			for (k = i; k < j; k++)
			{
				pszParameter = aszParameters.Add(aszTypes.GetText(k - i));
				pszParameter->Append(' ');
				pszParameter->Append(CAnalysis::GetLocalName(mpcIndex->GetSymbol((size)asParameters.Get(k)->iSymbol)));
			}
			AddFunction(psParameter->iFunction, &aszParameters);
			aszParameters.Kill();
		}
		aszTypes.Kill();
		i = j;
	}
	asParameters.Kill();

	FindClumps();

	for (i = 0; i < maaiSlots.NumElements(); i++)
	{
		maaiSlots.Get(i)->Kill();
		maaiSlotFunctions.Get(i)->Kill();
	}
	maaiSlotFunctions.Kill();
	maaiSlots.Kill();
	maszTriples.Kill();
	mcTriples.Kill();
	maiIdentityFunctions.Kill();
	mcIdentities.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every parameter of a function's definition in a file analysed
// (pasDest), sorted by its function and place.
//
//////////////////////////////////////////////////////////////////////////
void CDataClump::FindParameters(CArrayDataClumpParameters* pasDest)
{
	CCPPIndexSymbol*		pcSymbol;
	CCPPIndexSymbol*		pcFunction;
	SCPPIndexLocation*		psDeclaration;
	SDataClumpParameter*	psParameter;
	size					i;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		psDeclaration = CAnalysis::GetDefinitionParameter(mpcIndex, i, &pcSymbol);
		if (!psDeclaration || (psDeclaration->uiFlags & CPPIF_MACRO) || !mpcAnalysis->IsAnalysed(mpcIndex->GetFileName(psDeclaration->uiFile)))
		{
			continue;
		}
		pcFunction = mpcIndex->GetSymbol((size)psDeclaration->iContainer);
		if (!IsCPPFunctionKind(pcFunction->meKind))
		{
			continue;
		}
		psParameter = pasDest->Add();
		psParameter->iSymbol = (int32)i;
		psParameter->iFunction = psDeclaration->iContainer;
		psParameter->iLine = psDeclaration->iLine;
		psParameter->iColumn = psDeclaration->iColumn;
	}
	pasDest->TimSort(CompareDataClumpParameters);
}


//////////////////////////////////////////////////////////////////////////
//
// A function's parameters, but its plumbing and outputs, in threes: each
// three's slot gets the function's identity.  Not a test's (Test*,
// Assert*): a test's helpers are shaped by what they test.
//
//////////////////////////////////////////////////////////////////////////
void CDataClump::AddFunction(int32 iFunction, CArrayChars* paszParameters)
{
	CArrayChars	aszKept;
	CChars		szIdentity;
	CChars		szTriple;
	CArrayInt*	paiSlot;
	size		i;
	size		j;
	size		k;
	int32		iIdentity;
	int32		iSlot;
	const char*	szName;
	size		uiOpen;

	szName = &mpcIndex->GetSymbol((size)iFunction)->mszKey.Text()[CAnalysis::FindFunctionName(mpcIndex->GetSymbol((size)iFunction)->mszKey.Text(), &uiOpen)];
	if ((strncmp(szName, "Test", 4) == 0) || (strncmp(szName, "Assert", 6) == 0))
	{
		return;
	}
	aszKept.Init();
	for (i = 0; i < paszParameters->NumElements(); i++)
	{
		if (!IsPlumbing(paszParameters->GetText(i)) && !IsOutput(paszParameters->GetText(i)))
		{
			aszKept.AddIfUnique(paszParameters->GetText(i));
		}
	}
	if (aszKept.NumElements() < DATA_CLUMP_MINIMUM_PARAMETERS)
	{
		aszKept.Kill();
		return;
	}
	aszKept.QuickSort();

	GetIdentity(mpcIndex->GetSymbol((size)iFunction), &szIdentity);
	iIdentity = mcIdentities.Get(szIdentity.Text(), -1);
	if (iIdentity < 0)
	{
		iIdentity = (int32)maiIdentityFunctions.NumElements();
		mcIdentities.Put(szIdentity.Text(), iIdentity);
		maiIdentityFunctions.Add(iFunction);
	}
	szIdentity.Kill();

	for (i = 0; i < aszKept.NumElements(); i++)
	{
		for (j = i + 1; j < aszKept.NumElements(); j++)
		{
			for (k = j + 1; k < aszKept.NumElements(); k++)
			{
				if (IsComponents(aszKept.GetText(i), aszKept.GetText(j), aszKept.GetText(k)))
				{
					continue;
				}
				szTriple.Init(aszKept.GetText(i));
				szTriple.Append('|');
				szTriple.Append(aszKept.GetText(j));
				szTriple.Append('|');
				szTriple.Append(aszKept.GetText(k));
				iSlot = mcTriples.Get(szTriple.Text(), -1);
				if (iSlot < 0)
				{
					iSlot = (int32)maaiSlots.NumElements();
					mcTriples.Put(szTriple.Text(), iSlot);
					maszTriples.Add(szTriple.Text());
					maaiSlots.Add()->Init();
					maaiSlotFunctions.Add()->Init();
				}
				paiSlot = maaiSlots.Get((size)iSlot);
				if (paiSlot->Find(iIdentity) == ARRAY_ELEMENT_NOT_FOUND)
				{
					paiSlot->Add(iIdentity);
					maaiSlotFunctions.Get((size)iSlot)->Add(iFunction);
				}
				szTriple.Kill();
			}
		}
	}
	aszKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The threes passed to DATA_CLUMP_MINIMUM_FUNCTIONS functions or more,
// those passed to the same functions joined; the clumps reported largest
// first, each only if DATA_CLUMP_MINIMUM_FUNCTIONS of its functions are in
// none reported already (a function's parameters are one clump's, not
// each three's of them), and not if its functions all have one name (a
// class family's Init, each class's own) or are one class's or file's
// helpers (IsHelpers).
//
//////////////////////////////////////////////////////////////////////////
void CDataClump::FindClumps(void)
{
	CMapStringInt				cClumps;		//A clump's identities, "1,4,9", to its number.
	CArrayDataClumpSlots		aaiFunctions;	//Each clump's identities' functions.
	CArrayTemplate<CArrayChars>	aaszParameters;	//Each clump's parameters.
	CArrayInt					aiSorted;
	CArrayInt					aiOrder;		//The clumps, largest first.
	CArrayInt					aiReported;		//The functions of the clumps reported.
	CArrayChars					aszThree;
	CChars						szKey;
	CArrayInt*					paiSlot;
	CArrayInt*					paiFunctions;
	CArrayChars*				paszParameters;
	size						i;
	size						j;
	size						uiNew;
	int32						iClump;

	cClumps.Init();
	aaiFunctions.Init();
	aaszParameters.Init();
	for (i = 0; i < maaiSlots.NumElements(); i++)
	{
		paiSlot = maaiSlots.Get(i);
		if (paiSlot->NumElements() < DATA_CLUMP_MINIMUM_FUNCTIONS)
		{
			continue;
		}
		aiSorted.Init();
		aiSorted.Copy(paiSlot);
		aiSorted.QuickSort();
		szKey.Init();
		for (j = 0; j < aiSorted.NumElements(); j++)
		{
			szKey.Append(aiSorted.GetValue(j));
			szKey.Append(',');
		}
		iClump = cClumps.Get(szKey.Text(), -1);
		if (iClump < 0)
		{
			iClump = (int32)aaiFunctions.NumElements();
			cClumps.Put(szKey.Text(), iClump);
			paiFunctions = aaiFunctions.Add();
			paiFunctions->Init();
			paiFunctions->Copy(maaiSlotFunctions.Get(i));
			aaszParameters.Add()->Init();
		}
		szKey.Kill();
		aiSorted.Kill();

		paszParameters = aaszParameters.Get((size)iClump);
		aszThree.Init();
		aszThree.Split(maszTriples.GetText(i), '|');
		for (j = 0; j < aszThree.NumElements(); j++)
		{
			paszParameters->AddIfUnique(aszThree.GetText(j));
		}
		aszThree.Kill();
	}

	aiOrder.Init();
	for (i = 0; i < aaiFunctions.NumElements(); i++)
	{
		for (j = aiOrder.NumElements(); j > 0; j--)
		{
			if (!IsLargerClump(aaszParameters.Get(i), aaiFunctions.Get(i), aaszParameters.Get((size)aiOrder.GetValue(j - 1)), aaiFunctions.Get((size)aiOrder.GetValue(j - 1))))
			{
				break;
			}
		}
		aiOrder.InsertAt((int)i, j);
	}
	aiReported.Init();
	for (i = 0; i < aiOrder.NumElements(); i++)
	{
		paiFunctions = aaiFunctions.Get((size)aiOrder.GetValue(i));
		uiNew = 0;
		for (j = 0; j < paiFunctions->NumElements(); j++)
		{
			if (aiReported.Find(paiFunctions->GetValue(j)) == ARRAY_ELEMENT_NOT_FOUND)
			{
				uiNew++;
			}
		}
		if ((uiNew >= DATA_CLUMP_MINIMUM_FUNCTIONS) && !IsOneName(paiFunctions) && !IsHelpers(aaszParameters.Get((size)aiOrder.GetValue(i)), paiFunctions))
		{
			Report(aaszParameters.Get((size)aiOrder.GetValue(i)), paiFunctions);
			for (j = 0; j < paiFunctions->NumElements(); j++)
			{
				aiReported.Add(paiFunctions->GetValue(j));
			}
		}
	}
	aiReported.Kill();
	aiOrder.Kill();
	for (i = 0; i < aaiFunctions.NumElements(); i++)
	{
		aaszParameters.Get(i)->Kill();
		aaiFunctions.Get(i)->Kill();
	}
	aaszParameters.Kill();
	aaiFunctions.Kill();
	cClumps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a clump's functions are all one class's, or all in one file,
// with fewer than DATA_CLUMP_HELPERS_PARAMETERS parameters and fewer than
// DATA_CLUMP_HELPERS_FUNCTIONS functions: a context handed down its own
// helpers, which a struct wouldn't make clearer.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsHelpers(CArrayChars* paszParameters, CArrayInt* paiFunctions)
{
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psPlace;
	const char*			szKey;
	const char*			szFirstKey;
	size				uiName;
	size				uiOpen;
	size				uiFirstScope;
	uint32				uiFirstFile;
	size				i;
	bool				bOneClass;
	bool				bOneFile;

	if ((paszParameters->NumElements() >= DATA_CLUMP_HELPERS_PARAMETERS) || (paiFunctions->NumElements() >= DATA_CLUMP_HELPERS_FUNCTIONS))
	{
		return false;
	}
	bOneClass = true;
	bOneFile = true;
	szFirstKey = NULL;
	uiFirstScope = 0;
	uiFirstFile = 0;
	for (i = 0; i < paiFunctions->NumElements(); i++)
	{
		pcFunction = mpcIndex->GetSymbol((size)paiFunctions->GetValue(i));
		szKey = pcFunction->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		if (!GetPlace(pcFunction, &psPlace))
		{
			return false;
		}
		if (szFirstKey == NULL)
		{
			szFirstKey = szKey;
			uiFirstScope = uiName;
			uiFirstFile = psPlace->uiFile;
			bOneClass = (uiName > 0);
			continue;
		}
		bOneClass = bOneClass && (uiName == uiFirstScope) && (strncmp(szKey, szFirstKey, uiName) == 0);
		bOneFile = bOneFile && (psPlace->uiFile == uiFirstFile);
	}
	return bOneClass || bOneFile;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a clump is larger than another: more parameters, or as many
// passed to more functions.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsLargerClump(CArrayChars* paszParameters, CArrayInt* paiFunctions, CArrayChars* paszOtherParameters, CArrayInt* paiOtherFunctions)
{
	if (paszParameters->NumElements() != paszOtherParameters->NumElements())
	{
		return paszParameters->NumElements() > paszOtherParameters->NumElements();
	}
	return paiFunctions->NumElements() > paiOtherFunctions->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a clump's functions all have one name, without their scopes
// (each class of a family's Init taking its base's parameters), or begin
// with one word or more of DATA_CLUMP_FAMILY_PREFIX letters or more
// (LoadBMP, LoadPNG; Float64Vec3Add, Float64Vec3Cross): a family of one
// shape.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsOneName(CArrayInt* paiFunctions)
{
	const char*	szKey;
	const char*	szFirst;
	const char*	szName;
	size		uiName;
	size		uiOpen;
	size		uiCommon;
	size		uiLength;
	size		uiFirstLength;
	size		i;
	size		j;
	bool		bSame;

	szFirst = NULL;
	uiCommon = 0;
	uiFirstLength = 0;
	bSame = true;
	for (i = 0; i < paiFunctions->NumElements(); i++)
	{
		szKey = mpcIndex->GetSymbol((size)paiFunctions->GetValue(i))->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		szName = &szKey[uiName];
		uiLength = uiOpen - uiName;
		if (szFirst == NULL)
		{
			szFirst = szName;
			uiCommon = uiLength;
			uiFirstLength = uiLength;
			continue;
		}
		bSame = bSame && (uiLength == uiFirstLength) && (strncmp(szName, szFirst, uiLength) == 0);
		for (j = 0; (j < uiCommon) && (j < uiLength) && (szName[j] == szFirst[j]); j++)
		{
		}
		uiCommon = j;
		while ((uiCommon > 0) && !IsWordBoundary(szFirst, uiCommon))
		{
			uiCommon--;
		}
		while ((uiCommon > 0) && !IsWordBoundary(szName, uiCommon) && (uiCommon != uiLength))
		{
			uiCommon--;
		}
	}
	return bSame || (uiCommon >= DATA_CLUMP_FAMILY_PREFIX);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name's word ends before uiEnd: a capital, a digit after a
// letter, or the name's end follows it.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsWordBoundary(const char* szName, size uiEnd)
{
	char	c;

	c = szName[uiEnd];
	return (c == '\0') || (c == '(') || ((c >= 'A') && (c <= 'Z')) || (c == '_');
}


//////////////////////////////////////////////////////////////////////////
//
// A function's identity, so a family counts once: a virtual one's name
// (its overrides have it too), another's scope and name (its overloads
// have them).
//
//////////////////////////////////////////////////////////////////////////
void CDataClump::GetIdentity(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	size	uiName;
	size	uiOpen;

	uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
	pszDest->Init();
	if (pcFunction->mbVirtual)
	{
		pszDest->Append("virtual ");
		pszDest->Append(&pcFunction->mszKey.Text()[uiName], (int)(uiOpen - uiName));
	}
	else
	{
		pszDest->Append(pcFunction->mszKey.Text(), (int)uiOpen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter ("type name") is a buffer's plumbing: its name's
// stem ending in a size, a stride, data or an address (iKeySize).
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsPlumbing(const char* szParameter)
{
	return FindSuffixInList(GetStem(szParameter), gaszDataClumpPlumbing) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter ("type name") is an output: a pointer or reference
// not to const, named a destination or a status (pszDest, psOutput,
// pszStatus).  Where a function writes isn't one of the values it is
// given.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsOutput(const char* szParameter)
{
	const char*	szName;

	szName = strrchr(szParameter, ' ');
	if ((szName == NULL) || (strncmp(szParameter, "const ", 6) == 0) || (strstr(szParameter, " const") != NULL) || ((szName[-1] != '*') && (szName[-1] != '&')))
	{
		return false;
	}
	return FindPrefixInList(GetStem(szParameter), gaszDataClumpOutputs) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether three parameters are of one type and named as components (r, g,
// b; x, y, z; in, out), or by one letter and a number (psA, psB, psC; x1,
// y1, x2): one value's parts, or a few of one thing.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::IsComponents(const char* szFirst, const char* szSecond, const char* szThird)
{
	const char*	aszParameters[3];
	const char*	szStem;
	size		i;
	size		j;
	size		uiType;
	size		uiStem;
	bool		bComponent;

	aszParameters[0] = szFirst;
	aszParameters[1] = szSecond;
	aszParameters[2] = szThird;
	uiType = (size)(strrchr(szFirst, ' ') - szFirst);
	for (i = 0; i < 3; i++)
	{
		if (((size)(strrchr(aszParameters[i], ' ') - aszParameters[i]) != uiType) || (strncmp(aszParameters[i], szFirst, uiType) != 0))
		{
			return false;
		}
		szStem = GetStem(aszParameters[i]);
		uiStem = strlen(szStem);
		while ((uiStem > 1) && (szStem[uiStem - 1] >= '0') && (szStem[uiStem - 1] <= '9'))
		{
			uiStem--;
		}
		bComponent = (uiStem == 1);
		for (j = 0; gaszDataClumpComponents[j] != NULL; j++)
		{
			if (StringInsensitiveCompare(szStem, gaszDataClumpComponents[j]) == 0)
			{
				bComponent = true;
			}
		}
		if (!bComponent)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's name's stem: from its first capital, past the house's
// type prefix (uiSize: Size), or the whole name if it has none (x).
//
//////////////////////////////////////////////////////////////////////////
const char* CDataClump::GetStem(const char* szParameter)
{
	const char*	szName;
	const char*	sz;

	szName = strrchr(szParameter, ' ');
	szName = szName ? szName + 1 : szParameter;
	for (sz = szName; *sz != '\0'; sz++)
	{
		if ((*sz >= 'A') && (*sz <= 'Z'))
		{
			return sz;
		}
	}
	return szName;
}


//////////////////////////////////////////////////////////////////////////
//
// A clump's finding, at the first of its functions' places, naming its
// parameters and the first three functions.
//
//////////////////////////////////////////////////////////////////////////
void CDataClump::Report(CArrayChars* paszParameters, CArrayInt* paiFunctions)
{
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psFirst;
	CCPPIndexSymbol*	pcFunction;
	CArrayInt			aiOrder;
	CChars				szMessage;
	size				i;
	size				j;
	size				uiFunctions;
	int32				iFunction;

	aiOrder.Init();
	for (i = 0; i < paiFunctions->NumElements(); i++)
	{
		pcFunction = mpcIndex->GetSymbol((size)paiFunctions->GetValue(i));
		if (!GetPlace(pcFunction, &psPlace))
		{
			continue;
		}
		for (j = aiOrder.NumElements(); j > 0; j--)
		{
			GetPlace(mpcIndex->GetSymbol((size)aiOrder.GetValue(j - 1)), &psFirst);
			if (CAnalysis::ComparePlaces(mpcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, psFirst->iColumn, mpcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, psPlace->iColumn) <= 0)
			{
				break;
			}
		}
		aiOrder.InsertAt(paiFunctions->GetValue(i), j);
	}
	uiFunctions = aiOrder.NumElements();
	if (uiFunctions < DATA_CLUMP_MINIMUM_FUNCTIONS)
	{
		aiOrder.Kill();
		return;
	}

	szMessage.Init();
	for (i = 0; i < paszParameters->NumElements(); i++)
	{
		if (i > 0)
		{
			szMessage.Append((i + 1 == paszParameters->NumElements()) ? " and " : ", ");
		}
		szMessage.Append(paszParameters->GetText(i));
	}
	szMessage.Append(" are passed together to ");
	szMessage.Append((int)uiFunctions);
	szMessage.Append(" functions: ");
	for (i = 0; (i < uiFunctions) && (i < 3); i++)
	{
		if (i > 0)
		{
			szMessage.Append(", ");
		}
		iFunction = aiOrder.GetValue(i);
		pcFunction = mpcIndex->GetSymbol((size)iFunction);
		GetPlace(pcFunction, &psPlace);
		CAnalysis::AppendPlace(pcFunction->mszKey.Text(), mpcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, &szMessage);
	}
	CAnalysis::AppendOtherPlaces(uiFunctions > 3 ? uiFunctions - 3 : 0, &szMessage);
	szMessage.Append(".  Group them into a struct and pass that (Introduce Parameter Object).");
	GetPlace(mpcIndex->GetSymbol((size)aiOrder.GetValue(0)), &psFirst);
	mpcAnalysis->AddFinding(this, mpcIndex->GetFileName(psFirst->uiFile), psFirst->iLine, psFirst->iColumn, szMessage.Text());
	szMessage.Kill();
	aiOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function's first declaration, or its definition if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CDataClump::GetPlace(CCPPIndexSymbol* pcFunction, SCPPIndexLocation** ppsPlace)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	*ppsPlace = NULL;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) && (psLocation->uiRole != CPPIR_Definition))
		{
			continue;
		}
		if ((*ppsPlace == NULL) || ((psLocation->uiRole == CPPIR_Declaration) && ((*ppsPlace)->uiRole == CPPIR_Definition)))
		{
			*ppsPlace = psLocation;
		}
	}
	return *ppsPlace != NULL;
}

