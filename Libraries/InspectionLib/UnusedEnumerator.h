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
#ifndef __UNUSED_ENUMERATOR_H__
#define __UNUSED_ENUMERATOR_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//One enum's unused enumerators, by symbol index; iEnum is -1 for an enumerator not in an enum.
struct SUnusedEnum
{
	int32		iEnum;
	CArrayInt	aiUnused;
};


typedef CArrayTemplate<SUnusedEnum>	CArrayUnusedEnums;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The enumerators nothing names, an enum's in one finding that names them all.  A library's may be named by a program not in the solution, so its finding says "in this
//solution".  Not its enum's first (a zeroed object's value), a bound (Num, Max, Count, First, Last or End starting the
//part after its prefix), one of an enum something casts to (its values come as numbers: a file's, a protocol's), a
//test's, one a macro declares, nor one whose name a unit that didn't parse has.
//The finding names the arrays the enum's count sizes ("gaszNames[C_NumColours] ="): an enumerator's row in one must go
//with it, which Safe Delete does.
class CUnusedEnumerator : public CInspection
{
protected:
	CCPPIndex*			mpcIndex;
	CMapStringInt		mcFirsts;	//Each enum, by symbol index as text, to its first enumerator's symbol index.
	CArrayUnusedEnums	masEnums;

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;
	static bool		IsBound(const char* szName);

protected:
	SUnusedEnum*	FindEnum(int32 iEnum);
	void			Report(CAnalysis* pcAnalysis, SUnusedEnum* psEnum);
	size			CountEnumerators(int32 iEnum);
	void			AppendSizedArrays(int32 iEnum, CChars* pszDest);
	bool			IsUsed(CCPPIndexSymbol* pcEnumerator);
	void			FindFirsts(void);
	bool			IsCastTo(int32 iEnum);
	int32			FindEnumSymbol(CCPPIndexSymbol* pcEnumerator);
	static void		GetEnumKey(int32 iEnum, CChars* pszDest);
};


#endif // __UNUSED_ENUMERATOR_H__

