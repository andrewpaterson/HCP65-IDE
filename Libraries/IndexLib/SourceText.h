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
#ifndef __SOURCE_TEXT_H__
#define __SOURCE_TEXT_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayChars.h"


//What kind of file a name is, by its extension in any case (the user's ruling: one list, the union of the IDE's
//four).
enum ESourceFileKind
{
	SFK_CPP,		//.cpp .cc .cxx
	SFK_C,			//.c
	SFK_Header,		//.h .hpp .hh .hxx .inl
	SFK_Other,

	SFK_Count
};


//What SkipSourceNonCode stepped over.
#define SOURCE_SKIPPED_NOTHING		0
#define SOURCE_SKIPPED_COMMENT		1
#define SOURCE_SKIPPED_LITERAL		2


//Where a header's include guard is (FindSourceIncludeGuard).
struct SSourceIncludeGuard
{
	size	uiIfndef;	//Where its #ifndef is.
	size	uiName;		//Where the guard's name starts on that line,
	size	uiNameEnd;	//and ends.
	size	uiDefine;	//Where the #define of the name is,
	size	uiAfter;	//and where the line after it starts.
};


//What the IDE's and the Analyse command's scanners ask of a file's text that isn't preprocessed: names, directives,
//and the comments and literals to step over (moved from the IDE's IDEText so the include checks read #includes as
//Optimise #includes does).
size			FindSourceNameStart(const char* szText, size uiAt);
bool			IsSourceCharacterStart(const char* szText, size uiAt);
int				SkipSourceNonCode(const char* szText, size uiLength, size* pui);
size			SkipSourceBlanks(const char* szText, size uiAt);
size			FindSourceLineStart(const char* szText, size uiAt);
size			FindSourceCommentStart(const char* szText, size uiAt);
size			FindSourceDirective(const char* szText, size uiLineStart, size* puiName, size* puiAfter);
size			SkipSourceOpening(const char* szText);
bool			FindSourceIncludeGuard(const char* szText, size uiAt, SSourceIncludeGuard* psDest);
int				CompareSourcePlaces(const char* szFile1, int32 iLine1, int32 iColumn1, const char* szFile2, int32 iLine2, int32 iColumn2);
ESourceFileKind	FindSourceFileKind(const char* szFileName);
bool			IsSourceHeaderFile(const char* szFileName);
bool			IsSourceDeclarationsFile(const char* szName, size uiLength);
bool			IsSourceUnitFile(const char* szFileName);
bool			IsSourceOwnHeader(const char* szFileName, const char* szHeader);
size			SplitSourceTopLevel(const char* szText, size uiLength, bool bAngles, CArrayChars* paszDest);
bool			FindSourceAngleBrackets(const char* szText, size uiLength, size* puiOpen, size* puiClose);
size			FindSourceTemplateParameterNames(const char* szTemplate, CArrayChars* paszDest);


#endif // __SOURCE_TEXT_H__

