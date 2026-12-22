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
#ifndef __MEMBER_PREFIX_H__
#define __MEMBER_PREFIX_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SymbolInspection.h"


class CAnalysis;


//A field's declaration as MemberPrefix reads it from its line: the type's name, the pointers before the field's name
//and the arrays' [ after it.
struct SMemberDeclaration
{
	CChars	szType;		//Without const, static and the other words that don't change the prefix; "int" for unsigned alone.
	int		iPointers;
	int		iArrays;	//The [] after the name, one for each dimension.
	int		iBits;		//A bit-field's width, 0 if it isn't one.
	bool	bUnsigned;
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A house rule (CommonLibraries' CLAUDE.md): a member's prefix follows its type.  An m, then a for each of an array's
//[], p for each pointer (or a, or pa: a pointer to the first of many), then the type's letters (the plan's question 5,
//read from the code and settled 2026-11-29): c a class, s a struct, u a union, e an enum, b bool, i a signed int, ui
//an unsigned one, f a float, sz text (a CChars, a char*, UTF-8's uint8*), v void, p a Ptr.  A size as i and a class
//as s are accepted (ruled both ways until settled).  A type the index can't say is a class, a struct or an enum (a
//typedef, a template's parameter), a collection class (its prefix says what it holds), and a field of a class not
//named in the house's way or in a ThirdParty folder, are left out.  Review.
class CMemberPrefix : public CSymbolInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

	static bool		ReadPrefix(const char* szName, CChars* pszDest);
	static bool		ReadLowerPrefix(const char* szName, size uiStart, CChars* pszDest);
	static bool		ReadDeclaration(const char* szLine, int32 iColumn, SMemberDeclaration* psDest);
	static bool		GetPrimitiveLetters(SMemberDeclaration* psDeclaration, CArrayChars* paszDest);
	static void		MakeForms(SMemberDeclaration* psDeclaration, CArrayChars* paszLetters, CArrayChars* paszDest);
	static bool		IsCollectionName(const char* szName);
	static bool		IsTextClassName(const char* szName);
	static bool		IsHouseClassName(const char* szKey);

protected:
	static void			AddForm(CChars* pszForm, CArrayChars* paszDest);
	bool				IsInspectedKind(ECPPSymbolKind eKind) override;
	void				InspectSymbol(CCPPIndexSymbol* pcField) override;
	bool				GetLetters(CCPPIndexSymbol* pcField, SMemberDeclaration* psDeclaration, CArrayChars* paszDest);
	const char*			GetClassKey(CCPPIndexSymbol* pcClass);
	static bool			IsCollectionClass(CCPPIndexSymbol* pcClass, const void* pvWith);
	static bool			IsSNamed(CCPPIndexSymbol* pcClass);
	static bool			IsNotSNamed(CCPPIndexSymbol* pcClass, const void* pvWith);
	bool				IsValueClass(CCPPIndexSymbol* pcClass);
	void				Report(CCPPIndexSymbol* pcField, const char* szSubject, SCPPIndexLocation* psPlace, SMemberDeclaration* psDeclaration, const char* szMark, const char* szPrefix, const char* szForm);
	static bool			IsDigits(const char* szText);
};


#endif // __MEMBER_PREFIX_H__

