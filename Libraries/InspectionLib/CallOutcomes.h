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
#include "BaseLib/HashMapString.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"


class CAnalysis;
class CChars;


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
	uint32			uiBody;
	uint32			uiStatement;
	ECallOutcome	eOutcome;
};


typedef CArrayTemplate<SCallOutcomeSite>			CArrayCallOutcomeSites;
typedef CHashMapString<SCallOutcomeCounts>		CMapCallOutcomeCounts;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//What the index's function bodies do with each call's result, counted by the called function's name and how many
//arguments it is given (o.F(x), p->F(y) and C::F(z) are all F's of one): a rule mined from the callers (Engler's deviant behaviour, N of M), which SwallowedError
//and IgnoredResult report the few breaking.  Only whole statements are counted: a call that is a statement of its
//own, and an if whose condition is the call or its !.  Not the function the call resolved to, which the bodies don't
//keep: functions sharing a name and a count share a rule (the parser's Accept(token) and a visitor's Accept(this)).
class CCallOutcomes
{
protected:
	CCPPIndexBodies*		mpcBodies;
	CMapCallOutcomeCounts	mcCounts;
	CArrayCallOutcomeSites	masSites;

public:
	void					Init(CCPPIndexBodies* pcBodies);
	void					Kill(void);

	SCallOutcomeCounts*		GetCounts(SCallOutcomeSite* psSite);
	size					NumSites(void) const;
	SCallOutcomeSite*		GetSite(size uiIndex);

	static int32			CountTested(SCallOutcomeCounts* psCounts);
	static void				AppendKey(const char* szName, int32 iArguments, CChars* pszDest);
	static int32			ParseCall(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, int32 iFirst, int32 iEnd, int32* piName, int32* piArguments = NULL);
	//noinspection DataClump: a statement is its body's tokens, whose texts the bodies keep: the three are where it is, as CCPPIndexBodies::GetTokenText takes them.
	static int32			FindDiscarded(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, int32* piArguments = NULL);

protected:
	void					AddSite(const char* szName, int32 iArguments, uint32 uiBody, uint32 uiStatement, ECallOutcome eOutcome);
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
