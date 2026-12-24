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
#ifndef __HELPER_BYPASSED_H__
#define __HELPER_BYPASSED_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MapStringInt.h"
#include "Inspection.h"


#define HELPER_BYPASSED_MINIMUM_TOKENS	3	//The fewest tokens in a helper's return expression.
#define HELPER_BYPASSED_SEARCH			40	//How far before its rarest token a helper's expression may start.


class CAnalysis;
class CCPPIndex;
class CCPPIndexBodies;
class CProjectLayers;
struct SCPPIndexBody;


//A pattern token's part: the same token, a parameter (any operand, the same each time), or a member of the helper's class
//(alone, in its class or one derived from it, or after an object's -> or .).
enum EHelperPart
{
	HP_Token,
	HP_Parameter,
	HP_Member,
};


//A short function: its body is "{ return expression; }".  Its expression's tokens are the body's from iFirst to
//iLast; maiParts says what each is.
struct SHelper
{
	int32		iBody;
	int32		iFirst;
	int32		iLast;
	int32		iClass;		//Its class's symbol, -1 for a free function.
	int32		iRank;		//Its expression's loosest operator's rank (GetRank), HELPER_BYPASSED_PRIMARY for none.
	int32		iAnchor;	//Its rarest plain token's place in the expression.
	int32		iDuplicate;	//The helper whose expression it is the same as, -1 for none.
	bool		bInternal;	//A static free function: other files can't call it.
	CArrayInt	maiParts;
};

typedef CArrayTemplate<SHelper>	CArrayHelpers;


//A match's bindings: each parameter's tokens (first and count, by the parameter's token), the object members are used on.
struct SHelperMatch
{
	CArrayInt	maiBound;	//Triples: the parameter's token value, the first token, the count.
	int32		iObject;	//The object's first token, -1 for members used alone, -2 for none used.
	int32		iObjectCount;
	int32		iAnchorAt;	//Where the helper's anchor token matched.
	int32		iEnd;
};


#define HELPER_BYPASSED_PRIMARY	100


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//An expression written out that is the body of a short function there is: "call X" (Kawrykow and Robillard's idea).  A
//helper is a function whose body is "return expression;", its parameters holes any operand fills (the same each time
//it is used).  Its class's members match only in that class or one derived from it, or after an object the index shows
//to be of it.  A static helper another file writes out is to be moved where both can call it.  Helpers with the same
//expression are duplicates.  Only a helper the file's project can call (its own, or of a project it #includes) is said.
class CHelperBypassed : public CInspection
{
protected:
	CAnalysis*			mpcAnalysis;
	CCPPIndex*			mpcIndex;
	CCPPIndexBodies*	mpcBodies;
	CProjectLayers*		mpcLayers;		//NULL without a workspace: any file can call any helper.
	CArrayHelpers		masHelpers;
	CMapStringInt		mcMembers;		//"Class::name" of each field and member function, to its symbol.
	CMapStringInt		mcClasses;		//Each class's name (its key's last part) to its symbol, -1 for two of one name.
	CMapStringInt		mcDefinitions;	//A function definition's file and line ("3:120") to its symbol.
	CArrayInt			maiCounts;		//Each text's number of tokens in all bodies.

public:
	void			Init(void) override;
	void			Kill(void) override;
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			IndexSymbols(void);
	void			FindHelpers(void);
	bool			MakeHelper(int32 iBody, SHelper* psHelper);
	void			FindDuplicates(void);
	void			SortHelpers(void);
	int32			GetReach(SHelper* psHelper);
	bool			HasMembers(SHelper* psHelper);
	bool			IsType(const char* szName);
	bool			CanCall(uint32 uiFile, SHelper* psHelper);
	SHelper*		FindCallable(SHelper* psHelper, uint32 uiFile);
	SHelper*		FindKept(SHelper* psDuplicate);
	void			Search(void);
	void			SearchHelper(SHelper* psHelper, CArrayInt* paiPostings, CArrayInt* paiStarts);
	bool			TryMatch(SHelper* psHelper, int32 iBody, int32 iStart, int32 iAnchorAt, SHelperMatch* psMatch);
	bool			MatchParts(SHelper* psHelper, SCPPIndexBody* psBody, int32 iStart, SHelperMatch* psMatch);
	bool			IsBoundary(SHelper* psHelper, SCPPIndexBody* psBody, int32 iStart, int32 iEnd);
	bool			CheckMembers(SHelper* psHelper, int32 iBody, int32 iStart, SHelperMatch* psMatch);
	bool			IsWholeHelper(int32 iBody, int32 iStart, int32 iEnd);
	bool			IsLoopCondition(SCPPIndexBody* psBody, int32 iToken);
	bool			IsInFor(SCPPIndexBody* psBody, int32 iToken);
	void			Report(SHelper* psHelper, int32 iBody, int32 iStart, SHelperMatch* psMatch);
	void			ReportDuplicate(SHelper* psHelper);
	int32			ParseOperand(SCPPIndexBody* psBody, int32 iToken, int32 iStopMember = -1);
	int32			SkipBrackets(SCPPIndexBody* psBody, int32 iToken);
	int32			FindMember(int32 iClass, const char* szName);
	int32			FindClass(const char* szBodyName);
	bool			IsDerived(int32 iClass, int32 iBase);
	int32			GetRank(SCPPIndexBody* psBody, int32 iToken);
	bool			IsOperandEnd(SCPPIndexBody* psBody, int32 iToken);
	bool			IsIdentifier(SCPPIndexBody* psBody, int32 iToken);
	void			GetStatement(SCPPIndexBody* psBody, int32 iToken, int32* piLine, int32* piColumn, int32* piLastLine);
	void			AppendHelperPlace(SHelper* psHelper, CChars* pszDest);
	void			AppendTokens(SCPPIndexBody* psBody, int32 iFirst, int32 iCount, CChars* pszDest);
};


#endif // __HELPER_BYPASSED_H__
