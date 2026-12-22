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
#ifndef __REPEATED_PATTERN_H__
#define __REPEATED_PATTERN_H__
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


#define REPEATED_PATTERN_CALLS				4	//The calls in a pattern, one after another in a body.
#define REPEATED_PATTERN_MINIMUM_BODIES		5	//The fewest bodies a pattern must be in.
#define REPEATED_PATTERN_MINIMUM_RARE		2	//The fewest of its calls that aren't common.
#define REPEATED_PATTERN_MINIMUM_NAMES		3	//The fewest different functions it calls (IsText four times is no pattern).
#define REPEATED_PATTERN_COMMON_PERMILLE	10	//A function called in more bodies than this, in thousandths, is common.
#define REPEATED_PATTERN_COMMON_MINIMUM		20	//And in more than this many: in a small solution nothing is common.
#define REPEATED_PATTERN_MOST_STATEMENTS	3	//The calls are in one block, no further apart than this many statements.


//A body's calls in order: the name each calls (its text's index), the token it is at and the innermost statement
//holding it (its index in the body's statements).
struct SPatternCall
{
	int32	iName;
	int32	iToken;
	int32	iStatement;
};


typedef CArrayTemplate<SPatternCall>	CArrayPatternCalls;
typedef CArrayTemplate<CArrayPatternCalls>	CArrayPatternBodyCalls;


//REPEATED_PATTERN_CALLS calls one after another in a body: the hash of their names, the body and the first call's
//index in its calls.
struct SPatternPlace
{
	uint64	ulHash;
	int32	iBody;
	int32	iCall;
};


typedef CArrayTemplate<SPatternPlace>	CArrayPatternPlaces;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The same calls in the same order in REPEATED_PATTERN_MINIMUM_BODIES bodies or more, a helper not written (Engler's
//deviant behaviour the other way round: what is common is the finding).  One finding a pattern, at its first place.
//Review.
class CRepeatedPattern : public CInspection
{
protected:
	CAnalysis*				mpcAnalysis;
	CCPPIndexBodies*		mpcBodies;
	CArrayPatternBodyCalls	masCalls;		//By body.
	CArrayInt				maiFrequencies;	//How many bodies call each name, by its text's index.
	CArrayPatternPlaces		masPlaces;
	CArrayPatternPlaces		masTaken;		//The places reported.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			AddCalls(size uiBody);
	void			AddPlaces(void);
	bool			IsCommon(int32 iName);
	int32			CountNames(size uiBody, size uiCall);
	bool			AreClose(size uiBody, size uiCall);
	void			FindStatements(SCPPIndexBody* psBody, CArrayInt* paiStatements);
	void			FindPatterns(void);
	bool			AreSame(SPatternPlace* psLeft, SPatternPlace* psRight);
	bool			IsTaken(SPatternPlace* psPlace);
	void			Report(CArrayInt* paiPlaces);
};


#endif // __REPEATED_PATTERN_H__
