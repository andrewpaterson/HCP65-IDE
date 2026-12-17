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
#ifndef __SOURCE_LINES_H__
#define __SOURCE_LINES_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/MapStringInt.h"
#include "BaseLib/PrimitiveTypes.h"
#include "CppCompilerLib/CPPIndex.h"


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Source files' lines, for the checks that read what the index doesn't keep (a template's arguments, the value a field
//is assigned): each file is read once, and at most SOURCE_LINES_FILES of them are kept.
class CSourceLines
{
protected:
	CMapStringInt	mcFiles;	//A file's name to its lines in maaszLines.
	CArrayChars*	maaszLines;
	size			muiFiles;

public:
	void			Init(void);
	void			Kill(void);

	CArrayChars*	Get(const char* szFileName);
	const char*		GetLine(const char* szFileName, int32 iLine);
	const char*		GetPlaceLine(CCPPIndex* pcIndex, SCPPIndexLocation* psPlace);

	static bool		Read(const char* szFileName, CArrayChars* paszDest);
	static bool		ReadTypeBefore(const char* szLine, int32 iColumn, CChars* pszType, bool* pbIndirect);
};


#endif // __SOURCE_LINES_H__

