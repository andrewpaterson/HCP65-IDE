/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MEMBER_USAGES_H__
#define __MEMBER_USAGES_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "CppCompilerLib/CPPIndex.h"


class CReferenceResolver;


//A use of a member, as the index has it: where it is, how it is used (a call, a read, a write), the function or
//class definition it is in, and which symbol it uses: the member, one of its overloads, or a function it overrides
//or that overrides it.
struct SMemberUsage
{
	CChars	szFile;			//As the index has it: a full path.
	int32	iLine;			//0 based.
	int32	iColumn;		//0 based.
	uint8	uiUsage;		//ECPPUsageType.
	CChars	szContainer;	//The key of the function or class definition it is in; empty if it is in neither.
	CChars	szSymbol;		//The key of the symbol it uses.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SMemberUsage>	CArrayMemberUsages;


//What hcp65index -usages prints: the uses of the members a description is about to name, each with the function it
//is in, so the code that gives a member's effect its meaning is read before the description is written (the IDE's
//analysis page, "Finding what a member's description depends on").  Members are named as a page's references name them ([`CBaseMap::Activate`], [`CShape::Init(int)`]);
//a function named without its parameters is every overload of it.  The uses of the functions a function overrides,
//and of those overriding it, are with its own, as Find Usages has them.  Declarations and definitions aren't uses.
//Design page: Docs/ide/design/code-model.md
void		AddMemberOverrides(CCPPIndex* pcIndex, CArrayInt* paiSymbols);
size		FindMemberSymbols(CCPPIndex* pcIndex, CReferenceResolver* pcResolver, const char* szName, CArrayInt* paiDest);
void		FindMemberUsages(CCPPIndex* pcIndex, CArrayInt* paiSymbols, CArrayMemberUsages* pasDest);
const char*	GetMemberUsageName(uint8 uiUsage);
bool		FindMemberUsageName(const char* szName, uint8* puiUsage);
void		SplitMemberNames(const char* szNames, CArrayChars* paszDest);


#endif // __MEMBER_USAGES_H__

