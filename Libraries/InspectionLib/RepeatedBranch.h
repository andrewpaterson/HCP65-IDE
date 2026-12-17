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
#ifndef __REPEATED_BRANCH_H__
#define __REPEATED_BRANCH_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "StatementTokens.h"
#include "Inspection.h"


class CAnalysis;


#define REPEATED_BRANCH_FEWEST_BODIES		4	//The fewest bodies one after another the same but for names.
#define REPEATED_BRANCH_FEWEST_IF			3	//The fewest statements an if's body has: two are mostly a guard's.
#define REPEATED_BRANCH_FEWEST_CASE			2	//The fewest a case's has, besides its break or its return of a constant.


//A branch's body: its tokens in the statement's (CStatementTokens), first to last, and its statements.
struct SRepeatedBranchBody
{
	size	uiFirst;
	size	uiEnd;
	size	uiStatements;
	bool	bCalls;
};


typedef CArrayTemplate<SRepeatedBranchBody>	CArrayRepeatedBranchBodies;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Branches written out once for each case: REPEATED_BRANCH_FEWEST_BODIES if or else if bodies or more one after another
//(an if-else chain, and the ifs straight after it in its block), or case bodies of one switch, the same but for names
//and literals, each calling something and of REPEATED_BRANCH_FEWEST_IF statements or more (an if's) or
//REPEATED_BRANCH_FEWEST_CASE besides its break or a return of a constant (a case's).  CHCP65Mainboard::CreateBoard's
//eleven ifs, each making one board.  A switch setting two values a case is a table, and right: it calls nothing.  Review.
class CRepeatedBranch : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	SCPPIndexBody*		mpsBody;
	CStatementTokens	mcTokens;

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectBlock(CArrayInt* paiStatements);
	void			InspectSwitch(SCPPIndexStatement* psStatement);
	bool			IsAfterElse(SCPPIndexStatement* psStatement);
	bool			AddChain(CArrayRepeatedBranchBodies* pasBodies);
	size			AddBranch(size uiFrom, CArrayRepeatedBranchBodies* pasBodies, bool bAdd);
	void			AddBody(size uiFirst, size uiEnd, CArrayRepeatedBranchBodies* pasBodies);
	bool			IsJump(size uiFirst, size uiSemicolon);
	void			ReportRuns(SCPPIndexStatement* psStatement, CArrayRepeatedBranchBodies* pasBodies, const char* szKind, size uiFewest);
	bool			IsSameShape(SRepeatedBranchBody* psBody, SRepeatedBranchBody* psOther);
	int32			GetShape(size uiIndex);
	size			FindBraceClose(size uiOpen);
	size			FindStatementEnd(size uiFrom);
	bool			IsLabel(size uiIndex, size* puiColon);
};


#endif // __REPEATED_BRANCH_H__

