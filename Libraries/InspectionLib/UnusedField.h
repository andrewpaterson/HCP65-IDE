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
#ifndef __UNUSED_FIELD_H__
#define __UNUSED_FIELD_H__
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"
#include "SourceLines.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A public or protected field nothing reads (a private one is UnusedPrivateMember's).  A library's field may be read by
//a program not in the solution, so its finding says "in this solution".  Not a test's, one a macro declares, nor one
//whose name a unit that didn't parse has.  Not a static one (a template may name it through its parameter), one of a
//class whose code isn't all in the solution (a member function declared and not defined), one of a hash's key (hashed
//and compared whole), nor one of a layout: a struct with a pad, reserved, unused or spare field, or one in a file with
//#pragma pack (a file's or a protocol's).  Nor one of a class with a destructor, a reference, a volatile one or a
//union's (CVariableTypes): its writes do something though nothing reads it.
class CUnusedField : public CInspection
{
protected:
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;
	CMapStringInt	mcLeftOut;	//The classes whose fields aren't judged: code not seen, or a layout.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			AddFinding(CAnalysis* pcAnalysis, CCPPIndexSymbol* pcField, int iUses, bool bFix);
	bool			IsCandidate(CCPPIndexSymbol* pcField, SCPPIndexLocation** ppsDeclaration);
	void			FindLeftOutClasses(void);
	bool			IsHashKey(CCPPIndexSymbol* pcClass);
	bool			IsLeftOut(CCPPIndexSymbol* pcField, SCPPIndexLocation* psDeclaration);
	static void		GetClass(CCPPIndexSymbol* pcMember, CChars* pszDest);
};


#endif // __UNUSED_FIELD_H__

