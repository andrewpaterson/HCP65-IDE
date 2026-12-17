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
#ifndef __SYMBOL_INSPECTION_H__
#define __SYMBOL_INSPECTION_H__
#include "CppCompilerLib/CPPIndex.h"
#include "SourceLines.h"
#include "Inspection.h"


class CAnalysis;


//How many typedefs FindDeclaredClass follows to the class one names.
#define SYMBOL_INSPECTION_MOST_TYPEDEFS	4


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A check of each symbol of a kind the index has (IsInspectedKind), one at a time (InspectSymbol), with the source
//lines to read their declarations from.
class CSymbolInspection : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;

public:
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	virtual bool		IsInspectedKind(ECPPSymbolKind eKind) = 0;
	virtual void		InspectSymbol(CCPPIndexSymbol* pcSymbol) = 0;

public:
	static CCPPIndexSymbol*	FindType(CCPPIndex* pcIndex, CCPPIndexSymbol* pcField, const char* szType);
	static CCPPIndexSymbol*	FindScopedType(CCPPIndex* pcIndex, const char* szKey, const char* szType);
	static CCPPIndexSymbol*	FindDeclaredClass(CCPPIndex* pcIndex, CSourceLines* pcLines, CCPPIndexSymbol* pcField, const char* szType);
	static bool				ReadTypedefTarget(const char* szLine, CChars* pszDest);
	static bool				DerivesFrom(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass, const char* szBase);
	static bool				IsKey(CCPPIndexSymbol* pcClass, const void* pvKey);
};


#endif // __SYMBOL_INSPECTION_H__

