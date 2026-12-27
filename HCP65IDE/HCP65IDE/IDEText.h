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
#include "BaseLib/StringHelper.h"
#include "IndexLib/SourceText.h"
#include "CppCompilerLib/CPPHighlighter.h"


class CMarkupTag;


struct SCPPSyntaxRange;


//What the features ask of a file's text, by a place in it: names, lines and the white space between.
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
CChars*	AppendIDECannot(CChars* pszDest, const char* szDoing, const char* szName, const char* szWhyNot);
void	MakeIDESentence(CChars* psz);
bool	HasIDEUnsafeFileChar(const char* szFileName);
bool	RenameIDEFileName(CChars* pszFile, const char* szFrom, const char* szTo);


//Why a file name is refused: the projects' files can't name it.
#define IDE_UNSAFE_FILE_NAME	"a project can't name a file with & < > \" ; % $ @ ' ? or * in its name"
size	FindIDETextOffset(const char* szText, int32 iLine, int32 iColumn);
void	FindIDERangeOffsets(const char* szText, SCPPSyntaxRange* psRange, size* puiStart, size* puiEnd);
bool	ComesBeforeIDEPlace(int32 iLine, int32 iColumn, int32 iOtherLine, int32 iOtherColumn);
size	FindIDENextLine(const char* szText, size uiAt);
void	FindIDELineColumn(const char* szText, size uiAt, int32* piLine, int32* piColumn);
bool	FindIDEWordAt(const char* szText, size uiPosition, size* puiStart, size* puiEnd);
size	SkipIDEWhiteSpaceBack(const char* szText, size ui);
size	SkipIDEBlanksAndReturns(const char* szText, size uiAt);
size	SkipIDEWhiteSpace(const char* szText, size uiAt);
size	FindIDELineEnd(const char* szText, size uiAt);
bool	IsIDELineEnd(char c);
bool	IsIDEStatementEdge(char c);
bool	IsIDEHeadEnd(char c);
bool	IsIDEMacroParametersEnd(char c);
size	SkipIDEBlanksAndSemicolons(const char* szText, size uiAt);
size	SkipIDEBlankLinesBefore(const char* szText, size uiAt);
size	FindIDEDirectiveEnd(const char* szText, size uiAt, size* puiLine, int32* piLine);
size	FindIDENameEnd(const char* szText, size uiAt);
size	SkipIDEBlanksBack(const char* szText, size uiAt);
bool	FindIDEClassHead(const char* szText, size uiAt, bool* pbBases, size* puiLast);
bool	IsIDECompoundText(const char* szText);
size	SkipIDEByteOrderMark(const char* szText);
bool	ContainsIDEScopedName(const char* szText, const char* szName);
size	FindIDELineBefore(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix);
bool	IsIDEConstructorName(const char* szScope, const char* szName);
size	FindIDELineAfter(const char* szText, size uiToken, CChars* pszPrefix, CChars* pszSuffix);


//////////////////////////////////////////////////////////////////////////
//
// A scripted answer to a dialog ("name:value", ApplyEdits) given to a
// text field if it is szName's ("name:"): true if it was.
//
//////////////////////////////////////////////////////////////////////////
template<class P>
bool ApplyIDETextEdit(const char* szEdit, const char* szName, P pField)
{
	const char*	szArgument;

	szArgument = FindIDEStepArgument(szEdit, szName);
	if (szArgument)
	{
		pField->SetText(szArgument);
	}
	return szArgument != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// As ApplyIDETextEdit, to a check box: "true" ticks it, anything else
// clears it.
//
//////////////////////////////////////////////////////////////////////////
template<class P>
bool ApplyIDETickEdit(const char* szEdit, const char* szName, P pBox)
{
	const char*	szArgument;

	szArgument = FindIDEStepArgument(szEdit, szName);
	if (szArgument)
	{
		pBox->SetTicked(StringCompare(szArgument, "true") == 0);
	}
	return szArgument != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// As ApplyIDETextEdit, to a list or a combo box: the argument is the
// index of the item chosen.
//
//////////////////////////////////////////////////////////////////////////
template<class P>
bool ApplyIDEChoiceEdit(const char* szEdit, const char* szName, P pChoice)
{
	const char*	szArgument;

	szArgument = FindIDEStepArgument(szEdit, szName);
	if (szArgument)
	{
		pChoice->Select(atoi(szArgument));
	}
	return szArgument != NULL;
}


#endif // __IDE_TEXT_H__

