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
#ifndef __TEMPLATE_ONE_INSTANTIATION_H__
#define __TEMPLATE_ONE_INSTANTIATION_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/MapStringInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A class template of a program's files that is only ever written with one set of arguments: generality nothing uses.
//Each reference outside the template's own code is read from its file for the arguments after its name; a reference
//without them (a deduction, an alias the reader can't see through), or in another template (its arguments may be that
//template's parameters), leaves the template out.  A library's template
//may be another solution's to instantiate, so isn't judged.
class CTemplateOneInstantiation : public CInspection
{
protected:
	CMapStringInt	mcFiles;	//A file's name to its lines in maaszLines.
	CArrayChars*	maaszLines;
	size			muiFiles;

public:
	const char*		GetName(void) override;
	EInspectionTier	GetTier(void) override;
	void			Inspect(CAnalysis* pcAnalysis) override;

protected:
	bool			FindArguments(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation, CChars* pszDest);
	CArrayChars*	GetLines(const char* szFileName);
	bool			IsInTemplate(CCPPIndex* pcIndex, CCPPIndexSymbol* pcTemplate, int32 iContainer);
	bool			IsInOtherTemplate(CCPPIndex* pcIndex, int32 iContainer);
};


#endif // __TEMPLATE_ONE_INSTANTIATION_H__

