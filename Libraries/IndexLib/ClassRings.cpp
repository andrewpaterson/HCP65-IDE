/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayFloat64.h"
#include "CppCompilerLib/CPPIndex.h"
#include "ClassRings.h"


//A link kind's place in ranking a side's classes: base, value, contains, pointer, overrides, uses, body.
static const int	gaiClassRingKindRanks[CRK_NumKinds] = { 0, 4, 1, 3, 2, 5, 6 };

//What a link of each strength counts in a path's weight.
static const float64	gafClassRingStrengthWeights[CRST_None + 1] = { 1.0, 0.5, 0.25, 0.0 };

//The everyday classes known by name (the user, 2026-12-19): the object system, text and numbers.
static const char*	gaszClassRingObjects[] = { "CConstructable", "CBaseObject", "CKillable", "CEmbeddedObject", "CObject", "CUnknown",
											   "CObjectReader", "CObjectWriter", "CPointer", "Ptr", "_CForceVirtualSuper1", "_CForceVirtualSuper2", NULL };
static const char*	gaszClassRingText[] = { "CChars", NULL };
static const char*	gaszClassRingNumbers[] = { "SFixed", NULL };

//The geometric types: S, an optional number type, then a shape (SInt32Vec2, SFloat3x3, SBounds), and these.
static const char*	gaszClassRingGeometricNumbers[] = { "", "Int16", "Int32", "Int64", "Int", "UInt32", "Size", "Float32", "Float64", "Double", "Float", NULL };
static const char*	gaszClassRingGeometricShapes[] = { "Vec2", "Vec3", "Vec4", "3x3", "3x4", "4x3", "4x4", "Symmetric3x3", "Bounds", "Box", "Plane", "Ray", "RayHit",
													   "Sphere", "Triangle", NULL };
static const char*	gaszClassRingGeometric[] = { "SQuaternion", "CInt32Rect", "CFloat64Rect", "CRectangle", "CRay", "SBoundsTemplate", NULL };

//The collections: the headers in these folders named so, a trailing * any letters and digits.
static const char*	gaszClassRingCollectionFolders[] = { "/CommonLibraries/Libraries/BaseLib/", "/CommonLibraries/Libraries/StandardLib/",
														 "/CommonLibraries/Libraries/MicroprocessorLib/ArrayOwnedPtr", NULL };
static const char*	gaszClassRingCollectionFiles[] = { "Array*", "HashMap*", "HashSet*", "HashBlock", "MapBlock", "MapString*", "MapInt*", "MapLong*",
													   "MapPtrPtr", "MapPrimitive*", "MapTemplateTemplate", "MapNode", "MapObject", "MapCommonUnknown",
													   "MapUnknown*", "MapEntry", "Set", "SetBlock", "SetString", "SetTemplate", "SetNode", "SetObject",
													   "SetUnknown", "SetType", "ListBlock", "ListTemplate*", "ListCharsMinimal", "ListVariable",
													   "LinkedList*", "BaseLinkedListBlock", "SafeArrayBlock", "SafeLinkedListBlock", "TreeBlock",
													   "TreeTemplate", "RedBlackTree", "QueueTemplate", "CircularMemoryList", "UnionFind", NULL };

static const char*	gaszClassRingGroups[CRG_NumGroups] = { "", "objects", "text", "numbers", "geometric", "collections" };

#define CLASS_RING_STRONG_KINDS	((1 << CRK_Base) | (1 << CRK_Overrides) | (1 << CRK_Value) | (1 << CRK_Pointer) | (1 << CRK_Contains))
#define CLASS_RING_HELD_KINDS	((1 << CRK_Value) | (1 << CRK_Pointer) | (1 << CRK_Contains))


//A class as it is ranked: by its first measure, then its second, then its key.
struct SClassRingRank
{
	int32		iClass;
	int32		iFirst;
	float64		fSecond;
	const char*	szKey;
};


