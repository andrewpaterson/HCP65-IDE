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
#ifndef __DUPLICATED_CODE_H__
#define __DUPLICATED_CODE_H__
#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"


#define DUPLICATED_CODE_MINIMUM_STATEMENTS	6	//The shortest run of statements reported: statements inside one counted.
#define DUPLICATED_CODE_MINIMUM_TOKENS		30	//The fewest tokens in a run, or in a whole body reported.
#define DUPLICATED_CODE_MAXIMUM_LITERALS	2	//The most parameters a fix gives in place of literals that differ.


//A run of one block's statements of a body: the first, by its index in the body's statements, and how many.
struct SDuplicatePlace
{
	int32	iBody;
	int32	iStatement;
	int32	iCount;
};


typedef CArrayTemplate<SDuplicatePlace>	CArrayDuplicatePlaces;


//A run's places (or whole bodies', iStatement -1), the same but for their locals' names and literals.
struct SDuplicateGroup
{
	CArrayDuplicatePlaces	masPlaces;
	bool					bWhole;
	bool					bDropped;
};


typedef CArrayTemplate<SDuplicateGroup>	CArrayDuplicateGroups;


//Where a run of statements is now: its first token's place and its last one's end, lines and columns from 0.  Its file is
//-1 if the function hasn't the run any more.
struct SDuplicateRun
{
	int32	iFile;
	int32	iLine;
	int32	iColumn;
	int32	iEndLine;
	int32	iEndColumn;
};


typedef CArrayTemplate<SDuplicateRun>	CArrayDuplicateRuns;


//A run of statements of minimum's length starting at a body's statement, by the hash of its tokens.
struct SDuplicateWindow
{
	uint64	ulHash;
	int32	iBody;
	int32	iStatement;
	int32	iCount;
};


typedef CArrayTemplate<SDuplicateWindow>	CArrayDuplicateWindows;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Function bodies, and runs of a block's statements, written again elsewhere the same but for their locals' names (each
//always the same other name, as Find Duplicates matches) and their literals (each another of its kind;
//SetLiteralsFree(false) wants them the same).  A copy with a place in a test has the same literals, and a test itself
//(IsTestFunction) is neither reported nor a copy of anything, nor is an overload a copy of the function it overloads
//(DropOverloads).  The index keeps each body's tokens (CCPPIndexBodies).
//IntelliJ IDEA's name for the inspection.
//
//A finding's fix is Merge Duplicates (IF_MergeDuplicates), of the copies whose literals are the same as its own or that
//differ in few enough to be made parameters (CountLiteralParameters).  Where they differ the finding says which do, and
//one that every other copy differs from in more is given no fix.
class CDuplicatedCode : public CInspection
{
protected:
	CCPPIndex*				mpcIndex;
	CCPPIndexBodies*		mpcBodies;
	bool					mbLiteralsFree;
	CArrayInt				maiWholeClass;	//Each body's group of whole bodies, -1 for none.
	CArrayDuplicateGroups	masGroups;
	CArrayInt				maiBoilerplateStart;	//Each body's first bit in mabBoilerplate.
	CArrayBit				mabBoilerplate;			//Each body's statements: whether it is boilerplate, found once (FindBoilerplate).

public:
	void			Init(void) override;
	void			Kill(void) override;

	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
	void			SetLiteralsFree(bool bLiteralsFree);
	static void		FindSameBodies(CCPPIndex* pcIndex, const char* szKey, CArrayChars* paszKeys);
	static size		FindFixRuns(CCPPIndex* pcIndex, CArrayChars* paszKeys, CArrayChars* paszStatements, CArrayDuplicateRuns* pasDest);
	//noinspection DataClump: the bodies, a body and its statement are how a statement is named (the texts, the tokens, the statement), not a struct waiting to be made.
	static bool		IsTestFunction(const char* szFileName, const char* szName);
	static bool		IsLocalBoilerplate(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);

protected:
	static uint64	HashRun(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, size uiStatement, size uiCount);
	static void		FindRunNearest(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, const char* szStatements, SDuplicateRun* psDest);
	bool			IsTest(SCPPIndexBody* psBody);
	void			FindWholeBodies(void);
	void			FindRuns(void);
	void			AddWindows(CArrayDuplicateWindows* pasDest);
	void			GroupWindows(CArrayDuplicateWindows* pasWindows, CArrayDuplicateGroups* pasDest);
	void			ChainGroups(CArrayDuplicateGroups* pasWindowGroups);
	void			VerifyGroup(SDuplicateGroup* psGroup);
	void			KeepTestsLiterals(CAnalysis* pcAnalysis);
	void			DropOverloads(CArrayFunctionPlaces* pasFunctions);
	void			DropWholeRuns(void);
	void			DropOverlapping(void);
	void			Report(CAnalysis* pcAnalysis, CArrayFunctionPlaces* pasFunctions);
	void			GiveFixes(CAnalysis* pcAnalysis, CArrayFunctionPlaces* pasFunctions, SDuplicateGroup* psGroup, CArrayInt* paiFindings);
	size			CountLiteralParameters(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond);
	size			FindLiteralsDiffering(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond, int32* piHere, int32* piThere);
	void			AppendLiteralsDiffering(SDuplicatePlace* psPlace, SDuplicatePlace* psOther, CChars* pszDest);
	bool			Matches(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond);
	bool			MatchTokens(SCPPIndexBody* psFirst, int32 iFirst, SCPPIndexBody* psSecond, int32 iSecond, int32 iTokens);
	void			GetSpan(SDuplicatePlace* psPlace, int32* piFirst, int32* piLast);
	bool			Overlaps(SDuplicatePlace* psFirst, SDuplicatePlace* psSecond);
	bool			IsWholeBlock(SDuplicatePlace* psPlace);
	uint64			HashTokens(SCPPIndexBody* psBody, int32 iFirst, int32 iLast);
	void			AppendPlace(CAnalysis* pcAnalysis, SDuplicatePlace* psPlace, CChars* pszDest);
	int32			CountStatements(SDuplicatePlace* psPlace);
	bool			IsBoilerplate(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	void			FindBoilerplate(void);
	bool			FindsBoilerplate(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	bool			IsLiteralCall(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	bool			IsTableStatement(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	int32			NextCounted(SCPPIndexBody* psBody, int32 iStatement);
	bool			IsTableSwitch(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement);
	bool			IsTableLine(SCPPIndexBody* psBody, int32 iFirst, int32 iLast, bool bReturns);
	int32			SkipCaseLabels(SCPPIndexBody* psBody, int32 iFirst, int32 iLast);
	int32			CountMeaningfulTokens(SCPPIndexBody* psBody);
	void			SortPlaces(CAnalysis* pcAnalysis, CArrayDuplicatePlaces* pasPlaces);
	int				ComparePlaces(CAnalysis* pcAnalysis, SDuplicatePlace* psLeft, SDuplicatePlace* psRight);
	void			GetPlace(SDuplicatePlace* psPlace, int32* piLine, int32* piColumn);
	void			KillGroups(CArrayDuplicateGroups* pasGroups);
};


#endif // __DUPLICATED_CODE_H__
