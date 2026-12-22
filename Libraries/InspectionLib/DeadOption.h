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
#ifndef __DEAD_OPTION_H__
#define __DEAD_OPTION_H__
#include "BaseLib/Chars.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"
#include "SourceLines.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A bool or enum field that is read, but that every assignment (and its initialiser) gives the same constant: the
//option's other values are never chosen, so the code that tests for them never runs (CleanupReview2 F13, a breakpoint's
//bEnabled never set false).  Each write is read from its file: one that isn't "= constant", an initialiser list's
//"(constant)" or a default member initialiser leaves the field out, as does its address taken ("&mbX", "&C::mbX") or
//its name in a macro's arguments or in a unit that didn't parse.  One of the writes must start it (its initialiser, a
//constructor or an Init, Clear, Reset or Zero member): one set only elsewhere may get its other value from its object
//being zeroed, as may one of a class that zeroes itself ("memset(this, ...)").  Not a test's.
class CDeadOption : public CInspection
{
protected:
	CCPPIndex*		mpcIndex;
	CSourceLines	mcLines;
	CMapStringInt	mcEnums;		//Each enum's name, without its scope.
	CMapStringInt	mcEnumerators;	//CAnalysis::FindEnumerators.
	CMapStringInt	mcZeroedClasses;	//Each class a member of which zeroes it, "memset(this, ...)".
	CMapStringInt	mcUnparsedNames;	//Each name the units that didn't parse have: their writes aren't in the index.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	void			FindZeroedClasses(void);
	bool			IsZeroed(CCPPIndexSymbol* pcField);
	bool			IsOption(SCPPIndexLocation* psDeclaration);
	virtual bool	IsOptionType(CChars* pszType);
	virtual bool	IsOnlyInInit(void);
	virtual void	AppendMessage(CCPPIndexSymbol* pcField, CChars* pszValue, size uiWrites, CChars* pszDest);
	bool			GetType(SCPPIndexLocation* psDeclaration, CChars* pszDest);
	bool			FindOnlyValue(CCPPIndexSymbol* pcField, CChars* pszValue, size* puiWrites);
	int				ReadWrite(SCPPIndexLocation* psLocation, bool bDeclaration, CChars* pszValue);
	bool			IsInInit(CCPPIndexSymbol* pcField, int32 iContainer);
	bool			IsAddressTaken(SCPPIndexLocation* psLocation);
	bool			IsMacroArgument(const char* szLine, const char* sz);
	bool			IsConstant(CChars* pszValue);
	const char*		GetLine(SCPPIndexLocation* psLocation);
};


#endif // __DEAD_OPTION_H__

