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
#ifndef __HIDDEN_ARGUMENT_MEMBER_H__
#define __HIDDEN_ARGUMENT_MEMBER_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"
#include "SourceLines.h"


#define HIDDEN_ARGUMENT_CONTEXT_FUNCTIONS	3	//The fewest functions of a class setting a member round calls that make it the class's context.
#define HIDDEN_ARGUMENT_MOST_READERS		2	//The most functions reading a member that keep it an argument, not the class's state.
#define HIDDEN_ARGUMENT_SNAPSHOT_MEMBERS	3	//The fewest members one function saves round calls that make it a snapshot of the state.


class CAnalysis;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A member used as a hidden argument to the code called while it is set (Fowler's Temporary Field; AnalysisPlan.txt
//S3 K3), in one block of a function: saved to a local, set, and put back from the local after a call; or set to
//true, 1 or 0 and reset to the opposite after a call, with no other write between.  Only the function's own class's
//members.  Not one all of whose reads are in ifs' conditions (a guard), one no other function reads or more than
//HIDDEN_ARGUMENT_MOST_READERS do (the class's state), one set so in HIDDEN_ARGUMENT_CONTEXT_FUNCTIONS functions of its
//class or more (its context: a parser's scope), nor a function saving HIDDEN_ARGUMENT_SNAPSHOT_MEMBERS or more (a
//snapshot).  One finding per function.  Review.
class CHiddenArgumentMember : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndexBodies*	mpcBodies;
	CSourceLines		mcLines;
	CArrayInt			maiFoundBodies;		//Each member found's body, in order of body.
	CArrayInt			maiFoundPlaces;		//Each member found's line and column (its first statement's).
	CArrayChars			maszFoundMembers;	//Each member found.

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			InspectBody(int32 iBody, SCPPIndexBody* psBody);
	void			Report(void);
	void			GetMemberKey(size uiBody, const char* szMember, CChars* pszDest);
	bool			IsSaved(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CChars* pszLocal, CChars* pszMember);
	bool			IsSet(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CChars* pszMember, CChars* pszValue);
	bool			IsRestored(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, const char* szMember, const char* szLocal);
	int32			MatchMember(SCPPIndexBody* psBody, int32 iFirst, int32 iLast, CChars* pszDest);
	bool			IsMemberName(const char* szName);
	bool			HasCall(SCPPIndexBody* psBody, int32 iFirst, int32 iLast);
	bool			HasWrite(SCPPIndexBody* psBody, int32 iFirst, int32 iLast, const char* szMember, const char* szExcept);
	bool			IsGuard(SCPPIndexBody* psBody, const char* szMember);
	CCPPIndexSymbol*	FindField(SCPPIndexBody* psBody, const char* szMember);
	bool			IsFewReaders(SCPPIndexBody* psBody, const char* szMember);
	bool			IsInClassList(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation);
	const char*		GetToken(SCPPIndexBody* psBody, int32 iToken);
};


#endif // __HIDDEN_ARGUMENT_MEMBER_H__

