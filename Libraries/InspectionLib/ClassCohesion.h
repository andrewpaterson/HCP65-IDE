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
#ifndef __CLASS_COHESION_H__
#define __CLASS_COHESION_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "ClassBodies.h"
#include "Inspection.h"


#define CLASS_COHESION_FEWEST_MEMBERS	40	//The fewest member functions defined that a class looked at has.
#define CLASS_COHESION_HUB_PERCENT		15	//A field more than this share of the functions use joins no group.
#define CLASS_COHESION_FEWEST_IN_GROUP	3	//The fewest functions a group counted has.
#define CLASS_COHESION_FEWEST_GROUPS	3	//The fewest such groups a class reported has.
#define CLASS_COHESION_FEWEST_IN_SECOND	5	//The fewest functions its second largest group has: one job beside small trios isn't.
#define CLASS_COHESION_NAMED_GROUPS		5	//The most groups a finding names.
#define CLASS_COHESION_NAMED_MEMBERS	4	//The most functions it names of each.


class CAnalysis;


//A class's functions as LCOM4 joins them: by name (overloads are one), each node's parent in its group.
struct SCohesionGraph
{
	CMapStringInt	cNodes;		//A function's name to its node.
	CArrayInt		aiParent;	//By node: its parent, itself at a group's root.
	CArrayInt		aiJoined;	//By node: 1 if a field or a call joins it to the others.
	CArrayInt		aiFields;	//The fields' tokens the functions use.
	CArrayInt		aiCounts;	//By field: how many functions use it.
	CArrayInt		aiOwners;	//By field: the node that last joined through it, -1 for none.
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A class of CLASS_COHESION_FEWEST_MEMBERS member functions or more whose functions fall into
//CLASS_COHESION_FEWEST_GROUPS groups or more of CLASS_COHESION_FEWEST_IN_GROUP or more that use no field in common
//and don't call each other (LCOM4, Hitz and Montazeri): jobs that could each be a class.  A field more than
//CLASS_COHESION_HUB_PERCENT percent of them use (the object's core, mcMPU) and the functions starting and ending the
//object (Init, Kill, Reset and their like, which use every field) are left out, or every class is one group.  Review.
class CClassCohesion : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

	static bool		IsLifecycleName(const char* szName);
	static int32	FindRoot(CArrayInt* paiParent, int32 iNode);
	static void		Union(CArrayInt* paiParent, int32 iNode, int32 iOther);

protected:
	void			InspectClass(SClassBodies* psClass);
	void			AddNodes(SClassBodies* psClass, SCohesionGraph* psGraph);
	void			CountFields(SClassBodies* psClass, SCohesionGraph* psGraph);
	void			Join(SClassBodies* psClass, SCohesionGraph* psGraph);
	void			Report(SClassBodies* psClass, SCohesionGraph* psGraph);
	bool			IsLifecycle(SCPPIndexBody* psBody);
	bool			IsFieldToken(int32 iToken);
};


#endif // __CLASS_COHESION_H__

