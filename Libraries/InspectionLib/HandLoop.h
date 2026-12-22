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
#ifndef __HAND_LOOP_H__
#define __HAND_LOOP_H__
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Inspection.h"
#include "StatementTokens.h"


#define HAND_LOOP_MOST_TOKENS	80	//A loop longer than this is no helper's shape.
#define HAND_LOOP_BINDINGS		4	//The names a shape binds, $0 to $3.


//A loop shape (its tokens, grouping parentheses left out, separated by spaces: $0 to $3 a name, the same each time,
//... one token or more, 'ch' any character literal, '\s' a space's), what it does and the helper that does it.
struct SHandLoopShape
{
	const char*	szShape;
	const char*	szDoes;
	const char*	szHelper;
	const char*	szHeader;
	const char*	szAlso;		//Another name whose body is the helper's own (the C library's), or NULL.
};


enum EHandLoopToken
{
	HLT_Text,
	HLT_Name,
	HLT_Any,
	HLT_Character,
};


struct SHandLoopToken
{
	EHandLoopToken	eKind;
	int32			iName;		//HLT_Name's binding.
	CChars			szText;		//HLT_Text's.
};


typedef CArrayTemplate<SHandLoopToken>	CArrayHandLoopTokens;
typedef CArrayTemplate<CArrayHandLoopTokens>	CArrayHandLoopShapes;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A loop written by hand where a helper does it (Tran: twice the loops, less of the library), from a table of
//shapes (gasHandLoopShapes).  Review.
class CHandLoop : public CInspection
{
protected:
	CAnalysis*				mpcAnalysis;
	CCPPIndexBodies*		mpcBodies;
	CArrayHandLoopShapes	masShapes;		//gasHandLoopShapes' tokens, in its order.
	CStatementTokens		mcTokens;		//The loop's, grouping parentheses left out.
	int32					maiBound[HAND_LOOP_BINDINGS];

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			ReadShape(const char* szShape, CArrayHandLoopTokens* pasDest);
	void			InspectBody(size uiBody);
	bool			Matches(CArrayHandLoopTokens* pasShape, size uiShape, size uiToken);
	bool			IsHelper(SCPPIndexBody* psBody, size uiShape);
};


#endif // __HAND_LOOP_H__
