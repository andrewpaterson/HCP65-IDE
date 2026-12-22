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
#ifndef __LOOKUP_DOWNCAST_H__
#define __LOOKUP_DOWNCAST_H__
#include "BaseLib/Chars.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SourceLines.h"
#include "Inspection.h"


class CAnalysis;


#define LOOKUP_DOWNCAST_FEWEST_CASTS	3	//The fewest casts of one function's result that are reported,
#define LOOKUP_DOWNCAST_FEWEST_CLASSES	2	//to this many different classes or more.
#define LOOKUP_DOWNCAST_NAMED_CLASSES	3	//The most classes a finding names.


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A lookup whose result its callers cast to the classes derived from what it returns: (CHCP65Audio*)
//FindBoard(HCP65_AUDIO_NAME), each cast unchecked.  A function returning a pointer to a class with derived classes, its
//result cast (a C cast, static_cast or reinterpret_cast; not dynamic_cast, which checks) at
//LOOKUP_DOWNCAST_FEWEST_CASTS of its calls or more, to LOOKUP_DOWNCAST_FEWEST_CLASSES derived classes or more, and
//taking a key: a list's node cast to its one derived node, a container's object at a position, a pointer's object and
//what a collection of its own kind holds (a map that is a CUnknown, of CUnknowns) are the container's own business, and
//aren't reported.  Read from the calls' lines: a cast written over two lines isn't seen.  Review.
class CLookupDowncast : public CInspection
{
protected:
	CAnalysis*		mpcAnalysis;
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;
	CMapStringInt	mcBases;		//Each class with derived classes, by its name without its scope, to its symbol's index; -1 for a name two have.

public:
	const char*			GetName(void) override;
	const char*			GetFinds(void) override;
	const char*			GetDo(void) override;
	EInspectionTier		GetTier(void) override;
	void				Inspect(CAnalysis* pcAnalysis) override;

protected:
	void				FindBases(void);
	void				InspectFunction(CCPPIndexSymbol* pcFunction);
	CCPPIndexSymbol*	FindReturnedBase(SCPPIndexLocation* psDeclaration);
	bool				IsOwnKind(CCPPIndexSymbol* pcFunction, CCPPIndexSymbol* pcBase);
	void				Report(CCPPIndexSymbol* pcFunction, SCPPIndexLocation* psDeclaration, CCPPIndexSymbol* pcBase, SCPPIndexLocation* psFirst, size uiCasts, CArrayChars* paszClasses);

public:
	static bool			IsKeyedLookup(const char* szKey);
	static bool			MatchCast(const char* szLine, int32 iColumn, CChars* pszType);
	static int32		SkipBack(const char* szLine, int32 iEnd);
	static int32		SkipGroupBack(const char* szLine, int32 iEnd);
	static int32		SkipNameBack(const char* szLine, int32 iEnd);
};


#endif // __LOOKUP_DOWNCAST_H__

