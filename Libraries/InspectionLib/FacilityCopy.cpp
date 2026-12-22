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
#include "BaseLib/FileUtil.h"
#include "BaseLib/HashSetTemplate.h"
#include "Analysis.h"
#include "FacilityCopy.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFacilityCopy::GetName(void)
{
	return "FacilityCopy";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFacilityCopy::GetFinds(void)
{
	return "A function body 70% or more the same as a body of a facility the Existing Facilities page or Choosing a "
		"Collection names (a function named, or a member of a class named), token for token in order, a local any "
		"local, its other names as written.  A body in the facility's own library (its folder) or class is its "
		"sibling and isn't reported; NearDuplicate reports those.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFacilityCopy::GetDo(void)
{
	return "Call the facility, or use the class it is part of; if it can't be used (a library below it), move it "
		"down to where both can.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CFacilityCopy::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body near one of a facility's that isn't its sibling
// (IsSibling): a finding naming the facility's most like it, and how many
// others are near it.  A family's pair (SNearPair::IsFamily) is kept, as
// NearDuplicate doesn't keep it: a copy calling its own helpers where the
// facility calls its own differs only in names, as a family does.
//
//////////////////////////////////////////////////////////////////////////
void CFacilityCopy::Inspect(CAnalysis* pcAnalysis)
{
	CNearDuplicates		cNear;
	CHashSetString<>	cFacilities;
	CArrayBit			abAgainst;	//By body: whether it is a facility's.
	CArrayInt			aiBest;		//By body: the pair with the facility's most like it, -1 for none.
	CArrayInt			aiCount;	//By body: how many facilities' bodies are near it.
	size				i;
	size				uiBodies;
	SNearPair*			psPair;
	SCPPIndexBody*		psBody;
	int32				iBest;
	CChars				szMessage;
	CCPPIndex*			pcIndex;

	pcIndex = pcAnalysis->GetIndex();
	uiBodies = pcIndex->GetBodies()->NumBodies();
	cFacilities.Init();
	FindFacilities(pcIndex, &cFacilities);
	abAgainst.Init();
	abAgainst.GrowTo(uiBodies);
	abAgainst.Zero();
	for (i = 0; i < uiBodies; i++)
	{
		abAgainst.Set(i, IsFacilityBody(pcIndex->GetBodies()->GetBody(i), &cFacilities));
	}
	cFacilities.Kill();

	cNear.Init(pcIndex);
	cNear.SetAgainst(&abAgainst);
	cNear.Find();

	aiBest.Init();
	aiCount.Init();
	aiBest.GrowToAtLeastNumElements(uiBodies, true, -1);
	aiCount.GrowToAtLeastNumElements(uiBodies, true, 0);
	for (i = 0; i < cNear.NumPairs(); i++)
	{
		psPair = cNear.GetPair(i);
		if (IsSibling(pcIndex, cNear.GetBody(psPair->iRight), cNear.GetBody(psPair->iLeft)))
		{
			continue;
		}
		cNear.CountPair(i, psPair->iRight, &aiBest, &aiCount);
	}

	for (i = 0; i < uiBodies; i++)
	{
		iBest = aiBest.GetValue(i);
		psBody = cNear.GetBody((int32)i);
		if ((iBest < 0) || !pcAnalysis->IsAnalysedBody(psBody))
		{
			continue;
		}
		szMessage.Init();
		cNear.AppendBodyNear((int32)i, (size)iBest, " ", (size)(aiCount.GetValue(i) - 1), &szMessage);
		szMessage.Append(": a facility written again (Existing Facilities).  Call it, or use what it is part of.");
		pcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	aiCount.Kill();
	aiBest.Kill();
	cNear.Kill();
	abAgainst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The plain names (GetPlainName) of the symbols the facility pages name:
// those with a documentation place in one that isn't a class's in a
// member's name (CWorkspaceIndex::AddPagePlaces makes one for each name of
// [`CShape::Init`]: CShape's is followed on its line by CShape::Init's,
// after the "::").  A class named on its own is a facility, all its
// members; one named by its member only is not.
//
//////////////////////////////////////////////////////////////////////////
void CFacilityCopy::FindFacilities(CCPPIndex* pcIndex, CHashSetString<>* pcDest)
{
	CHashSetTemplate<int64>	cStarts;	//Each page place's start (CCPPIndexBodies::GetPlaceKey).
	CCPPIndexSymbol*		pcSymbol;
	SCPPIndexLocation*		psLocation;
	CChars					szName;
	int64					lliStart;
	size					i;
	size					j;
	size					uiPass;

	cStarts.Init();
	for (uiPass = 0; uiPass < 2; uiPass++)
	{
		for (i = 0; i < pcIndex->NumSymbols(); i++)
		{
			pcSymbol = pcIndex->GetSymbol(i);
			for (j = 0; j < pcSymbol->NumLocations(); j++)
			{
				psLocation = pcSymbol->GetLocation(j);
				if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage != CPPUT_Documentation) || !IsFacilityPage(pcIndex->GetFileName(psLocation->uiFile)))
				{
					continue;
				}
				if (uiPass == 0)
				{
					lliStart = CCPPIndexBodies::GetPlaceKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn);
					cStarts.Add(&lliStart);
				}
				else
				{
					lliStart = CCPPIndexBodies::GetPlaceKey(psLocation->uiFile, psLocation->iLine, psLocation->iColumn + psLocation->iLength + 2);
					if (!cStarts.HasKey(&lliStart))
					{
						szName.Init();
						GetPlainName(pcSymbol->mszKey.Text(), &szName);
						pcDest->FindOrAddIndex(szName.Text());
						szName.Kill();
					}
				}
			}
		}
	}
	cStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body is a facility's: a function the pages name, or a
// member of a class they name.
//
//////////////////////////////////////////////////////////////////////////
bool CFacilityCopy::IsFacilityBody(SCPPIndexBody* psBody, CHashSetString<>* pcFacilities)
{
	CChars		szName;
	const char*	szLast;
	bool		bFacility;

	szName.Init();
	GetPlainName(psBody->szName.Text(), &szName);
	bFacility = pcFacilities->HasKey(szName.Text());
	szLast = FindLastScope(szName.Text());
	if (!bFacility && (szLast != NULL))
	{
		bFacility = pcFacilities->HasKey(szName.Text(), (size)(szLast - szName.Text()));
	}
	szName.Kill();
	return bFacility;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is one of the pages naming the facilities: BaseLib's
// Existing Facilities (facilities.md) and Choosing a Collection
// (choosing.md).
//
//////////////////////////////////////////////////////////////////////////
bool CFacilityCopy::IsFacilityPage(const char* szFileName)
{
	return CAnalysis::HasPathPart(szFileName, "facilities.md", false) || CAnalysis::HasPathPart(szFileName, "choosing.md", false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody is in psFacility's folder (its library) or a member of
// its class: one of the library's own siblings (FindFirstClearBit beside
// FindFirstSetBit, CUTF16's beside CUTF8's), not a copy of it.  Two
// bodies alike in one library are NearDuplicate's.
//
//////////////////////////////////////////////////////////////////////////
bool CFacilityCopy::IsSibling(CCPPIndex* pcIndex, SCPPIndexBody* psBody, SCPPIndexBody* psFacility)
{
	CChars		szBody;
	CChars		szFacility;
	const char*	szBodyLast;
	const char*	szFacilityLast;
	bool		bSibling;

	if ((psBody->uiFile == psFacility->uiFile) || IsSameFolder(pcIndex->GetFileName(psBody->uiFile), pcIndex->GetFileName(psFacility->uiFile)))
	{
		return true;
	}
	szBody.Init();
	szFacility.Init();
	GetPlainName(psBody->szName.Text(), &szBody);
	GetPlainName(psFacility->szName.Text(), &szFacility);
	szBodyLast = FindLastScope(szBody.Text());
	szFacilityLast = FindLastScope(szFacility.Text());
	bSibling = false;
	if ((szBodyLast != NULL) && (szFacilityLast != NULL))
	{
		bSibling = ((szBodyLast - szBody.Text()) == (szFacilityLast - szFacility.Text())) && (strncmp(szBody.Text(), szFacility.Text(), (size)(szBodyLast - szBody.Text())) == 0);
	}
	szFacility.Kill();
	szBody.Kill();
	return bSibling;
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's key or a body's name without its template arguments and its
// parameters: "CArrayTemplate<M>::Add(M*)" is "CArrayTemplate::Add".
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: FindMarkdownParenthesisClose counts brackets as this does, for a link's ')' in Markdown.
void CFacilityCopy::GetPlainName(const char* szName, CChars* pszDest)
{
	int		iDepth;
	size	i;

	iDepth = 0;
	for (i = 0; szName[i] != '\0'; i++)
	{
		if (szName[i] == '<')
		{
			iDepth++;
		}
		else if (szName[i] == '>')
		{
			iDepth--;
		}
		else if (iDepth == 0)
		{
			if (szName[i] == '(')
			{
				break;
			}
			pszDest->Append(szName[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the last "::" of szName is, NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
const char* CFacilityCopy::FindLastScope(const char* szName)
{
	const char*	szLast;
	const char*	sz;

	szLast = NULL;
	for (sz = szName; *sz != '\0'; sz++)
	{
		if ((sz[0] == ':') && (sz[1] == ':'))
		{
			szLast = sz;
		}
	}
	return szLast;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two files' names are the same up to their last separator.
//
//////////////////////////////////////////////////////////////////////////
bool CFacilityCopy::IsSameFolder(const char* szFirst, const char* szSecond)
{
	size	uiLength;

	uiLength = GetFolderLength(szFirst);
	return (uiLength == GetFolderLength(szSecond)) && (strncmp(szFirst, szSecond, uiLength) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The length of szFileName up to its last separator ('/' or '\\', on
// every platform: an index's names may have either), 0 if it has none.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: CountBitsSingly is alike only in the shape of a loop that keeps a value when a test holds; nothing in it to share.
size CFacilityCopy::GetFolderLength(const char* szFileName)
{
	size	i;
	size	uiLength;

	uiLength = 0;
	for (i = 0; szFileName[i] != '\0'; i++)
	{
		if (IsPathSeparator(szFileName[i]))
		{
			uiLength = i;
		}
	}
	return uiLength;
}
