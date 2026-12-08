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
#include <ctype.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IDEContent.h"
#include "IDELocationPreview.h"
#include "IDEMoveMembers.h"
#include "IDESymbolInfo.h"


#define IDE_DECLARATION_PARENS	32		//The brackets a name can be inside, each inside the last, and its declaration still be read.
#define IDE_CALL_LINES			60		//The lines before the caret read to find the call it is in.
#define IDE_CALL_BRACKETS		64



//The brackets a name is inside: where the part it is in starts (after the bracket, or the last comma or semicolon
//since), and how many angle brackets are open, in which a comma isn't a parameter's.
struct SIDEParenLevel
{
	size	uiSeparator;
	int32	iAngle;
};


//An open bracket before the caret: which, where, and the commas after it.
struct SIDECallBracket
{
	char	cBracket;
	size	uiOpen;
	size	uiCommas;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESymbolInfo::Init(void)
{
	szKey.Init();
	uiKind = 0;
	bFunction = false;
	szDeclaration.Init();
	uiName = 0;
	uiNameLength = 0;
	szWhere.Init();
	sPlace.Init();
	aszParameters.Init();
}


void SIDESymbolInfo::Kill(void)
{
	aszParameters.Kill();
	sPlace.szFileName.Kill();
	szWhere.Kill();
	szDeclaration.Kill();
	szKey.Kill();
}


void SIDESymbolDocumentation::Init(void)
{
	sInfo.Init();
	szComment.Init();
	asPages.Init();
}


void SIDESymbolDocumentation::Kill(void)
{
	KillIDELocations(&asPages);
	szComment.Kill();
	sInfo.Kill();
}


void KillIDESymbolInfos(CArrayIDESymbolInfos* pasInfos)
{
	size	i;

	for (i = 0; i < pasInfos->NumElements(); i++)
	{
		pasInfos->Get(i)->Kill();
	}
	pasInfos->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szText from uiStart to uiEnd appended on one line: its comments left
// out and each run of spaces, tabs and line ends one space, none at its
// start or end.  Strings and characters are as they are written.  If puiMark is given, *puiMark (a place in the text) is
// made that place in pszDest.
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEOneLine(const char* szText, size uiStart, size uiEnd, CChars* pszDest, size* puiMark)
{
	size	i;
	size	uiMark;
	size	uiFirst;
	size	uiLiteral;
	bool	bSpace;
	bool	bMarked;

	uiMark = puiMark ? *puiMark : 0;
	uiFirst = pszDest->Length();
	bSpace = false;
	bMarked = (puiMark == NULL);
	for (i = uiStart; i < uiEnd; )
	{
		if (!bMarked && (i >= uiMark))
		{
			if (bSpace && (pszDest->Length() > uiFirst))
			{
				pszDest->Append(' ');
			}
			bSpace = false;
			*puiMark = pszDest->Length();
			bMarked = true;
		}
		if ((szText[i] == ' ') || (szText[i] == '\t') || (szText[i] == '\r') || (szText[i] == '\n'))
		{
			bSpace = true;
			i++;
			continue;
		}
		if ((szText[i] == '/') && (i + 1 < uiEnd) && ((szText[i + 1] == '/') || (szText[i + 1] == '*')))
		{
			SkipSourceNonCode(szText, uiEnd, &i);
			bSpace = true;
			continue;
		}
		if (bSpace && (pszDest->Length() > uiFirst))
		{
			pszDest->Append(' ');
		}
		bSpace = false;

		//A string or a character is as it is written: its spaces are its own, and a // in it starts no comment.
		uiLiteral = i;
		if (((szText[i] == '"') || (szText[i] == '\'')) && (SkipSourceNonCode(szText, uiEnd, &uiLiteral) == SOURCE_SKIPPED_LITERAL))
		{
			pszDest->Append(&szText[i], uiLiteral - i);
			i = uiLiteral;
			continue;
		}
		pszDest->Append(szText[i]);
		i++;
	}
	if (!bMarked)
	{
		*puiMark = pszDest->Length();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The statement that starts at uiBoundary begins with a word a colon ends
// (public, private, protected, case, default): what follows the colon is
// a statement of its own.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDELabelStart(const char* szText, size uiBoundary, size uiColon)
{
	static const char*	aszWords[] = { "public", "private", "protected", "case", "default" };
	size				i;
	size				uiLength;

	while ((uiBoundary < uiColon) && isspace((unsigned char)szText[uiBoundary]))
	{
		uiBoundary++;
	}
	for (i = 0; i < 5; i++)
	{
		uiLength = strlen(aszWords[i]);
		if ((uiBoundary + uiLength <= uiColon) && (memcmp(&szText[uiBoundary], aszWords[i], uiLength) == 0) && !IsSourceNameChar(szText[uiBoundary + uiLength]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters written from the bracket at uiOpen to the one that
// closes it, each on one line; none for "()" and "(void)".
//
//////////////////////////////////////////////////////////////////////////
static void ReadIDEParameters(const char* szText, size uiLength, size uiOpen, CArrayChars* paszDest)
{
	CChars	szParameter;
	size	i;
	size	uiStart;
	int32	iDepth;
	int32	iAngle;
	bool	bEnd;

	iDepth = 0;
	iAngle = 0;
	uiStart = uiOpen + 1;
	for (i = uiOpen + 1; i < uiLength; )
	{
		if (SkipSourceNonCode(szText, uiLength, &i) != SOURCE_SKIPPED_NOTHING)
		{
			continue;
		}
		bEnd = false;
		switch (szText[i])
		{
		case '(': case '[': case '{':
			iDepth++;
			break;
		case ')': case ']': case '}':
			bEnd = (iDepth == 0);
			iDepth--;
			break;
		case '<':
			iAngle++;
			break;
		case '>':
			if ((iAngle > 0) && (szText[i - 1] != '-'))
			{
				iAngle--;
			}
			break;
		case ';':
			bEnd = true;
			break;
		}
		if (bEnd || ((szText[i] == ',') && (iDepth == 0) && (iAngle == 0)))
		{
			szParameter.Init();
			AppendIDEOneLine(szText, uiStart, i, &szParameter, NULL);
			if (!szParameter.Empty() && !(bEnd && (paszDest->NumElements() == 0) && szParameter.Equals("void")))
			{
				paszDest->Add(szParameter.Text());
			}
			szParameter.Kill();
			uiStart = i + 1;
			if (bEnd)
			{
				return;
			}
		}
		i++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration the name at uiName (uiNameLength long) of szText is in,
// appended to pszDest on one line, with where the name is in it and, for
// a function (paszParameters given), its parameters.
//
// It is read from the text alone.  The text before the name is stepped
// through (comments, strings and preprocessor lines over) for where the
// name's statement starts: after the last ; { or } outside brackets, or
// the colon of public: or a case.  A name inside brackets is a parameter,
// or a variable a for declares: its declaration starts after the bracket
// or the last comma, and ends at the next.  An enumerator's is between
// its commas.  Anything else's ends at its body's { or its ;, or at the
// colon before a constructor's initialisers.  A macro's is its #define's
// first line.  False if the name isn't in the text.
//
//////////////////////////////////////////////////////////////////////////
bool ReadIDEDeclaration(const char* szText, size uiLength, size uiName, size uiNameLength, uint8 uiKind, CChars* pszDest, size* puiNameInDest, CArrayChars* paszParameters)
{
	SIDEParenLevel	asParens[IDE_DECLARATION_PARENS];
	SIDEParenLevel*	psParen;
	size			uiDepth;
	size			uiBoundary;
	size			uiComma;
	size			uiStart;
	size			uiEnd;
	size			uiFirst;
	size			uiMark;
	size			i;
	size			j;
	int32			iParen;
	int32			iAngle;
	bool			bLineStart;
	bool			bParameter;
	bool			bEnumerator;
	bool			bSeenParen;
	bool			bEnd;
	int				iSkipped;
	char			c;

	if ((uiName >= uiLength) || (uiName + uiNameLength > uiLength))
	{
		return false;
	}

	uiDepth = 0;
	uiBoundary = 0;
	uiComma = 0;
	bLineStart = true;
	for (i = 0; i < uiName; )
	{
		c = szText[i];
		if (c == '\n')
		{
			bLineStart = true;
			i++;
			continue;
		}
		if ((c == ' ') || (c == '\t') || (c == '\r'))
		{
			i++;
			continue;
		}
		iSkipped = SkipSourceNonCode(szText, uiLength, &i);
		if (iSkipped != SOURCE_SKIPPED_NOTHING)
		{
			bLineStart = bLineStart && (iSkipped == SOURCE_SKIPPED_COMMENT);
			continue;
		}
		if ((c == '#') && bLineStart)
		{
			//A preprocessor line, with the lines a backslash continues it on.  The name in it is a macro: its first line.
			for (j = i; (j < uiLength) && !((szText[j] == '\n') && !((j > 0) && ((szText[j - 1] == '\\') || ((szText[j - 1] == '\r') && (j > 1) && (szText[j - 2] == '\\'))))); j++)
			{
			}
			if (uiName < j)
			{
				for (uiEnd = i; (uiEnd < j) && (szText[uiEnd] != '\n'); uiEnd++)
				{
				}
				while ((uiEnd > uiName + uiNameLength) && ((szText[uiEnd - 1] == '\\') || (szText[uiEnd - 1] == '\r')))
				{
					uiEnd--;
				}
				uiFirst = pszDest->Length();
				uiMark = uiName;
				AppendIDEOneLine(szText, i, uiEnd, pszDest, &uiMark);
				*puiNameInDest = uiMark - uiFirst;
				return true;
			}
			i = j;
			if (uiDepth == 0)
			{
				uiBoundary = i;
				uiComma = i;
			}
			continue;
		}
		bLineStart = false;
		psParen = ((uiDepth > 0) && (uiDepth <= IDE_DECLARATION_PARENS)) ? &asParens[uiDepth - 1] : NULL;
		switch (c)
		{
		case ';':
			if (uiDepth == 0)
			{
				uiBoundary = i + 1;
				uiComma = i + 1;
			}
			else if (psParen)
			{
				psParen->uiSeparator = i + 1;
			}
			break;
		case '{':
		case '}':
			if (uiDepth == 0)
			{
				uiBoundary = i + 1;
				uiComma = i + 1;
			}
			break;
		case '(':
			uiDepth++;
			if (uiDepth <= IDE_DECLARATION_PARENS)
			{
				asParens[uiDepth - 1].uiSeparator = i + 1;
				asParens[uiDepth - 1].iAngle = 0;
			}
			break;
		case ')':
			if (uiDepth > 0)
			{
				uiDepth--;
			}
			break;
		case ',':
			if (uiDepth == 0)
			{
				uiComma = i + 1;
			}
			else if (psParen && (psParen->iAngle == 0))
			{
				psParen->uiSeparator = i + 1;
			}
			break;
		case '<':
			if (psParen)
			{
				psParen->iAngle++;
			}
			break;
		case '>':
			if (psParen && (psParen->iAngle > 0) && (szText[i - 1] != '-'))
			{
				psParen->iAngle--;
			}
			break;
		case ':':
			if ((i + 1 < uiLength) && (szText[i + 1] == ':'))
			{
				i++;
			}
			else if ((uiDepth == 0) && IsIDELabelStart(szText, uiBoundary, i))
			{
				uiBoundary = i + 1;
				uiComma = i + 1;
			}
			break;
		}
		i++;
	}

	bParameter = uiDepth > 0;
	bEnumerator = !bParameter && (uiKind == CPPSK_Enumerator);
	uiStart = uiBoundary;
	if (bParameter && (uiDepth <= IDE_DECLARATION_PARENS))
	{
		uiStart = asParens[uiDepth - 1].uiSeparator;
	}
	else if (bEnumerator && (uiComma > uiStart))
	{
		uiStart = uiComma;
	}

	//Its end.
	iParen = 0;
	iAngle = 0;
	bSeenParen = false;
	bEnd = false;
	for (i = uiName + uiNameLength; (i < uiLength) && !bEnd; )
	{
		if (SkipSourceNonCode(szText, uiLength, &i) != SOURCE_SKIPPED_NOTHING)
		{
			continue;
		}
		c = szText[i];
		if (bParameter)
		{
			if ((c == '(') || (c == '[') || (c == '{'))
			{
				iParen++;
			}
			else if ((c == ')') || (c == ']') || (c == '}'))
			{
				bEnd = (iParen == 0);
				iParen--;
			}
			else if (c == '<')
			{
				iAngle++;
			}
			else if ((c == '>') && (iAngle > 0) && (szText[i - 1] != '-'))
			{
				iAngle--;
			}
			else if (((c == ',') || (c == ';')) && (iParen == 0) && (iAngle == 0))
			{
				bEnd = true;
			}
		}
		else if (bEnumerator)
		{
			if (c == '(')
			{
				iParen++;
			}
			else if (c == ')')
			{
				iParen--;
			}
			else if (((c == ',') || (c == '}')) && (iParen <= 0))
			{
				bEnd = true;
			}
		}
		else
		{
			if (c == '(')
			{
				iParen++;
				bSeenParen = true;
			}
			else if ((c == ')') && (iParen > 0))
			{
				iParen--;
			}
			else if (((c == '{') || (c == ';')) && (iParen == 0))
			{
				bEnd = true;
			}
			else if (c == ':')
			{
				if ((i + 1 < uiLength) && (szText[i + 1] == ':'))
				{
					i++;
				}
				else if ((iParen == 0) && bSeenParen)
				{
					bEnd = true;
				}
			}
		}
		if (!bEnd)
		{
			i++;
		}
	}
	uiEnd = i;

	uiFirst = pszDest->Length();
	uiMark = uiName;
	AppendIDEOneLine(szText, uiStart, uiEnd, pszDest, &uiMark);
	*puiNameInDest = uiMark - uiFirst;

	//A variable given a list: "int ai[] =" is "int ai[]".
	while ((pszDest->Length() > uiFirst + *puiNameInDest + uiNameLength) && ((pszDest->GetChar(pszDest->Length() - 1) == '=') || (pszDest->GetChar(pszDest->Length() - 1) == ' ')))
	{
		pszDest->RemoveLastCharacter();
	}
	if (pszDest->Length() - uiFirst > IDE_DECLARATION_MAXIMUM)
	{
		pszDest->SetLength(uiFirst + IDE_DECLARATION_MAXIMUM);
		pszDest->Append(" ...");
	}

	//A function's parameters: in the bracket after its name (and, a template's, its arguments).
	if (paszParameters && !bParameter && !bEnumerator)
	{
		i = uiName + uiNameLength;
		while ((i < uiEnd) && isspace((unsigned char)szText[i]))
		{
			i++;
		}
		if ((i < uiEnd) && (szText[i] == '<'))
		{
			for (iAngle = 0; i < uiEnd; i++)
			{
				if (szText[i] == '<')
				{
					iAngle++;
				}
				else if ((szText[i] == '>') && (--iAngle == 0))
				{
					i++;
					break;
				}
			}
			while ((i < uiEnd) && isspace((unsigned char)szText[i]))
			{
				i++;
			}
		}
		if ((i < uiEnd) && (szText[i] == '('))
		{
			ReadIDEParameters(szText, uiEnd, i, paszParameters);
		}
	}
	return true;
}


static bool ReadIDESymbolInfoAt(CIDEContent* pcContent, const char* szKey, CArrayIDELocations* pasLocations, uint8 uiKind, SIDESymbolInfo* psDest);


//////////////////////////////////////////////////////////////////////////
//
// The symbol szKey's declaration read from where the index says it is
// declared: a function's from its declaration (a class's member as its
// class writes it), anything else's from its definition; the other if it
// hasn't that.  False if the index hasn't it declared anywhere, or its
// file can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool ReadIDESymbolInfo(CIDEContent* pcContent, const char* szKey, SIDESymbolInfo* psDest)
{
	CArrayIDELocations	asLocations;
	uint8				uiKind;
	bool				bResult;

	asLocations.Init();
	uiKind = 0;
	bResult = pcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiKind) && ReadIDESymbolInfoAt(pcContent, szKey, &asLocations, uiKind, psDest);
	KillIDELocations(&asLocations);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, of a symbol whose places (pasLocations) and kind the index
// has given already.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadIDESymbolInfoAt(CIDEContent* pcContent, const char* szKey, CArrayIDELocations* pasLocations, uint8 uiKind, SIDESymbolInfo* psDest)
{
	SIDELocation*		psLocation;
	SIDELocation*		psBest;
	CTextFile			cFile;
	CChars				szScope;
	const char*			szText;
	const char*			szName;
	size				uiLength;
	size				uiName;
	size				i;
	uint8				uiWanted;
	bool				bResult;

	psDest->bFunction = IsCPPFunctionKind(uiKind);
	uiWanted = psDest->bFunction ? (uint8)CPPIR_Declaration : (uint8)CPPIR_Definition;
	psBest = NULL;
	for (i = 0; i < pasLocations->NumElements(); i++)
	{
		psLocation = pasLocations->Get(i);
		if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && ((psBest == NULL) || ((psBest->uiRole != uiWanted) && (psLocation->uiRole == uiWanted))))
		{
			psBest = psLocation;
		}
	}
	bResult = false;
	if (psBest)
	{
		cFile.Init();
		if (pcContent->GetDocuments()->GetFileText(psBest->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			uiName = FindIDETextOffset(szText, psBest->iLine, psBest->iColumn);
			psDest->uiNameLength = (psBest->iLength > 0) ? (size)psBest->iLength : 0;
			bResult = ReadIDEDeclaration(szText, uiLength, uiName, psDest->uiNameLength, uiKind, &psDest->szDeclaration, &psDest->uiName, psDest->bFunction ? &psDest->aszParameters : NULL);
			if (bResult && (psDest->uiName + psDest->uiNameLength > psDest->szDeclaration.Length()))
			{
				psDest->uiNameLength = 0;
			}
		}
		cFile.Kill();
	}
	if (bResult)
	{
		psDest->szKey.Set(szKey);
		psDest->uiKind = uiKind;
		psDest->sPlace.szFileName.Set(psBest->szFileName);
		psDest->sPlace.iLine = psBest->iLine;
		psDest->sPlace.iColumn = psBest->iColumn;
		psDest->sPlace.iLength = psBest->iLength;
		psDest->sPlace.uiRole = psBest->uiRole;

		//"CShape, Shape.h:15": the scope of what a class or a namespace has.
		szScope.Init();
		if ((uiKind != CPPSK_Variable) && (uiKind != CPPSK_Parameter) && (uiKind != CPPSK_Label) && (uiKind != CPPSK_TypeParameter) && (uiKind != CPPSK_ValueParameter))
		{
			GetIDEScopedName(szKey, &szScope);
			szName = strrchr(szScope.Text(), ':');
			if (szName && (szName > szScope.Text()) && (szName[-1] == ':'))
			{
				psDest->szWhere.Append(szScope.Text(), (size)(szName - szScope.Text()) - 1);
				psDest->szWhere.Append(", ");
			}
		}
		szScope.Kill();
		psDest->szWhere.Append(GetIDEFileNamePart(psBest->szFileName.Text()));
		psDest->szWhere.Append(':');
		psDest->szWhere.Append((int32)(psBest->iLine + 1));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the /* */ comment that ends on the line before uiLineStart
// starts, with nothing but white space before it on its line, and that
// line's end in *puiEnd.  MAX_SIZE if the line before doesn't end a
// block comment, or its comment follows code.
//
//////////////////////////////////////////////////////////////////////////
static size FindIDEBlockCommentAbove(const char* szText, size uiLineStart, size* puiEnd)
{
	size	uiEnd;
	size	uiOpen;
	size	uiOpenLine;

	if (uiLineStart == 0)
	{
		return MAX_SIZE;
	}
	uiEnd = SkipIDEWhiteSpaceBack(szText, uiLineStart);
	if ((uiEnd < 2) || (szText[uiEnd - 1] != '/') || (szText[uiEnd - 2] != '*') || (FindIDELineStart(szText, uiEnd - 1) != FindIDELineStart(szText, uiLineStart - 1)))
	{
		//The line before doesn't end with */ (a blank line between them parts them).
		return MAX_SIZE;
	}
	for (uiOpen = uiEnd - 2; uiOpen > 0; uiOpen--)
	{
		if ((szText[uiOpen - 1] == '/') && (szText[uiOpen] == '*'))
		{
			break;
		}
	}
	if (uiOpen == 0)
	{
		return MAX_SIZE;
	}
	uiOpen--;
	uiOpenLine = FindIDELineStart(szText, uiOpen);
	if (SkipSourceBlanks(szText, uiOpenLine) != uiOpen)
	{
		return MAX_SIZE;
	}
	*puiEnd = uiEnd;
	return uiOpenLine;
}


//////////////////////////////////////////////////////////////////////////
//
// The comment over what is named at uiName of szText, appended: the //
// lines directly over its line (FindIDECommentStart), or a /* */ or /**
// */ comment that ends directly over it, or with neither the // (or ///<)
// or /* */ (or /**<) comment after it on its line.  It is plain text:
// each line is given without its slashes, its comment's opening and
// closing marks, the stars down its side and the space after them; a
// line of nothing but those is left out, and so are the empty lines at
// its start and its end.  At most IDE_COMMENT_MAXIMUM characters are.
//
//////////////////////////////////////////////////////////////////////////
void ReadIDEComment(const char* szText, size uiLength, size uiName, CChars* pszDest)
{
	CChars	szLines;
	size	uiLineStart;
	size	uiStart;
	size	uiEnd;
	size	uiLineEnd;
	size	uiBlank;
	size	i;
	char	cQuote;
	bool	bText;
	bool	bBlock;
	bool	bFirst;

	if (uiName > uiLength)
	{
		return;
	}
	uiLineStart = FindIDELineStart(szText, uiName);
	uiStart = FindIDECommentStart(szText, uiName);
	uiEnd = uiLineStart;
	bBlock = false;
	if (uiStart == uiLineStart)
	{
		uiStart = FindIDEBlockCommentAbove(szText, uiLineStart, &uiEnd);
		bBlock = uiStart != MAX_SIZE;
	}
	if ((uiStart == uiLineStart) || (uiStart == MAX_SIZE))
	{
		//None over it: the one after it on its line, if a // or /* there is outside its strings and characters.
		uiStart = uiLineStart;
		cQuote = 0;
		uiEnd = uiLineStart;
		for (i = uiName; (i < uiLength) && (szText[i] != '\n'); i++)
		{
			if (cQuote != 0)
			{
				if ((szText[i] == '\\') && (i + 1 < uiLength) && (szText[i + 1] != '\n'))
				{
					i++;
				}
				else if (szText[i] == cQuote)
				{
					cQuote = 0;
				}
			}
			else if ((szText[i] == '"') || (szText[i] == '\''))
			{
				cQuote = szText[i];
			}
			else if ((szText[i] == '/') && (i + 1 < uiLength) && (szText[i + 1] == '/'))
			{
				uiStart = i;
				for (uiEnd = i; (uiEnd < uiLength) && (szText[uiEnd] != '\n'); uiEnd++)
				{
				}
				break;
			}
			else if ((szText[i] == '/') && (i + 1 < uiLength) && (szText[i + 1] == '*'))
			{
				uiStart = i;
				for (uiEnd = i + 2; (uiEnd + 1 < uiLength) && !((szText[uiEnd] == '*') && (szText[uiEnd + 1] == '/')); uiEnd++)
				{
				}
				uiEnd = (uiEnd + 1 < uiLength) ? uiEnd + 2 : uiLength;
				bBlock = true;
				break;
			}
		}
		if (uiEnd == uiLineStart)
		{
			return;
		}
	}

	//A line at a time: from after its marks to its end, without the white space there.
	szLines.Init();
	uiBlank = 0;
	bText = false;
	bFirst = true;
	i = uiStart;
	while ((i < uiEnd) && (szLines.Length() < IDE_COMMENT_MAXIMUM))
	{
		for (; (i < uiEnd) && ((szText[i] == ' ') || (szText[i] == '\t')); i++)
		{
		}
		if (bBlock)
		{
			//The opening /* or /**, or the stars down the side.
			if ((i + 1 < uiEnd) && (szText[i] == '/') && (szText[i + 1] == '*'))
			{
				i++;
			}
			for (; (i < uiEnd) && (szText[i] == '*') && !((i + 1 < uiEnd) && (szText[i + 1] == '/')); i++)
			{
			}
		}
		else
		{
			for (; (i < uiEnd) && (szText[i] == '/'); i++)
			{
			}
		}
		if (bFirst && (i < uiEnd) && ((szText[i] == '<') || (szText[i] == '!')))
		{
			//A Doxygen ///<, /**<, //! or /*!.
			i++;
		}
		bFirst = false;
		uiStart = i;
		for (; (i < uiEnd) && (szText[i] != '\n'); i++)
		{
		}
		uiLineEnd = i;
		if (bBlock && (uiLineEnd >= uiStart + 2) && (szText[uiLineEnd - 1] == '/') && (szText[uiLineEnd - 2] == '*'))
		{
			//The closing */, and the stars before it.
			for (uiLineEnd -= 2; (uiLineEnd > uiStart) && (szText[uiLineEnd - 1] == '*'); uiLineEnd--)
			{
			}
		}
		for (; (uiLineEnd > uiStart) && ((szText[uiLineEnd - 1] == ' ') || (szText[uiLineEnd - 1] == '\t') || (szText[uiLineEnd - 1] == '\r')); uiLineEnd--)
		{
		}
		if ((uiStart < uiLineEnd) && (szText[uiStart] == ' '))
		{
			uiStart++;
		}
		if (uiStart == uiLineEnd)
		{
			//An empty line, or a rule: kept only between lines that say something.
			uiBlank += bText ? 1 : 0;
		}
		else
		{
			for (; uiBlank > 0; uiBlank--)
			{
				szLines.Append('\n');
			}
			if (bText)
			{
				szLines.Append('\n');
			}
			szLines.Append(&szText[uiStart], uiLineEnd - uiStart);
			bText = true;
		}
		if (i < uiEnd)
		{
			i++;
		}
	}
	pszDest->Append(szLines);
	szLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The comment of the symbol's place of role uiRole, the first the index
// gives, appended.  False if it has no such place, its file can't be
// read, or nothing is written there.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadIDECommentOf(CIDEContent* pcContent, CArrayIDELocations* pasLocations, uint8 uiRole, CChars* pszDest)
{
	SIDELocation*	psLocation;
	CTextFile		cFile;
	const char*		szText;
	size			uiLength;
	size			uiWas;
	size			i;

	uiWas = pszDest->Length();
	for (i = 0; i < pasLocations->NumElements(); i++)
	{
		psLocation = pasLocations->Get(i);
		if (psLocation->uiRole == uiRole)
		{
			cFile.Init();
			if (pcContent->GetDocuments()->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength))
			{
				ReadIDEComment(szText, uiLength, FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn), pszDest);
			}
			cFile.Kill();
			break;
		}
	}
	return pszDest->Length() > uiWas;
}


//////////////////////////////////////////////////////////////////////////
//
// What is written about the symbol szKey: what it is (ReadIDESymbolInfo),
// the comment over its definition or else its declaration, and a place in
// each documentation page that names it, at most IDE_DOCUMENTED_MAXIMUM
// of them.  False if the index hasn't it declared anywhere.
//
//////////////////////////////////////////////////////////////////////////
bool ReadIDESymbolDocumentation(CIDEContent* pcContent, const char* szKey, SIDESymbolDocumentation* psDest)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	SIDELocation*		psPage;
	size				i;
	size				j;
	uint8				uiKind;
	bool				bResult;

	asLocations.Init();
	uiKind = 0;
	bResult = pcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiKind) && ReadIDESymbolInfoAt(pcContent, szKey, &asLocations, uiKind, &psDest->sInfo);
	if (bResult)
	{
		if (!ReadIDECommentOf(pcContent, &asLocations, CPPIR_Definition, &psDest->szComment))
		{
			ReadIDECommentOf(pcContent, &asLocations, CPPIR_Declaration, &psDest->szComment);
		}
		for (i = 0; i < asLocations.NumElements(); i++)
		{
			psLocation = asLocations.Get(i);
			if (psLocation->uiUsage != CPPUT_Documentation)
			{
				continue;
			}
			//One place a page, the first in it.
			psPage = NULL;
			for (j = 0; j < psDest->asPages.NumElements(); j++)
			{
				if (psDest->asPages.Get(j)->szFileName.Equals(psLocation->szFileName))
				{
					psPage = psDest->asPages.Get(j);
					break;
				}
			}
			if (psPage == NULL)
			{
				if (psDest->asPages.NumElements() == IDE_DOCUMENTED_MAXIMUM)
				{
					continue;
				}
				psPage = psDest->asPages.Add();
				psPage->Init(psLocation->szFileName.Text());
				psPage->iLine = -1;
			}
			if ((psPage->iLine < 0) || ComesBeforeIDEPlace(psLocation->iLine, psLocation->iColumn, psPage->iLine, psPage->iColumn))
			{
				psPage->iLine = psLocation->iLine;
				psPage->iColumn = psLocation->iColumn;
				psPage->iLength = psLocation->iLength;
				psPage->uiRole = psLocation->uiRole;
				psPage->uiFlags = psLocation->uiFlags;
				psPage->uiUsage = psLocation->uiUsage;
				psPage->iContainer = psLocation->iContainer;
			}
		}
		SortIDELocations(&psDest->asPages);
	}
	KillIDELocations(&asLocations);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The type a symbol is declared with, appended: a variable's, a field's
// or a parameter's is its declaration without its name and what it starts
// as ("CShape*", "int[4]"); a function's is what it returns; anything
// else's (a class, a typedef) is its declaration.  Words that say where
// it is kept, not what it is (static, extern, virtual ...), are left out.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDEDeclaredType(SIDESymbolInfo* psInfo, CChars* pszDest)
{
	CChars				szType;
	const char*			szDeclaration;
	size				uiEnd;
	size				uiStart;
	size				uiLength;
	size				i;
	bool				bFound;
	bool				bValue;

	bValue = (psInfo->uiKind == CPPSK_Variable) || (psInfo->uiKind == CPPSK_Field) || (psInfo->uiKind == CPPSK_Parameter) || (psInfo->uiKind == CPPSK_ValueParameter);
	if ((!bValue && !psInfo->bFunction) || (psInfo->uiNameLength == 0))
	{
		pszDest->Append(psInfo->szDeclaration);
		return;
	}

	//Before its name, less the scope it is defined with ("int CCircle::").
	szDeclaration = psInfo->szDeclaration.Text();
	uiEnd = psInfo->uiName;
	bFound = true;
	while (bFound)
	{
		while ((uiEnd > 0) && (szDeclaration[uiEnd - 1] == ' '))
		{
			uiEnd--;
		}
		bFound = (uiEnd >= 2) && (szDeclaration[uiEnd - 1] == ':') && (szDeclaration[uiEnd - 2] == ':');
		if (bFound)
		{
			uiEnd -= 2;
			while ((uiEnd > 0) && IsSourceNameChar(szDeclaration[uiEnd - 1]))
			{
				uiEnd--;
			}
		}
	}
	if ((uiEnd > 0) && (szDeclaration[uiEnd - 1] == '~'))
	{
		uiEnd--;
	}

	uiStart = 0;
	bFound = true;
	while (bFound)
	{
		bFound = false;
		for (i = 0; i < NumIDENotTypeWords(); i++)
		{
			uiLength = strlen(GetIDENotTypeWord(i));
			if ((uiStart + uiLength < uiEnd) && (memcmp(&szDeclaration[uiStart], GetIDENotTypeWord(i), uiLength) == 0) && (szDeclaration[uiStart + uiLength] == ' '))
			{
				uiStart += uiLength + 1;
				bFound = true;
			}
		}
	}
	szType.Init();
	if (uiEnd > uiStart)
	{
		szType.Append(&szDeclaration[uiStart], uiEnd - uiStart);
	}

	//An array's bounds are after its name.
	if (bValue)
	{
		i = psInfo->uiName + psInfo->uiNameLength;
		while (szDeclaration[i] == '[')
		{
			uiStart = i;
			while ((szDeclaration[i] != '\0') && (szDeclaration[i] != ']'))
			{
				i++;
			}
			if (szDeclaration[i] == ']')
			{
				i++;
			}
			szType.Append(&szDeclaration[uiStart], i - uiStart);
		}
	}
	szType.StripWhitespace();
	pszDest->Append(szType);
	szType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The name the character at uiPosition is in, or just after: where it
// starts and ends.  False if it is in none, or in a number.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDENameAt(const char* szText, size uiPosition, size* puiStart, size* puiEnd)
{
	size	uiStart;
	size	uiEnd;

	uiStart = uiPosition;
	uiEnd = uiPosition;
	while (IsSourceNameChar(szText[uiEnd]))
	{
		uiEnd++;
	}
	while ((uiStart > 0) && IsSourceNameChar(szText[uiStart - 1]))
	{
		uiStart--;
	}
	if ((uiEnd == uiStart) || isdigit((unsigned char)szText[uiStart]))
	{
		return false;
	}
	*puiStart = uiStart;
	*puiEnd = uiEnd;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The call whose arguments the caret (uiCaret, in szText) is among: the
// innermost bracket open before it that follows a name which isn't a
// statement's (if, while ...).  Where the name is, where the bracket is
// and which argument the caret is in, from 0.  The lines before the caret
// are read from a line's start, IDE_CALL_LINES of them at most.  False if
// it is in none: outside every bracket, or in a block inside one.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDECall(const char* szText, size uiCaret, size* puiNameStart, size* puiNameEnd, size* puiOpen, size* puiArgument)
{
	static const char*	aszWords[] = { "if", "while", "for", "switch", "return", "sizeof", "catch", "alignof", "decltype", "else", "do" };
	SIDECallBracket		asBrackets[IDE_CALL_BRACKETS];
	SIDECallBracket*	psBracket;
	size				uiBrackets;
	size				uiStart;
	size				uiLines;
	size				uiEnd;
	size				uiName;
	size				uiLength;
	size				i;
	size				j;
	int32				iAngle;
	bool				bWord;
	char				c;

	uiStart = uiCaret;
	uiLines = 0;
	while ((uiStart > 0) && (uiLines < IDE_CALL_LINES))
	{
		uiStart--;
		if (szText[uiStart] == '\n')
		{
			uiLines++;
		}
	}
	if ((uiStart > 0) || (szText[uiStart] == '\n'))
	{
		uiStart++;
	}

	uiBrackets = 0;
	for (i = uiStart; i < uiCaret; )
	{
		j = i;
		if (SkipSourceNonCode(szText, uiCaret, &j) != SOURCE_SKIPPED_NOTHING)
		{
			//The caret inside a comment or a string is in no call's arguments... but a string's is: only a comment ends it.
			if ((j >= uiCaret) && (szText[i] == '/') && (szText[uiCaret - 1] != '\n') && (szText[i + 1] == '/'))
			{
				return false;
			}
			i = j;
			continue;
		}
		c = szText[i];
		if ((c == '(') || (c == '{') || (c == '['))
		{
			if (uiBrackets < IDE_CALL_BRACKETS)
			{
				asBrackets[uiBrackets].cBracket = c;
				asBrackets[uiBrackets].uiOpen = i;
				asBrackets[uiBrackets].uiCommas = 0;
			}
			uiBrackets++;
		}
		else if ((c == ')') || (c == '}') || (c == ']'))
		{
			if (uiBrackets > 0)
			{
				uiBrackets--;
			}
		}
		else if ((c == ',') && (uiBrackets > 0) && (uiBrackets <= IDE_CALL_BRACKETS))
		{
			asBrackets[uiBrackets - 1].uiCommas++;
		}
		i++;
	}
	if (uiBrackets > IDE_CALL_BRACKETS)
	{
		return false;
	}

	for (i = uiBrackets; i > 0; i--)
	{
		psBracket = &asBrackets[i - 1];
		if (psBracket->cBracket == '{')
		{
			return false;
		}
		if (psBracket->cBracket != '(')
		{
			continue;
		}

		//The name before it, over spaces and a template's arguments.
		uiEnd = psBracket->uiOpen;
		while ((uiEnd > uiStart) && isspace((unsigned char)szText[uiEnd - 1]))
		{
			uiEnd--;
		}
		if ((uiEnd > uiStart) && (szText[uiEnd - 1] == '>'))
		{
			for (iAngle = 0; uiEnd > uiStart; uiEnd--)
			{
				if (szText[uiEnd - 1] == '>')
				{
					iAngle++;
				}
				else if ((szText[uiEnd - 1] == '<') && (--iAngle == 0))
				{
					uiEnd--;
					break;
				}
			}
		}
		uiName = uiEnd;
		while ((uiName > uiStart) && IsSourceNameChar(szText[uiName - 1]))
		{
			uiName--;
		}
		if ((uiName == uiEnd) || isdigit((unsigned char)szText[uiName]))
		{
			continue;
		}
		bWord = false;
		for (j = 0; j < 11; j++)
		{
			uiLength = strlen(aszWords[j]);
			bWord = bWord || ((uiEnd - uiName == uiLength) && (memcmp(&szText[uiName], aszWords[j], uiLength) == 0));
		}
		if (bWord)
		{
			continue;
		}
		*puiNameStart = uiName;
		*puiNameEnd = uiEnd;
		*puiOpen = psBracket->uiOpen;
		*puiArgument = psBracket->uiCommas;
		return true;
	}
	return false;
}

