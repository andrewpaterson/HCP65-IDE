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
#ifndef __CLASS_RINGS_H__
#define __CLASS_RINGS_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Chars.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "SupportLib/Diagram.h"
#include "SupportLib/DiagramFonts.h"
#include "ClassRelations.h"


#define CLASS_RINGS_SIDE_BUDGET		16		//Ring 1's classes drawn on a side, beyond its everyday ancestors.
#define CLASS_RINGS_OUTER_BUDGET	12		//Ring 2's classes drawn: the most important.
#define CLASS_RINGS_FIELD_BUDGET	8		//The centre's own fields listed; the rest summed up.
#define CLASS_RINGS_LABEL_ROWS		3		//The members a line's label names, one a row.
#define CLASS_RINGS_NOTE_UNITS		1040	//The widest row of the centre's lists of everyday classes, in the small text font: the prototype's 260 px.
#define CLASS_RINGS_NOTE_WIDTH		36		//Its characters, without the fonts to measure it.
#define CLASS_RINGS_HUB				50		//A class this many link to counts CLASS_RINGS_HUB / its fan-in on the way to another.
#define CLASS_RINGS_DOWN			0.1		//What an everyday class counts, as a pick and on the way to one.


//The two diagrams of a class: what it derives from, holds and uses, and what derives from, holds and uses it.
enum EClassRingSide
{
	CRS_Out,
	CRS_In
};


//The groups of everyday classes: being linked to one says little about a class, so they count down (CClassRings).
enum EClassRingGroup
{
	CRG_None,
	CRG_Objects,
	CRG_Text,
	CRG_Numbers,
	CRG_Geometric,
	CRG_Collections,

	CRG_NumGroups
};


//How strongly two classes are linked, either way: what a class is and holds, its interface, its implementation.
enum EClassRingStrength
{
	CRST_Strong,
	CRST_Uses,
	CRST_Body,

	CRST_None
};


//What one side's diagram of a class shows, by the classes' places in CClassRelations.
struct SClassRingChoice
{
	int32			iCentre;
	EClassRingSide	eSide;
	CArrayInt		aiShown;	//Ring 1 drawn, in its order round the ring: by strength, then by key.
	CArrayInt		aiCommon;	//The side's everyday classes, listed in the centre's box.
	CArrayInt		aiHidden;	//The side's classes past its budget, counted in the centre's box.
	CArrayInt		aiOuter;	//Ring 2, the most important first.
	CArrayInt		aiVias;		//Each ring 2 class's ring 1 class, its line's other end.

	void	Init(void);
	void	Kill(void);
};


//Design page: Docs/ide/design/code-model.md
//Chooses what a class's ring diagrams show and builds them as SupportLib's diagram model, for the IDE's class explorer
//and the website's class pages alike (CDiagramRingLayout lays them out).  The rules are the user's, settled class by
//class over HCP65-IDE's prototype (reports/Class explorer measurements, rings.py and radial.py):
//  Ring 1 is one side's links of the centre, at most CLASS_RINGS_SIDE_BUDGET, ranked by their link's kind (base,
//  value, contains, pointer, overrides, uses, body) then by their share of links among the centre and its
//  neighbours; the everyday classes are listed in the centre's box, but an everyday ancestor gets its own box.
//  Ring 2 is the CLASS_RINGS_OUTER_BUDGET most important classes a step further on the same side, not everyday ones:
//  importance is Adamic-Adar, each path through a ring 1 class weighted by its two links' strengths (strong 1, uses
//  0.5, body 0.25), by the ring 1 class's share of links among the centre and ring 1, by CLASS_RINGS_HUB / its
//  fan-in if it is a hub, and by CLASS_RINGS_DOWN if it is everyday; each hangs off the ring 1 class adding most.
//  An everyday class (objects, text, numbers, geometric types, collections) counts down only from a centre outside
//  its group and its folder.
//  The centre's box has its own fields (but those holding a ring 1 class of the out side, which label its line), the
//  first CLASS_RINGS_FIELD_BUDGET and a sum of the rest, then each side's everyday classes and the count past its
//  budget.  A line is labelled with the fields holding the class, or the member functions declaring it, naming it in
//  their bodies or overriding its virtual functions, at most CLASS_RINGS_LABEL_ROWS.
class CClassRings
{
protected:
	CClassRelations*			mpcRelations;
	CHashMapLongTemplate<int32>	mcLinkKinds;	//From << 32 | to: the bits (1 << EClassRelationKind) linking them.
	CArrayClassRelationLines	maaiOut;		//Each class's classes it links to, tests' left out.
	CArrayClassRelationLines	maaiIn;			//Each class's classes linking to it.
	CArrayClassRelationLines	maaiNeighbours;	//Each class's classes linked either way.
	CArrayInt					maiGroups;		//Each class's EClassRingGroup.
	CArrayInt					maiMarks;		//Each class's mark, miMark if it is in the set being asked about.
	int32						miMark;

public:
	void			Init(CClassRelations* pcRelations);
	void			Kill(void);

