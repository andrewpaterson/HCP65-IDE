/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __IDE_TEXT_H__
#define __IDE_TEXT_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"


class CMarkupTag;


struct SCPPSyntaxRange;


//What the features ask of a file's text, by a place in it: names, lines and the white space between.
bool	IsIDENameChar(char c);
bool	IsIDEIdentifier(const char* szName);
bool	IsIDEKeyword(const char* szName);
size	NumIDENotTypeWords(void);
const char*	GetIDENotTypeWord(size uiIndex);
bool	IsIDEName(const char* szName);
const char*	FindIDEStepArgument(const char* szStep, const char* szPrefix);
void	PrintIDEDialogCheck(const char* szDialog, bool bApproved, const char* szError);
int64	ChooseIDESoonerWait(int64 iSoonest, int64 iWait);
bool	ReadIDEBoolAttribute(CMarkupTag* pcTag, const char* szName, bool bDefault);
CChars*	AppendIDECount(CChars* pszDest, size uiCount, const char* szOne, const char* szMany);
bool	HasIDEUnsafeFileChar(const char* szFileName);
bool	RenameIDEFileName(CChars* pszFile, const char* szFrom, const char* szTo);


//What kind of file a name is, by its extension in any case (CleanupPlan3 A7, question 12: one list, the union of
//the IDE's four).
enum EIDEFileType
{
	IFT_CPP,		//.cpp .cc .cxx
	IFT_C,			//.c
	IFT_Header,		//.h .hpp .hh .hxx .inl
	IFT_Other,

	IFT_Count
};


EIDEFileType	FindIDEFileType(const char* szFileName);
bool	IsIDEHeaderFile(const char* szFileName);
bool	IsIDESourceFile(const char* szFileName);


//Why a file name is refused: the projects' files can't name it (CleanupPlan3 P1).
#define IDE_UNSAFE_FILE_NAME	"a project can't name a file with & < > \" ; % $ @ ' ? or * in its name"
size	FindIDETextOffset(const char* szText, int32 iLine, int32 iColumn);
void	FindIDERangeOffsets(const char* szText, SCPPSyntaxRange* psRange, size* puiStart, size* puiEnd);
bool	ComesBeforeIDEPlace(int32 iLine, int32 iColumn, int32 iOtherLine, int32 iOtherColumn);
size	FindIDENextLine(const char* szText, size uiAt);
size	FindIDELineStart(const char* szText, size uiAt);
void	FindIDELineColumn(const char* szText, size uiAt, int32* piLine, int32* piColumn);
bool	FindIDEWordAt(const char* szText, size uiPosition, size* puiStart, size* puiEnd);
size	FindIDECommentStart(const char* szText, size uiAt);
size	FindIDEDirective(const char* szText, size uiLineStart, size* puiName, size* puiAfter);
size	SkipIDEWhiteSpaceBack(const char* szText, size ui);
size	SkipIDEBlanks(const char* szText, size uiAt);
size	SkipIDEBlanksAndReturns(const char* szText, size uiAt);
size	SkipIDEWhiteSpace(const char* szText, size uiAt);
size	FindIDELineEnd(const char* szText, size uiAt);
size	FindIDENameEnd(const char* szText, size uiAt);
size	SkipIDEBlanksBack(const char* szText, size uiAt);
size	FindIDENameStart(const char* szText, size uiAt);
int		SkipIDENonCode(const char* szText, size uiLength, size* pui);
bool	IsIDECharacterStart(const char* szText, size uiAt);
bool	ContainsIDEWord(const char* szText, const char* szWord);
bool	StartsWithIDEWord(const char* szText, const char* szWord);
bool	IsIDECompoundText(const char* szText);
size	SkipIDEByteOrderMark(const char* szText);
bool	ContainsIDEScopedName(const char* szText, const char* szName);
size	FindIDELineBefore(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix);
bool	IsIDEConstructorName(const char* szScope, const char* szName);
size	FindIDELineAfter(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix);


//What SkipIDENonCode stepped over.
#define IDE_SKIPPED_NOTHING		0
#define IDE_SKIPPED_COMMENT		1
#define IDE_SKIPPED_LITERAL		2


#endif // __IDE_TEXT_H__

