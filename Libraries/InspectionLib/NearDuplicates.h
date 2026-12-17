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
#ifndef __NEAR_DUPLICATES_H__
#define __NEAR_DUPLICATES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "CppCompilerLib/CPPIndex.h"


#define NEAR_DUPLICATES_MINIMUM_TOKENS		30	//The fewest tokens between a body's braces compared (R1's minimum).
#define NEAR_DUPLICATES_MINIMUM_STATEMENTS	6	//The fewest statements, those inside others counted (R1's minimum).
#define NEAR_DUPLICATES_PERCENT				70	//How much of the larger of two bodies the other must share (NiCad's 70%).
#define NEAR_DUPLICATES_MOST_TOKENS			3000	//Bodies of more tokens aren't compared: their alignment costs too much.
#define NEAR_DUPLICATES_SWAP_WEIGHT			4	//A pair is a family's (SNearPair::IsFamily) when its swapped names, times this, are as many as its other differences.
#define NEAR_DUPLICATES_APART_PERCENT		90	//A pair naming nothing in common is alike only in shape (IsShapeOnly) when under this much the same.


//A body compared: its index in the bodies, its names (Fixed identifier and keyword tokens) sorted by value, the
//same names rarest first (its prefix finds candidates), its tokens as compared (a local any local, a literal any of
//its kind), and with SetAgainst whether it is one of the bodies the others are compared with.
struct SNearBody
{
	int32		iBody;
	CArrayInt	aiNames;
	CArrayInt	aiRarest;
	CArrayInt	aiTokens;
	bool		bAgainst;
};


typedef CArrayTemplate<SNearBody>	CArrayNearBodies;


//Two bodies nearly the same: their indices in the bodies, the share of the larger's tokens the two have in common,
//in order (their longest common subsequence), as a percentage, and how they differ: places where one has a name
//and the other another (iSwaps), and the other tokens either has alone (iOthers).
struct SNearPair
{
	int32	iLeft;
	int32	iRight;
	int32	iPercent;
	int32	iSwaps;
	int32	iOthers;

	bool	IsFamily(void);
};


typedef CArrayTemplate<SNearPair>	CArrayNearPairs;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//R2 of AnalysisPlan.txt: function bodies that are nearly the same, copied and then changed.  Candidates share
//NEAR_DUPLICATES_PERCENT of their names (SourcererCC's bag of tokens, its prefix filter finding them without
//comparing every pair); a candidate is near when its tokens in order are (NiCad's measure).  Bodies the same but for
//their locals and literals are R1's (DuplicatedCode), not near.  NearDuplicate and CloneInconsistency use it.
//With SetAgainst (CommonLibraries' ExistingFacilitiesPlan.txt step 4b) the bodies it marks are compared with the
//others only, never among themselves, and a copy the same but for its locals is kept: a pair's left is a marked one.
//FacilityCopy uses it.
class CNearDuplicates
{
protected:
	CCPPIndex*			mpcIndex;
	CCPPIndexBodies*	mpcBodies;
	CArrayNearBodies	masBodies;
	CArrayNearPairs		masPairs;
	CArrayInt			maiFrequencies;	//How many bodies' names hold each name, by its text's index.
	CArrayBit*			mpabAgainst;	//SetAgainst's bodies, by body: those the others are compared with; NULL if not set.

public:
	void			Init(CCPPIndex* pcIndex);
	void			Kill(void);

	void			SetAgainst(CArrayBit* pabAgainst);
	void			Find(void);
	size			NumPairs(void);
	SNearPair*		GetPair(size uiIndex);
	void			CountPair(size uiPair, int32 iBody, CArrayInt* paiBest, CArrayInt* paiCount);
	void			AppendBodyNear(int32 iBody, size uiPair, const char* szBetween, size uiOthers, CChars* pszDest);
	SCPPIndexBody*	GetBody(int32 iBody);
	void			Align(int32 iLeft, int32 iRight, CArrayInt* paiMatched);
	bool			IsShapeOnly(SNearPair* psPair);

protected:
	void			AddBodies(void);
	bool			IsCandidate(SCPPIndexBody* psBody);
	void			OrderRarest(SNearBody* psBody);
	void			FindCandidates(void);
	void			Compare(SNearBody* psLeft, SNearBody* psRight);
	int32			CountShared(CArrayInt* paiLeft, CArrayInt* paiRight);
	void			CountDifferences(SNearBody* psLeft, SNearBody* psRight, SNearPair* psPair);
	void			AlignTokens(int* piLeft, size uiLeft, int* piRight, size uiRight, CArrayInt* paiMatched);
	int32			CountCommonSubsequence(CArrayInt* paiLeft, CArrayInt* paiRight);
	static int32	GetToken(int32 iToken);
	bool			IsName(int32 iToken);
	bool			IsTestsOnly(SCPPIndexBody* psBody);
	bool			CallsSomething(SCPPIndexBody* psBody);
	bool			IsStatementStart(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, const char* szWord);
	void			AddOthersNames(SCPPIndexBody* psBody, bool bFields, bool bLiterals, CArrayInt* paiDest);
	bool			ShareAny(CArrayInt* paiLeft, CArrayInt* paiRight);
	bool			IsSameFolder(SCPPIndexBody* psBody, SCPPIndexBody* psOther);
};


#endif // __NEAR_DUPLICATES_H__