	void			Choose(int32 iCentre, EClassRingSide eSide, size uiSideBudget, size uiOuterBudget, SClassRingChoice* psDest);
	bool			Build(int32 iCentre, EClassRingSide eSide, bool bKey, CDiagramFonts* pcFonts, CDiagram* pcDest);

	EClassRingGroup		GetGroup(int32 iClass);
	bool				CountsDown(int32 iCentre, int32 iClass);
	EClassRingStrength	GetStrength(int32 iFrom, int32 iTo);
	uint32				GetLinkKinds(int32 iFrom, int32 iTo);
	float64				GetPathWeight(int32 iCentre, CArrayInt* paiFirst, int32 iVia, int32 iClass);

	static EClassRingGroup	FindGroup(const char* szName, const char* szFile);
	static bool				IsCollectionFile(const char* szFile);
	static bool				IsGeometricName(const char* szName);
	static const char*		GetGroupName(EClassRingGroup eGroup);

protected:
	void			AddUnique(CArrayInt* paiDest, int32 iClass);
	int32			Mark(CArrayInt* paiClasses);
	size			CountMarked(CArrayInt* paiClasses);
	CArrayInt*		GetLinks(int32 iCentre, EClassRingSide eSide);
	uint32			GetSideKinds(int32 iCentre, EClassRingSide eSide, int32 iClass);
	void			ChooseRing1(int32 iCentre, EClassRingSide eSide, size uiBudget, CArrayInt* paiShown, CArrayInt* paiCommon, CArrayInt* paiHidden);
	void			SortByKey(CArrayInt* paiClasses);
	void			ChooseOuter(int32 iCentre, EClassRingSide eSide, size uiBudget, SClassRingChoice* psChoice);
	bool			IsOnward(int32 iVia, int32 iClass, EClassRingSide eSide);
	const char*		GetKey(int32 iClass);
	bool			SameFolder(int32 iFirst, int32 iSecond);

	size			AddCentre(int32 iCentre, CArrayInt* paiOutShown, CDiagram* pcDest, CArrayInt* paiFieldsHolding, CArrayInt* paiHeld, CArrayInt* paiByValue);
	bool			HoldsBy(int32 iHolder, int32 iField, int32 iHeld, bool* pbByValue);
	void			AddFoldedFields(CDiagram* pcDest, size uiBox, CArrayChars* paszTypes);
	void			AddSideNotes(CDiagram* pcDest, CDiagramFonts* pcFonts, size uiBox, EClassRingSide eSide, int32 iCentre, CArrayInt* paiCommon, CArrayInt* paiHidden);
	void			AddRing1Line(SClassRingChoice* psChoice, CDiagram* pcDest, size uiBox, int32 iClass, CArrayInt* paiFieldsHolding, CArrayInt* paiHeld, CArrayInt* paiByValue);
	void			AddFieldLabels(int32 iHolder, int32 iHeld, CChars* pszLabel, bool* pbByValue);
	void			AddFunctionLabels(int32 iFrom, int32 iTo, EClassRelationKind eKind, bool bByCount, CChars* pszLabel);
	void			AddKey(CDiagram* pcDest);
};


#endif // __CLASS_RINGS_H__
