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
#ifndef __STALE_COMMENT_NAME_H__
#define __STALE_COMMENT_NAME_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "CommentInspection.h"


class CAnalysis;


#define STALE_COMMENT_NAME_PREFIX		4	//The letters a project's class names share (CIDE, CCPP).
#define STALE_COMMENT_NAME_FAMILY		5	//The fewest classes sharing them that make a project's prefix.


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A name in a comment, shaped as code, that nothing in the index is called (ReCite's stale references): CFoo::Bar where
//CFoo is a scope the index has and Bar isn't in it, or a class's, struct's or enum's name, as CFoo, starting as five
//or more of the index's do (CIDE, CCPP).  A rename or a delete that left the comment behind.  The house's comments
//explain with examples (CGauge::Reset, NS::CFoo), which the index doesn't have and project names don't look like: they
//aren't reported.  One finding a name a file, at its first place.  Review.
class CStaleCommentName : public CCommentInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CMapStringInt	mcNames;		//Every name the index has, without its scope.
	CMapStringInt	mcMembers;		//Every name with its scope's name before it, "CFoo::Bar".
	CMapStringInt	mcScopes;		//Each class's, struct's, enum's and namespace's name, to its symbol's index + 1.
	CMapStringInt	mcPrefixes;		//How many classes', structs' and enums' names start with each four letters.
	CMapStringInt	mcReported;		//The names the file being read has been reported for.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindNames(void);
	void			InspectFile(const char* szFileName);
	void			InspectComment(const char* szFileName, int32 iLine, int32 iColumn, const char* szComment, size uiLength) override;
	bool			IsKnown(CMapStringInt* pcMap, const char* szName, size uiLength);
	bool			IsProjectShaped(const char* szName, size uiLength);
	bool			IsStaleMember(const char* szScope, size uiScopeLength, const char* szMember, size uiMemberLength);
	bool			HasMember(int iScope, const char* szMember, size uiMemberLength, int iDepth);
};


#endif // __STALE_COMMENT_NAME_H__
