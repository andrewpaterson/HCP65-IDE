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
#ifndef __OBJECT_RULES_H__
#define __OBJECT_RULES_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SymbolInspection.h"


//The class every object of StandardLib's object system derives from: CObject, the collections and the embedded ones.
#define OBJECT_RULES_OBJECT_BASE	"CEmbeddedObject"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A house rule (CommonLibraries' CLAUDE.md, StandardLib's objects): a class holding a Ptr, a Weak or an object (a
//CObject, a collection) must itself be an object.  The object system sees a Ptr only as a field of an object, named
//in its Class(), and an object only in its heap or embedded in another; one inside a class that isn't an object is a
//pointer the collector can't see, or an object outside its heap.  A field read from its declaration (MemberPrefix's
//reader): a Ptr<> or Weak<>, or a class deriving from CEmbeddedObject, by value or in an array.  ClassFieldsMissing
//checks the other half of the rule, a Ptr in an object that Class() doesn't name.  A Warning: its five on 2026-12-17
//were read and are each the rule broken.
class CObjectRules : public CSymbolInspection
{
public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	bool			IsInspectedKind(ECPPSymbolKind eKind) override;
	void			InspectSymbol(CCPPIndexSymbol* pcField) override;
	const char*		GetHeld(CCPPIndexSymbol* pcField, const char* szLine, int32 iColumn);
	void			Report(CCPPIndexSymbol* pcField, CCPPIndexSymbol* pcClass, SCPPIndexLocation* psPlace, const char* szHeld);
};


#endif // __OBJECT_RULES_H__

