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
#ifndef __CALL_OUTCOMES_H__
#define __CALL_OUTCOMES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashMapString.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


class CAnalysis;
class CChars;
class CCPPIndex;


enum ECallOutcome
{
	CO_Ignored,			//F(...);  The call is a statement of its own.
	CO_FailedFalse,		//if (!F(...)) return false;  Or a block ending in it.
	CO_FailedTrue,		//if (!F(...)) return true;
	CO_FailedOther,		//if (!F(...)) another statement.
	CO_Tested,			//if (F(...)) a statement.
};


//How often a name's calls do each ECallOutcome.
struct SCallOutcomeCounts
{
	int32	aiCounts[CO_Tested + 1];
};


//A call that did one: the body's statement that is it (the if, or the call alone).
struct SCallOutcomeSite
{
	const char*		szName;
	int32			iArguments;
	int32			iSymbol;		//The function the call resolved to, by the index's symbol index; CALL_OUTCOME_UNRESOLVED if none.
	uint32			uiBody;
	uint32			uiStatement;
	ECallOutcome	eOutcome;
};


//A call's name, where the index has it (a CPPUT_Call usage) and the symbol it resolved to.
struct SCallOutcomePlace
{
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iSymbol;
};


#define CALL_OUTCOME_UNRESOLVED		-1	//No call of the name the index has in the statement.
#define CALL_OUTCOME_AMBIGUOUS		-2	//Calls of the name to more than one function in the statement.


typedef CArrayTemplate<SCallOutcomeSite>			CArrayCallOutcomeSites;
typedef CArrayTemplate<SCallOutcomePlace>		CArrayCallOutcomePlaces;
typedef CHashMapString<SCallOutcomeCounts>		CMapCallOutcomeCounts;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//What the index's function bodies do with each call's result, counted by the function the call resolved to: a rule
//mined from the callers (Engler's deviant behaviour, N of M), which SwallowedError and IgnoredResult report the few
//breaking.  Only whole statements are counted: a call that is a statement of its own, and an if whose condition is the
//call or its !.  The bodies keep tokens, not what they resolved to, so a call is joined to the index's CPPUT_Call
//usage in its statement (Resolve); one the index didn't resolve (a macro's body, a template's, the C library's) is
//counted by its name and how many arguments it is given, with the others of its name.  A virtual function's calls are
//counted with its whole family's, the base's and every override's, under one of them (FindFamily): a caller can't
//tell which body runs.
class CCallOutcomes
{
protected:
	CCPPIndex*				mpcIndex;
	CCPPIndexBodies*		mpcBodies;
	CMapCallOutcomeCounts	mcCounts;
	CArrayCallOutcomeSites	masSites;
	CArrayCallOutcomePlaces	masPlaces;		//The index's CPPUT_Call usages, by file, line and column.
	CArrayInt				maiFamilies;	//By symbol: the symbol its calls are counted as (FindFamily), -1 not found yet.

public:
	void					Init(CCPPIndex* pcIndex);
	void					Kill(void);

	SCallOutcomeCounts*		GetCounts(SCallOutcomeSite* psSite);
	size					NumSites(void) const;
	SCallOutcomeSite*		GetSite(size uiIndex);

	static int32			CountTested(SCallOutcomeCounts* psCounts);
	void					AppendSiteKey(SCallOutcomeSite* psSite, CChars* pszDest);
	static void				AppendKey(const char* szName, int32 iArguments, CChars* pszDest);
	static int32			ParseCall(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, int32 iFirst, int32 iEnd, int32* piName, int32* piArguments = NULL);
	//noinspection DataClump: a statement is its body's tokens, whose texts the bodies keep: the three are where it is, as CCPPIndexBodies::GetTokenText takes them.
	static int32			FindDiscarded(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32* piArguments = NULL);

protected:
	void					AddSite(const char* szName, int32 iArguments, int32 iSymbol, uint32 uiBody, uint32 uiStatement, ECallOutcome eOutcome);
	void					AddPlaces(void);
	int32					Resolve(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32 iName, const char* szName);
	int32					FindFamily(int32 iSymbol);
	size					FindFirstPlace(uint32 uiFile, int32 iLine, int32 iColumn);
	static bool				IsNameOfKey(const char* szKey, const char* szName);
	int32					FindTested(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, ECallOutcome* peOutcome, int32* piArguments);
	ECallOutcome			FailedOutcome(SCPPIndexBody* psBody, int32 iThen, int32 iEnd);
	bool					IsText(SCPPIndexBody* psBody, int32 iToken, const char* szText);
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A check reporting the calls that break their name's mined rule: each site of the outcome it breaks with, whose
//name's counts make a rule, in the code analysed.
class CCallOutcomeInspection : public CInspection
{
public:
	EInspectionTier		GetTier(void) override;
	void				Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual ECallOutcome	GetBreaking(void) = 0;
	virtual bool			IsRule(SCallOutcomeCounts* psCounts, int32* piRule, int32* piOf) = 0;
	virtual void			AppendMessage(const char* szName, int32 iRule, int32 iOf, CChars* pszDest) = 0;
};


#endif // __CALL_OUTCOMES_H__