typedef CArrayTemplate<SClassRingRank>	CArrayClassRingRanks;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareClassRingRanks(const void* pvLeft, const void* pvRight)
{
	const SClassRingRank*	psLeft;
	const SClassRingRank*	psRight;

	psLeft = (const SClassRingRank*)pvLeft;
	psRight = (const SClassRingRank*)pvRight;
	if (psLeft->iFirst != psRight->iFirst)
	{
		return (psLeft->iFirst < psRight->iFirst) ? -1 : 1;
	}
	if (psLeft->fSecond != psRight->fSecond)
	{
		return (psLeft->fSecond < psRight->fSecond) ? -1 : 1;
	}
	return StringCompare(psLeft->szKey, psRight->szKey);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name is one of a table's.
//
//////////////////////////////////////////////////////////////////////////
static bool IsClassRingNameIn(const char* szName, const char** paszNames)
{
	size	i;

	for (i = 0; paszNames[i] != NULL; i++)
	{
		if (StringCompare(szName, paszNames[i]) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SClassRingChoice::Init(void)
{
	iCentre = -1;
	eSide = CRS_Out;
	aiShown.Init();
	aiCommon.Init();
	aiHidden.Init();
	aiOuter.Init();
	aiVias.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SClassRingChoice::Kill(void)
{
	aiVias.Kill();
	aiOuter.Kill();
	aiHidden.Kill();
	aiCommon.Kill();
	aiShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The relations' classes linked both ways, tests' left out, and each
// class's everyday group.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::Init(CClassRelations* pcRelations)
{
	SClassRelation*	psRelation;
	CArrayInt*		paiNeighbours;
	CArrayInt*		paiIn;
	uint32*			puiKinds;
	uint32			uiKinds;
	size			uiClasses;
	size			i;
	size			j;
	int64			lliKey;

	mpcRelations = pcRelations;
	mcLinkKinds.Init();
	maaiOut.Init();
	maaiIn.Init();
	maaiNeighbours.Init();
	maiGroups.Init();
	maiMarks.Init();
	miMark = 0;

	uiClasses = mpcRelations->NumClasses();
	for (i = 0; i < uiClasses; i++)
	{
		maaiOut.Add()->Init();
		maaiIn.Add()->Init();
		maaiNeighbours.Add()->Init();
		maiGroups.Add(FindGroup(GetKey((int32)i), mpcRelations->GetIndex()->GetFileName(mpcRelations->GetClass(i)->uiFile)));
		maiMarks.Add(0);
	}
	for (i = 0; i < mpcRelations->NumRelations(); i++)
	{
		psRelation = mpcRelations->GetRelation(i);
		if (mpcRelations->GetClass(psRelation->iFrom)->bTest || mpcRelations->GetClass(psRelation->iTo)->bTest)
		{
			continue;
		}
		lliKey = ((int64)psRelation->iFrom << 32) | (uint32)psRelation->iTo;
		puiKinds = (uint32*)mcLinkKinds.Get(lliKey);
		if (puiKinds)
		{
			*puiKinds |= 1 << psRelation->uiKind;
			continue;
		}
		uiKinds = 1 << psRelation->uiKind;
		mcLinkKinds.Put(lliKey, (int32*)&uiKinds);
		maaiOut.Get(psRelation->iFrom)->Add(psRelation->iTo);
		maaiIn.Get(psRelation->iTo)->Add(psRelation->iFrom);
	}
	for (i = 0; i < uiClasses; i++)
	{
		paiNeighbours = maaiNeighbours.Get(i);
		paiNeighbours->Copy(maaiOut.Get(i));
		Mark(paiNeighbours);
		paiIn = maaiIn.Get(i);
		for (j = 0; j < paiIn->NumElements(); j++)
		{
			if (maiMarks.GetValue(paiIn->GetValue(j)) != miMark)
			{
				paiNeighbours->Add(paiIn->GetValue(j));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::Kill(void)
{
	maiMarks.Kill();
	maiGroups.Kill();
	CClassRelations::KillLines(&maaiNeighbours);
	CClassRelations::KillLines(&maaiIn);
	CClassRelations::KillLines(&maaiOut);
	mcLinkKinds.Kill();
	mpcRelations = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The classes marked: a new mark, given to each of them.
//
//////////////////////////////////////////////////////////////////////////
int32 CClassRings::Mark(CArrayInt* paiClasses)
{
	size	i;

	miMark++;
	for (i = 0; i < paiClasses->NumElements(); i++)
	{
		maiMarks.SetValue(paiClasses->GetValue(i), miMark);
	}
	return miMark;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the classes have the last mark.
//
//////////////////////////////////////////////////////////////////////////
size CClassRings::CountMarked(CArrayInt* paiClasses)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < paiClasses->NumElements(); i++)
	{
		if (maiMarks.GetValue(paiClasses->GetValue(i)) == miMark)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddUnique(CArrayInt* paiDest, int32 iClass)
{
	if (paiDest->Find(iClass) == ARRAY_ELEMENT_NOT_FOUND)
	{
		paiDest->Add(iClass);
	}
}


const char* CClassRings::GetKey(int32 iClass) { return mpcRelations->GetClassKey(iClass); }
EClassRingGroup CClassRings::GetGroup(int32 iClass) { return (EClassRingGroup)maiGroups.GetValue(iClass); }


//////////////////////////////////////////////////////////////////////////
//
// The bits (1 << EClassRelationKind) linking one class to another, 0 if
// none do.
//
//////////////////////////////////////////////////////////////////////////
uint32 CClassRings::GetLinkKinds(int32 iFrom, int32 iTo)
{
	int32*	piKinds;

	piKinds = mcLinkKinds.Get(((int64)iFrom << 32) | (uint32)iTo);
	return piKinds ? (uint32)*piKinds : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How strongly two classes are linked, either way.
//
//////////////////////////////////////////////////////////////////////////
EClassRingStrength CClassRings::GetStrength(int32 iFrom, int32 iTo)
{
	uint32	uiKinds;

	uiKinds = GetLinkKinds(iFrom, iTo) | GetLinkKinds(iTo, iFrom);
	if (uiKinds & CLASS_RING_STRONG_KINDS)
	{
		return CRST_Strong;
	}
	if (uiKinds & (1 << CRK_Uses))
	{
		return CRST_Uses;
	}
	return uiKinds ? CRST_Body : CRST_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The links of a side of the centre: the classes it links to, or those
// linking to it.
//
//////////////////////////////////////////////////////////////////////////
CArrayInt* CClassRings::GetLinks(int32 iCentre, EClassRingSide eSide)
{
	return (eSide == CRS_Out) ? maaiOut.Get(iCentre) : maaiIn.Get(iCentre);
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds of the centre's link to a class on a side: the centre's to it
// out, its to the centre in.
//
//////////////////////////////////////////////////////////////////////////
uint32 CClassRings::GetSideKinds(int32 iCentre, EClassRingSide eSide, int32 iClass)
{
	return (eSide == CRS_Out) ? GetLinkKinds(iCentre, iClass) : GetLinkKinds(iClass, iCentre);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class is a step further on a side from a ring 1 class: the
// ring 1 class links to it out, it links to the ring 1 class in.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::IsOnward(int32 iVia, int32 iClass, EClassRingSide eSide)
{
	return GetSideKinds(iVia, eSide, iClass) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two classes are defined in the same folder.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::SameFolder(int32 iFirst, int32 iSecond)
{
	const char*	szFirst;
	const char*	szSecond;
	size		uiFirst;
	size		uiSecond;
	size		i;

	szFirst = mpcRelations->GetIndex()->GetFileName(mpcRelations->GetClass(iFirst)->uiFile);
	szSecond = mpcRelations->GetIndex()->GetFileName(mpcRelations->GetClass(iSecond)->uiFile);
	uiFirst = 0;
	for (i = 0; szFirst[i] != '\0'; i++)
	{
		uiFirst = IsPathSeparator(szFirst[i]) ? i : uiFirst;
	}
	uiSecond = 0;
	for (i = 0; szSecond[i] != '\0'; i++)
	{
		uiSecond = IsPathSeparator(szSecond[i]) ? i : uiSecond;
	}
	return (uiFirst == uiSecond) && (memcmp(szFirst, szSecond, uiFirst) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class counts down to the centre: it is everyday, and the
// centre is in neither its group nor its folder (browsing the object
// system or the collections mustn't crush them).
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::CountsDown(int32 iCentre, int32 iClass)
{
	EClassRingGroup	eGroup;

	eGroup = GetGroup(iClass);
	if ((eGroup == CRG_None) || (GetGroup(iCentre) == eGroup))
	{
		return false;
	}
	return !SameFolder(iCentre, iClass);
}


//////////////////////////////////////////////////////////////////////////
//
// What a path through a ring 1 class (iVia, one of paiFirst) adds to a
// class's importance to the centre, before the class's own counting down:
// 1 / log of the ring 1 class's links, times its two links' strengths,
// its share of links among the centre and ring 1, CLASS_RINGS_HUB / its
// fan-in if it is a hub, and CLASS_RINGS_DOWN if it is everyday.  Uses
// the marks.
//
//////////////////////////////////////////////////////////////////////////
float64 CClassRings::GetPathWeight(int32 iCentre, CArrayInt* paiFirst, int32 iVia, int32 iClass)
{
	CArrayInt*	paiLinks;
	size		uiFanIn;
	float64		fWeight;

	paiLinks = maaiNeighbours.Get(iVia);
	uiFanIn = maaiIn.Get(iVia)->NumElements();
	fWeight = gafClassRingStrengthWeights[GetStrength(iCentre, iVia)] * gafClassRingStrengthWeights[GetStrength(iVia, iClass)];
	if (uiFanIn > CLASS_RINGS_HUB)
	{
		fWeight *= (float64)CLASS_RINGS_HUB / (float64)uiFanIn;
	}
	Mark(paiFirst);
	maiMarks.SetValue(iCentre, miMark);
	fWeight *= (float64)CountMarked(paiLinks) / (float64)paiLinks->NumElements();
	if (CountsDown(iCentre, iVia))
	{
		fWeight *= CLASS_RINGS_DOWN;
	}
	return fWeight / log((paiLinks->NumElements() > 2) ? (float64)paiLinks->NumElements() : 2.0);
}


//////////////////////////////////////////////////////////////////////////
//
// The classes sorted by their keys.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::SortByKey(CArrayInt* paiClasses)
{
	CArrayClassRingRanks	asRanks;
	SClassRingRank*			psRank;
	size					i;

	asRanks.Init();
	for (i = 0; i < paiClasses->NumElements(); i++)
	{
		psRank = asRanks.Add();
		psRank->iClass = paiClasses->GetValue(i);
		psRank->iFirst = 0;
		psRank->fSecond = 0;
		psRank->szKey = GetKey(psRank->iClass);
	}
	asRanks.QuickSort(&CompareClassRingRanks);
	for (i = 0; i < asRanks.NumElements(); i++)
	{
		paiClasses->SetValue(i, asRanks.Get(i)->iClass);
	}
	asRanks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A side's ring 1: its everyday classes set apart (paiCommon), the rest
// ranked by their link's kind then by their share of links among the
// centre and its neighbours, the first uiBudget shown and the others
// hidden; an everyday ancestor (a base, or an ancestor whose virtuals the
// centre overrides) shown all the same, after them.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::ChooseRing1(int32 iCentre, EClassRingSide eSide, size uiBudget, CArrayInt* paiShown, CArrayInt* paiCommon, CArrayInt* paiHidden)
{
	CArrayClassRingRanks	asRanks;
	SClassRingRank*			psRank;
	CArrayInt*				paiLinks;
	CArrayInt*				paiTheirs;
	CArrayInt				aiCommon;
	size					i;
	size					uiKind;
	int32					iClass;
	uint32					uiKinds;

	paiLinks = GetLinks(iCentre, eSide);
	asRanks.Init();
	aiCommon.Init();
	for (i = 0; i < paiLinks->NumElements(); i++)
	{
		iClass = paiLinks->GetValue(i);
		if (CountsDown(iCentre, iClass))
		{
			aiCommon.Add(iClass);
			continue;
		}
		psRank = asRanks.Add();
		psRank->iClass = iClass;
		psRank->szKey = GetKey(iClass);
		psRank->iFirst = CRK_NumKinds;
		uiKinds = GetSideKinds(iCentre, eSide, iClass);
		for (uiKind = 0; uiKind < CRK_NumKinds; uiKind++)
		{
			if ((uiKinds & (1 << uiKind)) && (gaiClassRingKindRanks[uiKind] < psRank->iFirst))
			{
				psRank->iFirst = gaiClassRingKindRanks[uiKind];
			}
		}
		psRank->fSecond = 0;
	}

	//Each one's share of links among the centre and its neighbours.
	Mark(maaiNeighbours.Get(iCentre));
	maiMarks.SetValue(iCentre, miMark);
	for (i = 0; i < asRanks.NumElements(); i++)
	{
		psRank = asRanks.Get(i);
		paiTheirs = maaiNeighbours.Get(psRank->iClass);
		psRank->fSecond = -(float64)CountMarked(paiTheirs) / (float64)paiTheirs->NumElements();
	}
	asRanks.QuickSort(&CompareClassRingRanks);
	for (i = 0; i < asRanks.NumElements(); i++)
	{
		if (i < uiBudget)
		{
			paiShown->Add(asRanks.Get(i)->iClass);
		}
		else
		{
			paiHidden->Add(asRanks.Get(i)->iClass);
		}
	}
	asRanks.Kill();

	SortByKey(&aiCommon);
	for (i = 0; i < aiCommon.NumElements(); i++)
	{
		iClass = aiCommon.GetValue(i);
		if (GetSideKinds(iCentre, eSide, iClass) & ((1 << CRK_Base) | (1 << CRK_Overrides)))
		{
			paiShown->Add(iClass);
		}
		else
		{
			paiCommon->Add(iClass);
		}
	}
	aiCommon.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What one side's diagram of a class shows: ring 1 (at most uiSideBudget
// besides its everyday ancestors), its everyday classes and those past
// the budget, and ring 2 (at most uiOuterBudget) each with its ring 1
// class.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::Choose(int32 iCentre, EClassRingSide eSide, size uiSideBudget, size uiOuterBudget, SClassRingChoice* psDest)
{
	CArrayClassRingRanks	asRanks;
	SClassRingRank*			psRank;
	size					i;

	psDest->iCentre = iCentre;
	psDest->eSide = eSide;
	ChooseRing1(iCentre, eSide, uiSideBudget, &psDest->aiShown, &psDest->aiCommon, &psDest->aiHidden);
	ChooseOuter(iCentre, eSide, uiOuterBudget, psDest);

	//Ring 1 round the ring: by strength, then by key.
	asRanks.Init();
	for (i = 0; i < psDest->aiShown.NumElements(); i++)
	{
		psRank = asRanks.Add();
		psRank->iClass = psDest->aiShown.GetValue(i);
		psRank->iFirst = GetStrength(iCentre, psRank->iClass);
		psRank->fSecond = 0;
		psRank->szKey = GetKey(psRank->iClass);
	}
	asRanks.QuickSort(&CompareClassRingRanks);
	for (i = 0; i < asRanks.NumElements(); i++)
	{
		psDest->aiShown.SetValue(i, asRanks.Get(i)->iClass);
	}
	asRanks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ring 2: the classes a step further on the side from ring 1 (its shown
// and everyday classes), not linked to the centre, not in its file and
// not everyday, the uiBudget most important; each beside the shown ring 1
// class adding most to its importance (a tie to the stronger link, then
// by key), and left out if none is.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::ChooseOuter(int32 iCentre, EClassRingSide eSide, size uiBudget, SClassRingChoice* psChoice)
{
	CArrayInt				aiFirst;
	CArrayInt				aiIndexOf;
	CArrayClassRingRanks	asRanks;
	CArrayInt*				paiOnward;
	SClassRingRank*			psRank;
	size					i;
	size					j;
	int32					iVia;
	int32					iClass;
	int32					iBestVia;
	int32					iBestStrength;
	int32					iStrength;
	float64					fBest;
	float64					fWeight;
	uint32					uiCentreFile;

	if (uiBudget == 0)
	{
		return;
	}
	aiFirst.Init();
	aiFirst.Copy(&psChoice->aiShown);
	for (i = 0; i < psChoice->aiCommon.NumElements(); i++)
	{
		aiFirst.Add(psChoice->aiCommon.GetValue(i));
	}

	//The candidates and their scores, a path's weight added for each ring 1 class leading on to one.
	uiCentreFile = mpcRelations->GetClass(iCentre)->uiFile;
	aiIndexOf.Init();
	aiIndexOf.Resize(mpcRelations->NumClasses());
	aiIndexOf.SetArrayValues(-1);
	asRanks.Init();
	for (i = 0; i < aiFirst.NumElements(); i++)
	{
		iVia = aiFirst.GetValue(i);
		paiOnward = (eSide == CRS_Out) ? maaiOut.Get(iVia) : maaiIn.Get(iVia);
		for (j = 0; j < paiOnward->NumElements(); j++)
		{
			iClass = paiOnward->GetValue(j);
			if ((iClass == iCentre) || (GetStrength(iCentre, iClass) != CRST_None) || (mpcRelations->GetClass(iClass)->uiFile == uiCentreFile) ||
				CountsDown(iCentre, iClass))
			{
				continue;
			}
			if (aiIndexOf.GetValue(iClass) < 0)
			{
				aiIndexOf.SetValue(iClass, (int)asRanks.NumElements());
				psRank = asRanks.Add();
				psRank->iClass = iClass;
				psRank->iFirst = 0;
				psRank->fSecond = 0;
				psRank->szKey = GetKey(iClass);
			}
			asRanks.Get(aiIndexOf.GetValue(iClass))->fSecond -= GetPathWeight(iCentre, &aiFirst, iVia, iClass);
		}
	}
	asRanks.QuickSort(&CompareClassRingRanks);

	for (i = 0; (i < asRanks.NumElements()) && (i < uiBudget); i++)
	{
		iClass = asRanks.Get(i)->iClass;
		iBestVia = -1;
		iBestStrength = CRST_None;
		fBest = 0;
		for (j = 0; j < psChoice->aiShown.NumElements(); j++)
		{
			iVia = psChoice->aiShown.GetValue(j);
			if (!IsOnward(iVia, iClass, eSide))
			{
				continue;
			}
			fWeight = floor(GetPathWeight(iCentre, &aiFirst, iVia, iClass) * 1000000.0 + 0.5);
			iStrength = GetStrength(iVia, iClass);
			if ((iBestVia < 0) || (fWeight > fBest) || ((fWeight == fBest) && ((iStrength < iBestStrength) ||
				((iStrength == iBestStrength) && (StringCompare(GetKey(iVia), GetKey(iBestVia)) < 0)))))
			{
				iBestVia = iVia;
				iBestStrength = iStrength;
				fBest = fWeight;
			}
		}
		if (iBestVia >= 0)
		{
			psChoice->aiOuter.Add(iClass);
			psChoice->aiVias.Add(iBestVia);
		}
	}
	asRanks.Kill();
	aiIndexOf.Kill();
	aiFirst.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One side's ring diagram of a class, unplaced: the centre (ring 0), ring
// 1 and ring 2, their lines and labels, and with bKey the key to the
// lines (the website's).  The fonts (if not NULL) measure the rows of
// the centre's lists.  False if the class isn't one of the relations' or
// is a test's.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::Build(int32 iCentre, EClassRingSide eSide, bool bKey, CDiagramFonts* pcFonts, CDiagram* pcDest)
{
	SClassRingChoice	sChoice;
	SClassRingChoice	sOut;
	SClassRingChoice*	psOut;
	SDiagramBox*		psBox;
	CArrayInt			aiFieldsHolding;
	CArrayInt			aiHeld;
	CArrayInt			aiByValue;
	CArrayInt			aiBoxes;
	EClassRingStrength	eStrength;
	size				uiCentre;
	size				uiBox;
	size				uiVia;
	size				i;
	int32				iClass;

	if ((iCentre < 0) || ((size)iCentre >= mpcRelations->NumClasses()) || mpcRelations->GetClass(iCentre)->bTest)
	{
		return false;
	}
	sChoice.Init();
	Choose(iCentre, eSide, CLASS_RINGS_SIDE_BUDGET, CLASS_RINGS_OUTER_BUDGET, &sChoice);
	sOut.Init();
	psOut = &sChoice;
	if (eSide == CRS_In)
	{
		Choose(iCentre, CRS_Out, CLASS_RINGS_SIDE_BUDGET, 0, &sOut);
		psOut = &sOut;
	}

	//The centre: the same box on both sides.
	aiFieldsHolding.Init();
	aiHeld.Init();
	aiByValue.Init();
	uiCentre = AddCentre(iCentre, &psOut->aiShown, pcDest, &aiFieldsHolding, &aiHeld, &aiByValue);
	AddSideNotes(pcDest, pcFonts, uiCentre, CRS_Out, iCentre, &psOut->aiCommon, &psOut->aiHidden);
	if (eSide == CRS_In)
	{
		AddSideNotes(pcDest, pcFonts, uiCentre, CRS_In, iCentre, &sChoice.aiCommon, &sChoice.aiHidden);
	}

	aiBoxes.Init();
	for (i = 0; i < sChoice.aiShown.NumElements(); i++)
	{
		iClass = sChoice.aiShown.GetValue(i);
		uiBox = pcDest->AddBox(GetKey(iClass), DBS_Box);
		psBox = pcDest->GetBox(uiBox);
		psBox->uiRing = 1;
		eStrength = GetStrength(iCentre, iClass);
		psBox->uiBorder = (eStrength == CRST_Uses) ? DBB_Dashed : ((eStrength == CRST_Body) ? DBB_Dotted : DBB_Solid);
		pcDest->AddText(uiBox, GetKey(iClass), DF_Text, DTK_Title);
		aiBoxes.Add((int)uiBox);
	}
	for (i = 0; i < sChoice.aiOuter.NumElements(); i++)
	{
		iClass = sChoice.aiOuter.GetValue(i);
		uiBox = pcDest->AddBox(GetKey(iClass), DBS_Minor);
		pcDest->GetBox(uiBox)->uiRing = 2;
		pcDest->AddText(uiBox, GetKey(iClass), DF_Text, DTK_Title);
	}
	for (i = 0; i < sChoice.aiShown.NumElements(); i++)
	{
		AddRing1Line(&sChoice, pcDest, (size)aiBoxes.GetValue(i), sChoice.aiShown.GetValue(i), &aiFieldsHolding, &aiHeld, &aiByValue);
	}
	for (i = 0; i < sChoice.aiOuter.NumElements(); i++)
	{
		uiBox = aiBoxes.NumElements() + 1 + i;
		uiVia = (size)aiBoxes.GetValue(sChoice.aiShown.Find(sChoice.aiVias.GetValue(i)));
		if (eSide == CRS_Out)
		{
			pcDest->AddLine(uiVia, uiBox, DLS_Outer, DA_Triangle);
		}
		else
		{
			pcDest->AddLine(uiBox, uiVia, DLS_Outer, DA_Triangle);
		}
	}
	if (bKey)
	{
		AddKey(pcDest);
	}

	aiBoxes.Kill();
	aiByValue.Kill();
	aiHeld.Kill();
	aiFieldsHolding.Kill();
	sOut.Kill();
	sChoice.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The centre's box: its name, then its fields but those holding a ring 1
// class of the out side (paiOutShown; they label its line: each field,
// its class and whether by value into paiFieldsHolding, paiHeld and
// paiByValue), the first CLASS_RINGS_FIELD_BUDGET and the rest summed up.
//
//////////////////////////////////////////////////////////////////////////
size CClassRings::AddCentre(int32 iCentre, CArrayInt* paiOutShown, CDiagram* pcDest, CArrayInt* paiFieldsHolding, CArrayInt* paiHeld, CArrayInt* paiByValue)
{
	CArrayInt		aiFields;
	CArrayChars		aszFolded;
	CChars			szText;
	CChars			szType;
	size			uiBox;
	size			uiShown;
	size			i;
	size			j;
	int32			iField;
	bool			bByValue;
	bool			bHeld;

	uiBox = pcDest->AddBox(GetKey(iCentre), DBS_Centre);
	pcDest->AddText(uiBox, GetKey(iCentre), DF_TextBold, DTK_Title);

	aiFields.Init();
	mpcRelations->GetFields(iCentre, &aiFields);
	aszFolded.Init();
	uiShown = 0;
	for (i = 0; i < aiFields.NumElements(); i++)
	{
		iField = aiFields.GetValue(i);
		bHeld = false;
		for (j = 0; (j < paiOutShown->NumElements()) && !bHeld; j++)
		{
			bHeld = HoldsBy(iCentre, iField, paiOutShown->GetValue(j), &bByValue);
			if (bHeld)
			{
				paiFieldsHolding->Add(iField);
				paiHeld->Add(paiOutShown->GetValue(j));
				paiByValue->Add(bByValue ? 1 : 0);
			}
		}
		if (bHeld)
		{
			continue;
		}
		szType.Init();
		mpcRelations->ReadFieldType(iField, &szType);
		if (uiShown < CLASS_RINGS_FIELD_BUDGET)
		{
			if (uiShown == 0)
			{
				pcDest->AddText(uiBox, "", DF_CodeSmall, DTK_Separator);
			}
			szText.Init(szType);
			szText.Append('\t');
			AppendClassRelationMemberName(mpcRelations->GetIndex()->GetSymbol(iField)->mszKey.Text(), &szText);
			pcDest->AddText(uiBox, szText.Text(), DF_CodeSmall, DTK_Field, 0, mpcRelations->GetIndex()->GetSymbol(iField)->mszKey.Text());
			szText.Kill();
			uiShown++;
		}
		else
		{
			aszFolded.Add(szType.Text());
		}
		szType.Kill();
	}
	AddFoldedFields(pcDest, uiBox, &aszFolded);
	aszFolded.Kill();
	aiFields.Kill();
	return uiBox;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field of the holder holds a class (by value into *pbByValue:
// by value, or in a collection of values).
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::HoldsBy(int32 iHolder, int32 iField, int32 iHeld, bool* pbByValue)
{
	CArrayClassRelationMembers	asMembers;
	SClassRelationMember*		psMember;
	size						i;
	int							iKind;
	bool						bHolds;

	bHolds = false;
	*pbByValue = false;
	for (iKind = CRK_Value; iKind <= CRK_Contains; iKind++)
	{
		asMembers.Init();
		mpcRelations->GetMembers(mpcRelations->FindRelation(iHolder, iHeld, (EClassRelationKind)iKind), &asMembers);
		for (i = 0; i < asMembers.NumElements(); i++)
		{
			psMember = asMembers.Get(i);
			if (psMember->iMember == iField)
			{
				bHolds = true;
				*pbByValue = *pbByValue || (iKind == CRK_Value) || ((iKind == CRK_Contains) && !psMember->bPointers);
			}
		}
		asMembers.Kill();
	}
	return bHolds;
}


//////////////////////////////////////////////////////////////////////////
//
// The fields not listed, summed up: how many, and their commonest types
// (at most 3).
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddFoldedFields(CDiagram* pcDest, size uiBox, CArrayChars* paszTypes)
{
	CArrayChars				aszTypes;
	CArrayInt				aiCounts;
	CArrayClassRingRanks	asRanks;
	SClassRingRank*			psRank;
	CChars					szText;
	size					i;
	size					uiType;

	if (paszTypes->NumElements() == 0)
	{
		return;
	}
	aszTypes.Init();
	aiCounts.Init();
	for (i = 0; i < paszTypes->NumElements(); i++)
	{
		uiType = aszTypes.GetIndex(paszTypes->GetText(i));
		if (uiType == ARRAY_ELEMENT_NOT_FOUND)
		{
			aszTypes.Add(paszTypes->GetText(i));
			aiCounts.Add(1);
		}
		else
		{
			aiCounts.SetValue(uiType, aiCounts.GetValue(uiType) + 1);
		}
	}
	asRanks.Init();
	for (i = 0; i < aszTypes.NumElements(); i++)
	{
		psRank = asRanks.Add();
		psRank->iClass = (int32)i;
		psRank->iFirst = -aiCounts.GetValue(i);
		psRank->fSecond = 0;
		psRank->szKey = aszTypes.GetText(i);
	}
	asRanks.QuickSort(&CompareClassRingRanks);
	szText.Init("+");
	szText.Append(paszTypes->NumElements());
	szText.Append(" more fields: ");
	for (i = 0; (i < asRanks.NumElements()) && (i < 3); i++)
	{
		psRank = asRanks.Get(i);
		szText.Append((i > 0) ? ", " : "");
		szText.Append(-psRank->iFirst);
		szText.Append(' ');
		szText.Append(psRank->szKey);
	}
	if (asRanks.NumElements() > 3)
	{
		szText.Append(", ...");
	}
	pcDest->AddText(uiBox, szText.Text(), DF_TextSmall, DTK_Note);
	szText.Kill();
	asRanks.Kill();
	aiCounts.Kill();
	aszTypes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A side's notes in the centre's box: its everyday classes ("also uses:"
// or "also used by:", then their keys in rows at most
// CLASS_RINGS_NOTE_UNITS wide, or CLASS_RINGS_NOTE_WIDTH characters
// without fonts), and how many are past its budget by strength.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddSideNotes(CDiagram* pcDest, CDiagramFonts* pcFonts, size uiBox, EClassRingSide eSide, int32 iCentre, CArrayInt* paiCommon, CArrayInt* paiHidden)
{
	CChars		szRow;
	CChars		szLonger;
	size		i;
	bool		bWider;
	size		auiCounts[CRST_None + 1];
	const char*	szKey;

	if (paiCommon->NumElements() > 0)
	{
		pcDest->AddText(uiBox, (eSide == CRS_Out) ? "also uses:" : "also used by:", DF_TextSmall, DTK_Note);
		szRow.Init();
		for (i = 0; i < paiCommon->NumElements(); i++)
		{
			szKey = GetKey(paiCommon->GetValue(i));
			szLonger.Init(szRow);
			szLonger.Append(", ")->Append(szKey);
			bWider = pcFonts ? (pcFonts->MeasureWidth(DF_TextSmall, szLonger.Text()) > CLASS_RINGS_NOTE_UNITS) : (szLonger.Length() > CLASS_RINGS_NOTE_WIDTH);
			szLonger.Kill();
			if (!szRow.Empty() && bWider)
			{
				szRow.Append(',');
				pcDest->AddText(uiBox, szRow.Text(), DF_TextSmall, DTK_Note);
				szRow.ReInit();
			}
			else if (!szRow.Empty())
			{
				szRow.Append(", ");
			}
			szRow.Append(szKey);
		}
		pcDest->AddText(uiBox, szRow.Text(), DF_TextSmall, DTK_Note);
		szRow.Kill();
	}
	if (paiHidden->NumElements() > 0)
	{
		for (i = 0; i <= CRST_None; i++)
		{
			auiCounts[i] = 0;
		}
		for (i = 0; i < paiHidden->NumElements(); i++)
		{
			auiCounts[GetStrength(iCentre, paiHidden->GetValue(i))]++;
		}
		szRow.Init("+");
		szRow.Append(paiHidden->NumElements());
		szRow.Append((eSide == CRS_Out) ? " more used: " : " more users: ");
		szRow.Append(auiCounts[CRST_Strong])->Append(" strong, ")->Append(auiCounts[CRST_Uses])->Append(" uses, ");
		szRow.Append(auiCounts[CRST_Body])->Append(" body");
		pcDest->AddText(uiBox, szRow.Text(), DF_TextSmall, DTK_Note);
		szRow.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A ring 1 class's line to the centre (from the centre out, to it in),
// its style and its label: a base a solid line and a hollow triangle; an
// ancestor whose virtuals it only overrides dashed with the triangle,
// labelled with the overriding functions; a class held labelled with the
// fields holding it, heavy if by value; one used labelled with the
// functions declaring it, or naming it in their bodies most.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddRing1Line(SClassRingChoice* psChoice, CDiagram* pcDest, size uiBox, int32 iClass, CArrayInt* paiFieldsHolding, CArrayInt* paiHeld, CArrayInt* paiByValue)
{
	CChars				szLabel;
	EClassRingStrength	eStrength;
	EDiagramLineStyle	eStyle;
	EDiagramArrow		eHead;
	uint32				uiKinds;
	size				uiLine;
	size				i;
	int32				iCentre;
	int32				iUser;
	int32				iUsed;
	bool				bByValue;

	iCentre = psChoice->iCentre;
	uiKinds = GetSideKinds(iCentre, psChoice->eSide, iClass);
	eStrength = GetStrength(iCentre, iClass);
	szLabel.Init();
	bByValue = false;
	if (psChoice->eSide == CRS_Out)
	{
		for (i = 0; i < paiFieldsHolding->NumElements(); i++)
		{
			if (paiHeld->GetValue(i) == iClass)
			{
				szLabel.Append(szLabel.Empty() ? "" : ", ");
				AppendClassRelationMemberName(mpcRelations->GetIndex()->GetSymbol(paiFieldsHolding->GetValue(i))->mszKey.Text(), &szLabel);
				bByValue = bByValue || (paiByValue->GetValue(i) != 0);
			}
		}
	}

	eHead = DA_Triangle;
	iUser = (psChoice->eSide == CRS_Out) ? iCentre : iClass;
	iUsed = (psChoice->eSide == CRS_Out) ? iClass : iCentre;
	if (uiKinds & (1 << CRK_Base))
	{
		eStyle = DLS_Base;
		eHead = DA_HollowTriangle;
	}
	else if ((uiKinds & (1 << CRK_Overrides)) && !(uiKinds & CLASS_RING_HELD_KINDS))
	{
		eStyle = DLS_Overrides;
		eHead = DA_HollowTriangle;
		szLabel.ReInit();
		AddFunctionLabels(iUser, iUsed, CRK_Overrides, false, &szLabel);
	}
	else
	{
		if ((psChoice->eSide == CRS_In) && (eStrength == CRST_Strong))
		{
			AddFieldLabels(iClass, iCentre, &szLabel, &bByValue);
		}
		if (eStrength == CRST_Body)
		{
			szLabel.ReInit();
			AddFunctionLabels(iUser, iUsed, CRK_Body, true, &szLabel);
		}
		else if (eStrength == CRST_Uses)
		{
			szLabel.ReInit();
			AddFunctionLabels(iUser, iUsed, CRK_Uses, true, &szLabel);
		}
		eStyle = (eStrength == CRST_Strong) ? (bByValue ? DLS_Value : DLS_Holds) : ((eStrength == CRST_Uses) ? DLS_Uses : DLS_Body);
	}

	if (psChoice->eSide == CRS_Out)
	{
		uiLine = pcDest->AddLine(0, uiBox, eStyle, eHead, DA_None, szLabel.Empty() ? NULL : szLabel.Text());
	}
	else
	{
		uiLine = pcDest->AddLine(uiBox, 0, eStyle, eHead, DA_None, szLabel.Empty() ? NULL : szLabel.Text());
	}
	pcDest->GetLine(uiLine)->uiLabelFont = DF_CodeSmall;
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A holder's fields holding a class, as a line's label: at most
// CLASS_RINGS_LABEL_ROWS, those by value first, each as declared.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddFieldLabels(int32 iHolder, int32 iHeld, CChars* pszLabel, bool* pbByValue)
{
	CArrayInt	aiFields;
	CArrayInt	aiByValue;
	CArrayInt	aiOthers;
	size		i;
	size		uiRows;
	bool		bByValue;

	aiFields.Init();
	mpcRelations->GetFields(iHolder, &aiFields);
	aiByValue.Init();
	aiOthers.Init();
	for (i = 0; i < aiFields.NumElements(); i++)
	{
		if (HoldsBy(iHolder, aiFields.GetValue(i), iHeld, &bByValue))
		{
			if (bByValue)
			{
				aiByValue.Add(aiFields.GetValue(i));
			}
			else
			{
				aiOthers.Add(aiFields.GetValue(i));
			}
		}
	}
	*pbByValue = *pbByValue || (aiByValue.NumElements() > 0);
	for (i = 0; i < aiOthers.NumElements(); i++)
	{
		aiByValue.Add(aiOthers.GetValue(i));
	}
	uiRows = 0;
	for (i = 0; (i < aiByValue.NumElements()) && (uiRows < CLASS_RINGS_LABEL_ROWS); i++)
	{
		if (!pszLabel->Empty())
		{
			pszLabel->Append('\n');
		}
		AppendClassRelationMemberName(mpcRelations->GetIndex()->GetSymbol(aiByValue.GetValue(i))->mszKey.Text(), pszLabel);
		uiRows++;
	}
	aiOthers.Kill();
	aiByValue.Kill();
	aiFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The member functions making a link, as a line's label, each "Name()"
// once (overloads together): at most CLASS_RINGS_LABEL_ROWS, those naming
// the class most first with bByCount, else as declared.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddFunctionLabels(int32 iFrom, int32 iTo, EClassRelationKind eKind, bool bByCount, CChars* pszLabel)
{
	CArrayClassRelationMembers	asMembers;
	CArrayChars					aszNames;
	CArrayInt					aiCounts;
	CArrayClassRingRanks		asRanks;
	SClassRingRank*				psRank;
	CCPPIndexSymbol*			pcFunction;
	SCPPIndexLocation*			psDeclaration;
	CChars						szName;
	size						i;
	size						uiName;
	float64						fPlace;
	CArrayFloat64				afPlaces;

	asMembers.Init();
	mpcRelations->GetMembers(mpcRelations->FindRelation(iFrom, iTo, eKind), &asMembers);
	aszNames.Init();
	aiCounts.Init();
	afPlaces.Init();
	for (i = 0; i < asMembers.NumElements(); i++)
	{
		pcFunction = mpcRelations->GetIndex()->GetSymbol(asMembers.Get(i)->iMember);
		szName.Init();
		AppendClassRelationMemberName(pcFunction->mszKey.Text(), &szName);
		psDeclaration = pcFunction->GetDeclaration() ? pcFunction->GetDeclaration() : pcFunction->GetDefinition();
		fPlace = psDeclaration ? (float64)(((int64)psDeclaration->uiFile << 32) | (uint32)psDeclaration->iLine) : 0;
		uiName = aszNames.GetIndex(szName.Text());
		if (uiName == ARRAY_ELEMENT_NOT_FOUND)
		{
			aszNames.Add(szName.Text());
			aiCounts.Add(asMembers.Get(i)->iCount);
			afPlaces.Add(fPlace);
		}
		else
		{
			aiCounts.SetValue(uiName, aiCounts.GetValue(uiName) + asMembers.Get(i)->iCount);
			if (fPlace < afPlaces.GetValue(uiName))
			{
				afPlaces.SetValue(uiName, fPlace);
			}
		}
		szName.Kill();
	}
	asRanks.Init();
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		psRank = asRanks.Add();
		psRank->iClass = (int32)i;
		psRank->iFirst = bByCount ? -aiCounts.GetValue(i) : 0;
		psRank->fSecond = bByCount ? 0 : afPlaces.GetValue(i);
		psRank->szKey = aszNames.GetText(i);
	}
	asRanks.QuickSort(&CompareClassRingRanks);
	for (i = 0; (i < asRanks.NumElements()) && (i < CLASS_RINGS_LABEL_ROWS); i++)
	{
		if (!pszLabel->Empty())
		{
			pszLabel->Append('\n');
		}
		pszLabel->Append(asRanks.Get(i)->szKey);
		pszLabel->Append("()");
	}
	asRanks.Kill();
	afPlaces.Kill();
	aiCounts.Kill();
	aszNames.Kill();
	asMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The key to the lines, the website's: what each kind of line means.
//
//////////////////////////////////////////////////////////////////////////
void CClassRings::AddKey(CDiagram* pcDest)
{
	pcDest->AddKey(DLS_Base, DA_HollowTriangle, "derives from it");
	pcDest->AddKey(DLS_Overrides, DA_HollowTriangle, "overrides the virtuals of an ancestor further up: the functions");
	pcDest->AddKey(DLS_Value, DA_Triangle, "held by value: the field");
	pcDest->AddKey(DLS_Holds, DA_Triangle, "a pointer (*, Ptr, a collection of them): the field");
	pcDest->AddKey(DLS_Uses, DA_Triangle, "named in declarations: the functions declaring it");
	pcDest->AddKey(DLS_Body, DA_Triangle, "named only in bodies: the functions using it");
	pcDest->AddKey(DLS_Outer, DA_Triangle, "one step further out");
}


//////////////////////////////////////////////////////////////////////////
//
// A class's everyday group by its key and its file: the object system,
// text and numbers by name, the geometric types by name, the collections
// by their headers.
//
//////////////////////////////////////////////////////////////////////////
EClassRingGroup CClassRings::FindGroup(const char* szName, const char* szFile)
{
	if (IsClassRingNameIn(szName, gaszClassRingObjects))
	{
		return CRG_Objects;
	}
	if (IsClassRingNameIn(szName, gaszClassRingText))
	{
		return CRG_Text;
	}
	if (IsClassRingNameIn(szName, gaszClassRingNumbers))
	{
		return CRG_Numbers;
	}
	if (IsGeometricName(szName))
	{
		return CRG_Geometric;
	}
	return IsCollectionFile(szFile) ? CRG_Collections : CRG_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class's name is a geometric type's: S, an optional number
// type, then a shape (SInt32Vec2, SFloat3x3, SBounds), or one of the
// rectangles, rays and quaternions.
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::IsGeometricName(const char* szName)
{
	size	i;
	size	uiLength;

	if (IsClassRingNameIn(szName, gaszClassRingGeometric))
	{
		return true;
	}
	if (szName[0] != 'S')
	{
		return false;
	}
	for (i = 0; gaszClassRingGeometricNumbers[i] != NULL; i++)
	{
		uiLength = StrLen(gaszClassRingGeometricNumbers[i]);
		if ((memcmp(&szName[1], gaszClassRingGeometricNumbers[i], uiLength) == 0) && IsClassRingNameIn(&szName[1 + uiLength], gaszClassRingGeometricShapes))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class's header is one of BaseLib's or StandardLib's
// collections' (Array*.h, HashMap*.h, MapString*.h, LinkedList*.h ...).
//
//////////////////////////////////////////////////////////////////////////
bool CClassRings::IsCollectionFile(const char* szFile)
{
	CChars		szPath;
	size		i;
	size		uiName;
	size		uiLength;
	size		uiPattern;
	const char*	szPattern;
	bool		bFolder;
	bool		bFound;

	szPath.Init(szFile);
	szPath.Replace('\\', '/');
	bFolder = false;
	for (i = 0; (gaszClassRingCollectionFolders[i] != NULL) && !bFolder; i++)
	{
		bFolder = szPath.Contains(gaszClassRingCollectionFolders[i]);
	}
	uiLength = szPath.Length();
	if (!bFolder || !szPath.EndsWith(".h"))
	{
		szPath.Kill();
		return false;
	}
	uiName = szPath.FindFromEnd('/') + 1;
	uiLength -= 2;
	bFound = false;
	for (i = 0; (gaszClassRingCollectionFiles[i] != NULL) && !bFound; i++)
	{
		szPattern = gaszClassRingCollectionFiles[i];
		uiPattern = StrLen(szPattern);
		if (szPattern[uiPattern - 1] == '*')
		{
			bFound = (uiLength - uiName >= uiPattern - 1) && (memcmp(&szPath.Text()[uiName], szPattern, uiPattern - 1) == 0);
			for (uiPattern = uiName + uiPattern - 1; bFound && (uiPattern < uiLength); uiPattern++)
			{
				bFound = IsAsciiNameCharacter(szPath.Text()[uiPattern]);
			}
		}
		else
		{
			bFound = (uiLength - uiName == uiPattern) && (memcmp(&szPath.Text()[uiName], szPattern, uiPattern) == 0);
		}
	}
	szPath.Kill();
	return bFound;
}


const char* CClassRings::GetGroupName(EClassRingGroup eGroup) { return ((eGroup >= 0) && (eGroup < CRG_NumGroups)) ? gaszClassRingGroups[eGroup] : "?"; }
