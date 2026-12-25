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
#ifndef __SYMBOL_NAMES_H__
#define __SYMBOL_NAMES_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"


//What a name was found to be.
enum ESymbolNameFound
{
	SNF_None,		//Nothing is called that.
	SNF_One,		//One thing: a symbol, or a function's overloads.
	SNF_Several,	//More than one: a class and a macro, functions of two classes.
};


//The symbols of an index a name names, as a person writes it: "CChars::Append" (each overload of it),
//"CShape::Init(int)", "MAX_ITEMS" for a macro, "ES_Round" for an enumerator without its enum.  It is what the first of
//these finds:
//	1. The symbols with that whole name.
//	2. For a member, that member of its class's bases, the nearest first ("CSquare::Move", which CShape declares).
//	3. The symbols whose names end with it: "Move" when only one class has one, "CShape::Move" in a namespace.
//
//A page's references are resolved by CReferenceResolver, from a symbol table gathered from the index once for them all,
//and give the one place a link goes to.  This looks through the index itself for each name, so it can be asked of one
//that keeps changing, and says when a name is several things.  Parameters are compared as CReferenceResolver compares
//them.
//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/code-model.md
class CSymbolNames
{
protected:
	CCPPIndex*	mpcIndex;
	CArrayInt	maiCalled;		//The symbols with the name's last part for their own name, by their index,
	CArrayChars	maszScoped;		//with their names with their scopes, without parameters or a macro's '#',
	CArrayChars	maszRests;		//and what comes after: the parameters.

public:
	void				Init(CCPPIndex* pcIndex);
	void				Kill(void);

	ESymbolNameFound	Find(const char* szName, CArrayInt* paiDest);

protected:
	void				Gather(const char* szOwnName);
	void				Select(const char* szWanted, const char* szRest, bool bEnd, CArrayInt* paiFound);
	void				SelectInherited(CCPPIndexSymbol* pcClass, const char* szMember, const char* szRest, int iDepth, CArrayInt* paiFound);
	CCPPIndexSymbol*	FindClass(const char* szClass);
	bool				IsCalled(size uiCalled, const char* szWanted, bool bEnd);
	bool				HasParameters(size uiCalled, const char* szRest);
	ESymbolNameFound	Choose(CArrayInt* paiFound, CArrayInt* paiDest);

	static bool			IsNamed(ECPPSymbolKind eKind);
};


#endif // __SYMBOL_NAMES_H__

