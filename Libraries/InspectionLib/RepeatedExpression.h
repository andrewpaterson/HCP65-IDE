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
#ifndef __REPEATED_EXPRESSION_H__
#define __REPEATED_EXPRESSION_H__
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


#define REPEATED_EXPRESSION_MINIMUM_TOKENS	15	//The fewest tokens in a statement, or two, reported.
#define REPEATED_EXPRESSION_MINIMUM_PLACES	3	//The fewest places a statement, or two, must be written in.


class CAnalysis;


//A simple statement (none inside it), or two one after the other, of a body: its first statement by its index in
//the body's statements, how many (1 or 2), its tokens in the body's, and the hash of its tokens, the locals named by
//order of first use.
struct SRepeatedFragment
{
	uint64	ulHash;
	int32	iBody;
	int32	iStatement;
	int32	iCount;
	int32	iFirst;
	int32	iLast;
	bool	bCovered;
};


typedef CArrayTemplate<SRepeatedFragment>	CArrayRepeatedFragments;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//RepeatedExpression of AnalysisPlan.txt: a statement, or two, below DuplicatedCode's six, written the same (but for
//its locals' names) in REPEATED_EXPRESSION_MINIMUM_PLACES places or more: a function or a variable not written.
//One finding a group, at its first place.  Review.
class CRepeatedExpression : public CInspection
{
protected:
	CAnalysis*					mpcAnalysis;
	CCPPIndexBodies*			mpcBodies;
	CArrayRepeatedFragments		masSingles;		//In body and statement order until FindGroups sorts them.
	CArrayRepeatedFragments		masPairs;
	CArrayRepeatedFragments		masCovered;		//The single statements of the pairs reported (iBody and iStatement).

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			AddFragments(int32 iBody);
	void			AddFragment(CArrayRepeatedFragments* pasDest, int32 iBody, int32 iStatement, int32 iCount);
	bool			IsSimple(SCPPIndexStatement* psStatement);
	bool			IsBoilerplate(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	void			Normalise(SRepeatedFragment* psFragment, CArrayInt* paiDest);
	void			MarkCovered(void);
	void			FindGroups(CArrayRepeatedFragments* pasFragments);
	void			InspectGroup(CArrayRepeatedFragments* pasFragments, CArrayInt* paiGroup);
	void			Report(CArrayRepeatedFragments* pasFragments, CArrayInt* paiGroup);
};


#endif // __REPEATED_EXPRESSION_H__
