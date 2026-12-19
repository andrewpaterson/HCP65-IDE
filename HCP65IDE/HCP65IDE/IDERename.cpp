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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "SupportLib/PNGWriter.h"
#include "StandardLib/ClassDefines.h"
#include "IndexLib/DocsSite.h"
#include "IndexLib/MarkdownSpans.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDEDefinitions.h"
#include "IDEContextActions.h"
#include "IDERenameAssembly.h"


#define IDE_RENAME_SETTINGS_TAG			"Rename"
#define IDE_RENAME_COMMENTS_ATTRIBUTE		"SearchInComments"
#define IDE_RENAME_TEXT_ATTRIBUTE			"SearchForText"
#define IDE_RENAME_TYPE_COMMENTS_ATTRIBUTE	"SearchInCommentsForTypes"
#define IDE_RENAME_TYPE_TEXT_ATTRIBUTE		"SearchForTextForTypes"
#define IDE_RENAME_FILES_ATTRIBUTE			"RenameFilesForTypes"


//How Rename found a place: the index has it, or a search found it as text the index doesn't have or in a comment or string.
enum EIDERenamePlace
{
	IRP_Index,
	IRP_Text,
	IRP_Comment,
	IRP_Link,		//A link to the class's page, which the website makes from its description: classes/<Class>.md.

	IRP_NumKinds
};


//A place Rename changes: the file (its index in the rename's files) and where the old name starts in its text.
struct SIDEPlace
{
	size	uiFile;
	size	uiStart;
	uint8	uiKind;		//EIDERenamePlace.
};





//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddIDEOccurrence(SIDELineCounter* psLines, size uiStart, bool bComment, CArrayIDENameOccurrences* pasDest)
{
	SIDENameOccurrence*	psOccurrence;

	psLines->MoveTo(uiStart);
	psOccurrence = pasDest->Add();
	psOccurrence->uiStart = uiStart;
	psOccurrence->iLine = psLines->iLine;
	psOccurrence->iColumn = (int32)(uiStart - psLines->uiLineStart);
	psOccurrence->bComment = bComment;
}


//////////////////////////////////////////////////////////////////////////
//
// Each place szName is a whole word in szText from uiStart to uiEnd.
// With bLayout (a type's name) also where a word is one of its generated
// layout constants: "SIZEOF_CFat", and "CFat_muiID" (see
// IsIDELayoutPrefix), the name in it.
//
//////////////////////////////////////////////////////////////////////////
void FindIDEWords(const char* szText, size uiStart, size uiEnd, const char* szName, size uiNameLength, bool bComment, SIDELineCounter* psLines, CArrayIDENameOccurrences* pasDest, bool bLayout)
{
	size	i;
	size	j;

	for (i = uiStart; i + uiNameLength <= uiEnd; i++)
	{
		if ((i != 0) && IsAsciiNameCharacter(szText[i - 1]))
		{
			continue;
		}
		if ((szText[i] == szName[0]) && (strncmp(&szText[i], szName, uiNameLength) == 0) && !IsAsciiNameCharacter(szText[i + uiNameLength]))
		{
			AddIDEOccurrence(psLines, i, bComment, pasDest);
			i += uiNameLength - 1;
		}
		else if (bLayout && IsAsciiNameCharacter(szText[i]))
		{
			for (j = i; (j < uiEnd) && IsAsciiNameCharacter(szText[j]); j++)
			{
			}
			if ((j - i == 7 + uiNameLength) && (strncmp(&szText[i], "SIZEOF_", 7) == 0) && (strncmp(&szText[i + 7], szName, uiNameLength) == 0))
			{
				AddIDEOccurrence(psLines, i + 7, bComment, pasDest);
			}
			else if (IsIDELayoutPrefix(&szText[i], j - i, szName, uiNameLength))
			{
				AddIDEOccurrence(psLines, i, bComment, pasDest);
			}
			i = j - 1;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Past the string or character literal at uiAt (SkipSourceNonCode), into
// *puiEnd; false if none starts there (a digit separator).
//
//////////////////////////////////////////////////////////////////////////
static bool FindIDELiteralEnd(const char* szText, size uiLength, size uiAt, size* puiEnd)
{
	*puiEnd = uiAt;
	return SkipSourceNonCode(szText, uiLength, puiEnd) == SOURCE_SKIPPED_LITERAL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a C or C++ file names szName: as an identifier in its code
// (bCode), and as a word in its comments, strings and character literals
// (bComments).  The file isn't preprocessed: code an #if leaves out is
// searched as any other.
//
//////////////////////////////////////////////////////////////////////////
void FindIDECppOccurrences(const char* szText, size uiLength, const char* szName, bool bCode, bool bComments, SIDELineCounter* psLines, CArrayIDENameOccurrences* pasDest, bool bLayout)
{
	size		uiNameLength;
	size		i;
	size		j;
	size		k;
	char		c;
	char		cNext;
	const char*	szEnd;
	CChars		szClose;

	uiNameLength = strlen(szName);
	i = 0;
	while (i < uiLength)
	{
		c = szText[i];
		cNext = (i + 1 < uiLength) ? szText[i + 1] : '\0';
		if ((c == '/') && (cNext == '/'))
		{
			szEnd = strchr(&szText[i], '\n');
			j = szEnd ? (size)(szEnd - szText) : uiLength;
			if (bComments)
			{
				FindIDEWords(szText, i + 2, j, szName, uiNameLength, true, psLines, pasDest, bLayout);
			}
			i = j;
		}
		else if ((c == '/') && (cNext == '*'))
		{
			szEnd = strstr(&szText[i + 2], "*/");
			j = szEnd ? (size)(szEnd - szText) : uiLength;
			if (bComments)
			{
				FindIDEWords(szText, i + 2, j, szName, uiNameLength, true, psLines, pasDest, bLayout);
			}
			i = szEnd ? j + 2 : uiLength;
		}
		else if (((c == '"') || (c == '\'')) && FindIDELiteralEnd(szText, uiLength, i, &k))
		{
			//To its closing quote, or the end of its line (a raw string's to its delimiter, lines and quotes in it), as
			//every scanner steps over it.
			if ((k - 1 > i) && (szText[k - 1] == c))
			{
				j = k - 1;
			}
			else
			{
				j = ((k > i + 1) && (szText[k - 1] == '\n')) ? k - 1 : k;
			}
			if (bComments)
			{
				FindIDEWords(szText, i + 1, j, szName, uiNameLength, true, psLines, pasDest, bLayout);
			}
			i = k;
		}
		else if (((c >= '0') && (c <= '9')) || ((c == '.') && (cNext >= '0') && (cNext <= '9')))
		{
			//A number, with its suffix, exponent sign and digit separators.
			for (j = i + 1; j < uiLength; j++)
			{
				if (IsAsciiNameCharacter(szText[j]) || (szText[j] == '.') || ((szText[j] == '\'') && (j + 1 < uiLength) && IsAsciiNameCharacter(szText[j + 1])))
				{
					continue;
				}
				if (((szText[j] == '+') || (szText[j] == '-')) && strchr("eEpP", szText[j - 1]))
				{
					continue;
				}
				break;
			}
			i = j;
		}
		else if (IsAsciiNameCharacter(c))
		{
			for (j = i + 1; (j < uiLength) && IsAsciiNameCharacter(szText[j]); j++)
			{
			}
			if ((j < uiLength) && (szText[j] == '"') && (szText[j - 1] == 'R') &&
				((j - i == 1) || ((j - i == 2) && strchr("uUL", szText[i])) || ((j - i == 3) && (strncmp(&szText[i], "u8", 2) == 0))))
			{
				//A raw string: R"delimiter( ... )delimiter".
				for (k = j + 1; (k < uiLength) && (szText[k] != '(') && (k - j <= 17); k++)
				{
				}
				szClose.Init(")");
				szClose.AppendSubString(szText, j + 1, k);
				szClose.Append('"');
				szEnd = strstr(&szText[k < uiLength ? k : uiLength], szClose.Text());
				if (bComments && (k < uiLength))
				{
					FindIDEWords(szText, k + 1, szEnd ? (size)(szEnd - szText) : uiLength, szName, uiNameLength, true, psLines, pasDest, bLayout);
				}
				i = szEnd ? (size)(szEnd - szText) + szClose.Length() : uiLength;
				szClose.Kill();
				continue;
			}
			if (bCode && (j - i == uiNameLength) && (strncmp(&szText[i], szName, uiNameLength) == 0))
			{
				AddIDEOccurrence(psLines, i, false, pasDest);
			}
			i = j;
		}
		else
		{
			i++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A text file Rename's text search looks in.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDERenameTextFile(const char* szFileName)
{
	size	uiLength;

	uiLength = strlen(szFileName);
	return ((uiLength > 4) && (StringInsensitiveCompare(&szFileName[uiLength - 4], ".txt") == 0)) ||
		   ((uiLength > 3) && (StringInsensitiveCompare(&szFileName[uiLength - 3], ".md") == 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	msRenameTarget.Init();

	//As IntelliJ's: a type's name is looked for in comments and as text, anything else's isn't.
	mabComments[0] = false;
	mabText[0] = false;
	mabComments[1] = true;
	mabText[1] = true;
	mbFiles = true;
	maszClassFiles.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpRenameDialog);
	M_Pointer(mpRenameField);
	M_Pointer(mpRenameError);
	M_Pointer(mpCommentsBox);
	M_Pointer(mpTextBox);
	M_Pointer(mpFilesBox);
	U_Unknown(CArrayChars, maszClassFiles);
	U_Bool(mbFiles);
	U_Unknown(SIDERenameTarget, msRenameTarget);
	U_BoolArray(mabComments, 2);
	U_BoolArray(mabText, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::Free(void)
{
	maszClassFiles.Kill();
	msRenameTarget.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The target is a function's parameter: the index names a parameter at
// its first place.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::IsParameterTarget(SIDERenameTarget* psTarget)
{
	SIDELocation*	psLocation;
	ECPPSymbolKind	eKind;

	if (psTarget->asLocations.NumElements() == 0)
	{
		return false;
	}
	psLocation = psTarget->asLocations.Get(0);
	return mpcContent->GetCodeModel()->FindSymbolKindAt(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn, &eKind) && (eKind == CPPSK_Parameter);
}


//////////////////////////////////////////////////////////////////////////
//
// The texts a parameter is in, as triples of file (in paszFiles), start
// and end in paiDest: each declaration and definition its places are in,
// from the comment lines above it to its body's } (or, for a declaration,
// to the end of its line).  Its files' editors are open (RenameSymbol
// opened them for its places).
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::FindParameterScopes(SIDERenameTarget* psTarget, CArrayChars* paszFiles, CArrayInt* paiDest)
{
	SIDELocation*	psLocation;
	Ptr<CTextArea>	pEditor;
	const char*		szText;
	size			uiFile;
	size			uiAt;
	size			i;
	size			j;

	for (i = 0; i < psTarget->asLocations.NumElements(); i++)
	{
		psLocation = psTarget->asLocations.Get(i);
		uiFile = mpcContent->GetDocuments()->FindEditedFile(paszFiles, psLocation->szFileName.Text());
		pEditor = mpcContent->GetDocuments()->FindTab(paszFiles->GetText(uiFile))->GetEditor();
		szText = pEditor->GetText();
		uiAt = pEditor->GetLineStart((size)psLocation->iLine) + (size)psLocation->iColumn;

		//A place inside a text already found is done.
		for (j = 0; j < paiDest->NumElements(); j += 3)
		{
			if ((paiDest->GetValue(j) == (int)uiFile) && ((size)paiDest->GetValue(j + 1) <= uiAt) && (uiAt < (size)paiDest->GetValue(j + 2)))
			{
				break;
			}
		}
		if (j == paiDest->NumElements())
		{
			paiDest->Add((int)uiFile);
			paiDest->Add((int)FindIDECommentsAbove(szText, pEditor->GetLineStart((size)psLocation->iLine)));
			paiDest->Add((int)FindIDEFunctionEnd(szText, strlen(szText), uiAt));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The places of szName in the texts of paiScopes (FindParameterScopes):
// its code's when bCode, its comments' and strings' when bComments.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::FindScopeOccurrences(CArrayChars* paszFiles, CArrayInt* paiScopes, const char* szName, bool bCode, bool bComments, CArrayIDEPlaces* pasDest)
{
	Ptr<CTextArea>				pEditor;
	const char*					szText;
	size						uiFile;
	size						uiStart;
	size						i;
	size						j;
	SIDELineCounter				sLines;
	CArrayIDENameOccurrences	asFound;
	SIDEPlace*					psPlace;

	for (i = 0; i < paiScopes->NumElements(); i += 3)
	{
		uiFile = (size)paiScopes->GetValue(i);
		uiStart = (size)paiScopes->GetValue(i + 1);
		pEditor = mpcContent->GetDocuments()->FindTab(paszFiles->GetText(uiFile))->GetEditor();
		szText = pEditor->GetText();
		asFound.Init();
		sLines.Init(&szText[uiStart]);
		FindIDECppOccurrences(&szText[uiStart], (size)paiScopes->GetValue(i + 2) - uiStart, szName, bCode, bComments, &sLines, &asFound);
		for (j = 0; j < asFound.NumElements(); j++)
		{
			psPlace = pasDest->Add();
			psPlace->uiFile = uiFile;
			psPlace->uiStart = uiStart + asFound.Get(j)->uiStart;
			psPlace->uiKind = asFound.Get(j)->bComment ? IRP_Comment : IRP_Text;
		}
		asFound.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's name in the comments and strings of its function's own
// texts (paiScopes), and in their code where the index has nothing (an
// #if this configuration leaves out), added to pasPlaces.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::SearchScopeComments(SIDERenameTarget* psTarget, CArrayChars* paszFiles, CArrayInt* paiScopes, CArrayIDEPlaces* pasPlaces)
{
	CArrayIDEPlaces	asFound;
	SIDEPlace*		psFound;
	Ptr<CTextArea>	pEditor;
	size			uiLine;
	uint8			uiRole;
	size			i;

	asFound.Init();
	FindScopeOccurrences(paszFiles, paiScopes, psTarget->szName.Text(), true, true, &asFound);
	for (i = 0; i < asFound.NumElements(); i++)
	{
		psFound = asFound.Get(i);
		if (psFound->uiKind == IRP_Text)
		{
			//Code the index has a place at is a place already (or another symbol's).
			pEditor = mpcContent->GetDocuments()->FindTab(paszFiles->GetText(psFound->uiFile))->GetEditor();
			uiLine = pEditor->FindLine(psFound->uiStart);
			if (mpcContent->GetCodeModel()->FindRoleAt(paszFiles->GetText(psFound->uiFile), (int)uiLine, (int)(psFound->uiStart - pEditor->GetLineStart(uiLine)), &uiRole))
			{
				continue;
			}
		}
		pasPlaces->Add(psFound);
	}
	asFound.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szNewName is already code in a parameter's function's texts
// (paiScopes): another parameter's name or a local's, or a member or
// global the body uses, which the renamed parameter would hide.  Where,
// as file:line, in pszWhere.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::IsNameInScope(CArrayChars* paszFiles, CArrayInt* paiScopes, const char* szNewName, CChars* pszWhere)
{
	CArrayIDEPlaces	asFound;
	SIDEPlace*		psFound;
	bool			bFound;

	asFound.Init();
	FindScopeOccurrences(paszFiles, paiScopes, szNewName, true, false, &asFound);
	bFound = asFound.NumElements() > 0;
	if (bFound)
	{
		psFound = asFound.Get(0);
		pszWhere->Append(paszFiles->GetText(psFound->uiFile));
		pszWhere->Append(':');
		pszWhere->Append(mpcContent->GetDocuments()->FindTab(paszFiles->GetText(psFound->uiFile))->GetEditor()->FindLine(psFound->uiStart) + 1);
	}
	asFound.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Renames what is at the caret to szNewName as a finding's fix does:
// without the dialog, a parameter's comments in its function renamed
// too (SearchScopeComments).  False, the status line saying why, if it
// can't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::RenameAtCaret(const char* szNewName)
{
	SIDERenameTarget	sTarget;
	const char*			szProblem;
	CChars				szMessage;
	bool				bResult;

	bResult = false;
	sTarget.Init();
	szMessage.Init();
	if (!FindRenameTarget(&sTarget))
	{
		mpcContent->ShowStatus("Nothing to rename at the caret.");
	}
	else if (!sTarget.bRenamable)
	{
		AppendIDECannot(&szMessage, "rename ", sTarget.szName.Text(), sTarget.szWhyNot.Text());
		mpcContent->ShowStatus(szMessage.Text());
	}
	else
	{
		szProblem = FindNameProblem(&sTarget, szNewName);
		if (szProblem != NULL)
		{
			szMessage.Append(sTarget.szName)->Append(" can't be renamed ")->Append(szNewName)->Append(": ")->Append(szProblem);
			mpcContent->ShowStatus(szMessage.Text());
		}
		else
		{
			bResult = RenameSymbol(&sTarget, szNewName, NULL, NULL, true);
		}
	}
	szMessage.Kill();
	sTarget.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the comment lines just above the line starting at uiLineStart
// start (each line's first text "//"): uiLineStart if there are none.
//
//////////////////////////////////////////////////////////////////////////
size FindIDECommentsAbove(const char* szText, size uiLineStart)
{
	size	uiStart;
	size	uiPrevious;
	size	i;

	uiStart = uiLineStart;
	while (uiStart > 0)
	{
		uiPrevious = uiStart - 1;
		while ((uiPrevious > 0) && (szText[uiPrevious - 1] != '\n'))
		{
			uiPrevious--;
		}
		for (i = uiPrevious; CTextNavigation::IsSpaceOrTab(szText[i]); i++)
		{
		}
		if ((szText[i] != '/') || (szText[i + 1] != '/'))
		{
			break;
		}
		uiStart = uiPrevious;
	}
	return uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// The end of the declaration or definition whose parameter list uiAt is
// in: past its body's } (braces in comments, strings and characters not
// counted), or the end of its line if a ; comes first.  The text's end
// if neither does.
//
//////////////////////////////////////////////////////////////////////////
size FindIDEFunctionEnd(const char* szText, size uiLength, size uiAt)
{
	size	i;
	int		iParentheses;
	int		iBraces;
	char	cQuote;

	iParentheses = 1;
	iBraces = 0;
	for (i = uiAt; i < uiLength; i++)
	{
		if ((szText[i] == '/') && (szText[i + 1] == '/'))
		{
			while ((i < uiLength) && (szText[i] != '\n'))
			{
				i++;
			}
		}
		else if ((szText[i] == '/') && (szText[i + 1] == '*'))
		{
			for (i += 2; (i + 1 < uiLength) && !((szText[i] == '*') && (szText[i + 1] == '/')); i++)
			{
			}
			i++;
		}
		else if ((szText[i] == '"') || (szText[i] == '\''))
		{
			cQuote = szText[i];
			for (i++; (i < uiLength) && (szText[i] != cQuote) && (szText[i] != '\n'); i++)
			{
				if (szText[i] == '\\')
				{
					i++;
				}
			}
		}
		else if (szText[i] == '(')
		{
			iParentheses++;
		}
		else if (szText[i] == ')')
		{
			iParentheses--;
		}
		else if ((szText[i] == ';') && (iParentheses <= 0) && (iBraces == 0))
		{
			while ((i < uiLength) && (szText[i] != '\n'))
			{
				i++;
			}
			return i;
		}
		else if ((szText[i] == '{') && (iParentheses <= 0))
		{
			iBraces++;
		}
		else if ((szText[i] == '}') && (iParentheses <= 0))
		{
			iBraces--;
			if (iBraces == 0)
			{
				return i + 1;
			}
		}
	}
	return uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol named at the active editor's caret, or by its selection: a
// selection must be in one name, on one line, else it isn't renamable.
// False if no symbol is named there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::FindRenameTarget(SIDERenameTarget* psDest)
{
	Ptr<CTextArea>	pEditor;
	size			uiStart;
	size			uiEnd;
	int				iLine;
	int				iStartColumn;
	int				iEndColumn;
	uint8			uiRole;
	bool			bInName;
	SIDELocation*	psLocation;
	size			i;

	if (!HasActiveTab())
	{
		return false;
	}

	//The index is brought up to date with the editors first.
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();

	if (!mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iStartColumn, &uiRole) ||
		!mpcContent->GetCodeModel()->FindRenameTarget(mpcContent->GetDocuments()->GetActiveTab()->GetFileName(), iLine, iStartColumn, psDest))
	{
		return false;
	}
	pEditor = mpcContent->GetDocuments()->GetEditor();
	if (!pEditor->GetSelection(&uiStart, &uiEnd))
	{
		return true;
	}

	//The selection is all in the name named where it starts.
	bInName = false;
	if (pEditor->FindLine(uiEnd) == (size)iLine)
	{
		iEndColumn = (int)(uiEnd - pEditor->GetLineStart((size)iLine));
		for (i = 0; i < psDest->asLocations.NumElements(); i++)
		{
			psLocation = psDest->asLocations.Get(i);
			if ((psLocation->iLine == (int32)iLine) && psLocation->szFileName.Equals(mpcContent->GetDocuments()->GetActiveTab()->GetFileName()) &&
				(psLocation->iColumn <= iStartColumn) && (iEndColumn <= psLocation->iColumn + psLocation->iLength))
			{
				bInName = true;
				break;
			}
		}
	}
	if (!bInName)
	{
		psDest->bRenamable = false;
		psDest->szWhyNot.Set("the selection isn't a name");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Rename is shown at the next tick: ShowModal can't be called from the
// input (Shift+F6 or a menu click) that asks for it.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::QueueRename(void)
{
	//In Solution Explorer, as in IntelliJ's Project view, it renames the selected file.
	if (IsExplorerFocussed())
	{
		mpcContent->GetFileRename()->RenameExplorerFile();
		return;
	}
	mpcContent->GetWindow()->Post(this, &CIDERename::ShowQueuedRename);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Solution Explorer has the keys: Rename is Rename File there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::IsExplorerFocussed(void) const
{
	return mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() == mpcContent->GetSolutions()->GetExplorer()->GetTree();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::ShowQueuedRename(void)
{
	ShowRename();
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's Rename: the new name for the symbol at the caret asked for,
// then every place it is written changed (see RenameSymbol).  False if
// nothing was renamed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::ShowRename(void)
{
	SIDERenameTarget	sTarget;
	CChars				szPrompt;
	CChars				szNewName;
	bool				bResult;
	CFileUtil			cFileUtil;
	CChars				szFiles;
	CChars				szFileName;
	size				i;

	sTarget.Init();
	if (!FindRenameTarget(&sTarget))
	{
		mpcContent->ShowStatus("Nothing to rename at the caret.");
		sTarget.Kill();
		return false;
	}
	if (!sTarget.bRenamable)
	{
		mpcContent->ShowCannot("rename ", sTarget.szName.Text(), sTarget.szWhyNot.Text());
		sTarget.Kill();
		return false;
	}

	msRenameTarget.Kill();
	msRenameTarget.Init();
	msRenameTarget.szKey.Set(sTarget.szKey);
	msRenameTarget.szName.Set(sTarget.szName);

	szPrompt.Init("Rename '");
	szPrompt.Append(sTarget.szName);
	szPrompt.Append("'");
	if (sTarget.uiOverrides > 0)
	{
		//IntelliJ renames a method's whole hierarchy with it.
		AppendIDECount(szPrompt.Append(" and "), sTarget.uiOverrides, " override", " overrides");
	}
	szPrompt.Append(" to:");
	OMallocHeld<CDialog>(mpRenameDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Rename");
	mpRenameField = mpRenameDialog->AddTextField(szPrompt.Text(), sTarget.szName.Text());
	mpRenameField->SelectAll();
	if (sTarget.uiFamily > 0)
	{
		//A template's body names it and other classes' members by one name: they can only be renamed together.
		szFiles.Init();
		AppendRenamedWith(&sTarget, &szFiles);
		mpRenameDialog->GetForm()->AddText(szFiles.Text(), true);
		szFiles.Kill();
	}
	mpCommentsBox = mpRenameDialog->AddCheckBox("Search in comments and strings", mabComments[sTarget.bType]);
	mpTextBox = mpRenameDialog->AddCheckBox("Search for text occurrences", mabText[sTarget.bType]);

	//A type's files can be renamed with it, as IntelliJ renames a class's file.
	maszClassFiles.ReInit();
	mpFilesBox = NULL;
	if (mpcContent->GetFileRename()->FindClassFiles(&sTarget, &maszClassFiles))
	{
		szFiles.Init();
		for (i = 0; i < maszClassFiles.NumElements(); i++)
		{
			szFileName.Init();
			cFileUtil.GetFileName(&szFileName, maszClassFiles.GetText(i));
			szFiles.Append(i > 0 ? ", " : "");
			szFiles.Append(szFileName);
			szFileName.Kill();
		}
		mpFilesBox = mpRenameDialog->AddCheckBox("Rename files", mbFiles);
		mpRenameDialog->GetForm()->AddText(szFiles.Text(), true);
		szFiles.Kill();
	}
	mpRenameError = mpRenameDialog->GetForm()->AddText("", true);
	mpRenameDialog->SetOKCaption("Refactor");
	mpRenameDialog->SetApprover(this, &CIDERename::ApproveRename);
	szPrompt.Kill();

	bResult = false;
	if (mpRenameDialog->Show(480))
	{
		//The searches are remembered for the next type, or the next anything else.
		if ((mabComments[sTarget.bType] != mpCommentsBox->IsTicked()) || (mabText[sTarget.bType] != mpTextBox->IsTicked()))
		{
			mabComments[sTarget.bType] = mpCommentsBox->IsTicked();
			mabText[sTarget.bType] = mpTextBox->IsTicked();
			mpcContent->GetSettings()->WriteSettings();
		}
		if (mpFilesBox.IsNotNull() && (mpFilesBox->IsTicked() != mbFiles))
		{
			mbFiles = mpFilesBox->IsTicked();
			mpcContent->GetSettings()->WriteSettings();
		}
		szNewName.Init(mpRenameField->GetText());
		bResult = RenameClass(&sTarget, szNewName.Text(), mpFilesBox.IsNotNull() && mpFilesBox->IsTicked());
		szNewName.Kill();
	}
	mpRenameDialog->ClearApprover();
	mpRenameField = NULL;
	mpRenameError = NULL;
	mpCommentsBox = NULL;
	mpTextBox = NULL;
	mpFilesBox = NULL;
	maszClassFiles.ReInit();
	mpRenameDialog = NULL;
	sTarget.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Why psTarget can't be renamed szName, or NULL if it can: the new name
// must be a C++ identifier, not a keyword, not the old name, not a name
// the symbol's scope already has (a macro's: not another macro's), and
// for a goto label not another label of its function's.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDERename::FindNameProblem(SIDERenameTarget* psTarget, const char* szName)
{
	const char*	szProblem;
	CChars		szNewKey;
	size		uiNameStart;

	szProblem = NULL;
	if (!IsIDEName(szName))
	{
		szProblem = "Not a C++ name.";
	}
	if ((szProblem == NULL) && IsIDEKeyword(szName))
	{
		szProblem = "A C++ keyword can't be a name.";
	}
	if ((szProblem == NULL) && psTarget->szName.Equals(szName))
	{
		szProblem = "It is already called that.";
	}
	if ((szProblem == NULL) && mpcContent->GetCodeModel()->HasOtherLabel(psTarget->szKey.Text(), szName))
	{
		szProblem = "Another label of the function has that name.";
	}

	//The same key with the new name: something in the same scope already has it.
	if ((szProblem == NULL) && (psTarget->szKey.Text()[0] == '#'))
	{
		szNewKey.Init("#");
		szNewKey.Append(szName);
		if (mpcContent->GetCodeModel()->HasSymbol(szNewKey.Text()))
		{
			szProblem = "Another macro has that name.";
		}
		szNewKey.Kill();
	}
	else if ((szProblem == NULL) && (psTarget->szKey.Text()[0] != '@'))
	{
		uiNameStart = FindIDENameInKey(psTarget->szKey.Text(), psTarget->szName.Text());
		if (uiNameStart != MAX_SIZE)
		{
			szNewKey.Init();
			szNewKey.AppendSubString(psTarget->szKey.Text(), 0, uiNameStart);
			szNewKey.Append(szName);
			szNewKey.Append(&psTarget->szKey.Text()[uiNameStart + psTarget->szName.Length()]);
			if (mpcContent->GetCodeModel()->HasSymbol(szNewKey.Text()))
			{
				szProblem = "Something here already has that name.";
			}
			szNewKey.Kill();
		}
	}
	return szProblem;
}


//////////////////////////////////////////////////////////////////////////
//
// The new name must be one the target can have (FindNameProblem), and its
// files able to take it.  The dialog says why not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::ApproveRename(void)
{
	const char*				szName;
	const char*				szProblem;
	CChars					szFilesProblem;
	CArrayIDEFileRenames	asRenames;

	szName = mpRenameField->GetText();
	szProblem = FindNameProblem(&msRenameTarget, szName);

	//The type's files must be able to have the new name's stem.
	szFilesProblem.Init();
	if ((szProblem == NULL) && mpFilesBox.IsNotNull() && mpFilesBox->IsTicked())
	{
		asRenames.Init();
		if (!mpcContent->GetFileRename()->AddClassRenames(msRenameTarget.szName.Text(), szName, &maszClassFiles, &asRenames))
		{
			szProblem = "Its files need the new name to start with the same letter.";
		}
		else if (mpcContent->GetFileRename()->FindProblem(&asRenames, &szFilesProblem))
		{
			szFilesProblem.Insert(0, "Its files can't be renamed: ");
			szFilesProblem.Append('.');
			szProblem = szFilesProblem.Text();
		}
		KillIDEFileRenames(&asRenames);
	}

	mpRenameError->SetText(szProblem ? szProblem : "");
	szFilesProblem.Kill();
	return szProblem == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Rename's searches: each of the solution's files looked in for szName
// in comments and strings (bComments), and as code the index doesn't
// have or in the projects' text files (bText), the places found added
// to pasPlaces.  A name in code the index has is another symbol's, or
// already one of the places.  False, with the file in pszChanged, if a
// file's editor doesn't have the text that was searched.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::SearchRenameFiles(const char* szName, bool bComments, bool bText, bool bLayout, CArrayChars* paszFiles, CArrayIDEPlaces* pasPlaces, CChars* pszChanged)
{
	CIDECodeModel*				pModel;
	size						uiProjectFile;
	const char*					szFileName;
	ESourceFileKind				eType;
	bool						bCpp;
	CTextFile					cFile;
	const char*					szText;
	size						uiLength;
	SIDELineCounter				sLines;
	CArrayIDENameOccurrences	asFound;
	SIDENameOccurrence*			psFound;
	size						i;
	uint8						uiRole;
	size						uiFile;
	const char*					szEditorText;
	SIDEPlace*					psPlace;
	size						uiNameLength;
	bool						bResult;

	pModel = mpcContent->GetCodeModel();
	uiNameLength = strlen(szName);
	bResult = true;
	for (uiProjectFile = 0; (uiProjectFile < pModel->NumProjectFiles()) && bResult; uiProjectFile++)
	{
		szFileName = pModel->GetProjectFile(uiProjectFile);
		eType = FindSourceFileKind(szFileName);
		bCpp = eType != SFK_Other;
		if (!bCpp && !(bText && IsIDERenameTextFile(szFileName)))
		{
			continue;
		}

		cFile.Init();
		if (!mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			cFile.Kill();
			continue;
		}
		asFound.Init();
		sLines.Init(szText);
		if (bCpp)
		{
			FindIDECppOccurrences(szText, uiLength, szName, bText, bComments, &sLines, &asFound, bLayout);
		}
		else
		{
			FindIDEWords(szText, 0, uiLength, szName, uiNameLength, false, &sLines, &asFound);
		}
		cFile.Kill();

		for (i = 0; i < asFound.NumElements(); i++)
		{
			psFound = asFound.Get(i);
			//A name the index has a place of (in code, or a page's reference to code) is a place already, or another symbol's.
			if (!psFound->bComment && pModel->FindRoleAt(szFileName, psFound->iLine, psFound->iColumn, &uiRole))
			{
				continue;
			}
			uiFile = mpcContent->GetDocuments()->FindEditedFile(paszFiles, szFileName);
			szEditorText = (uiFile != MAX_SIZE) ? mpcContent->GetDocuments()->FindTab(szFileName)->GetEditor()->GetText() : NULL;
			if ((szEditorText == NULL) || (psFound->uiStart + uiNameLength > strlen(szEditorText)) || (strncmp(&szEditorText[psFound->uiStart], szName, uiNameLength) != 0))
			{
				pszChanged->Set(szFileName);
				bResult = false;
				break;
			}
			psPlace = pasPlaces->Add();
			psPlace->uiFile = uiFile;
			psPlace->uiStart = psFound->uiStart;
			psPlace->uiKind = psFound->bComment ? IRP_Comment : IRP_Text;
		}
		asFound.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The links in the workspace's documentation pages to the class page the
// website makes for the class szName (libraries/<library>/classes/
// <Class>.md, made from its description: CDocsSite::FindClassPage), the
// class's name in each added to pasPlaces.  False, with the page in
// pszChanged, if a page's editor doesn't have the text that was read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::FindClassPageLinks(const char* szName, CArrayChars* paszFiles, CArrayIDEPlaces* pasPlaces, CChars* pszChanged)
{
	CArrayChars			aszPages;
	CDocsSite			cSite;
	CTextFile			cFile;
	const char*			szText;
	const char*			szPage;
	size				uiLength;
	CMarkdownSpans		cSpans;
	SMarkdownLink*		psLink;
	CChars				szEnd;
	CChars				szPath;
	CChars				szFile;
	size				uiFile;
	size				uiStart;
	size				uiNameLength;
	size				i;
	size				j;
	bool				bResult;
	Ptr<CTextArea>		pEditor;
	SIDEPlace*			psPlace;

	if (mpcContent->GetCodeModel()->GetDocsSite()[0] == '\0')
	{
		return true;
	}
	cSite.Init();
	if (!cSite.Read(mpcContent->GetCodeModel()->GetDocsSite()))
	{
		cSite.Kill();
		return true;
	}

	aszPages.Init();
	mpcContent->GetCodeModel()->GetPageFiles(&aszPages);
	uiNameLength = strlen(szName);
	szEnd.Init("classes/");
	szEnd.Append(szName);
	szEnd.Append(".md");
	szPath.Init();
	szFile.Init();
	bResult = true;
	for (i = 0; (i < aszPages.NumElements()) && bResult; i++)
	{
		szPage = aszPages.GetText(i);
		cFile.Init();
		if (!mpcContent->GetDocuments()->GetFileText(szPage, &cFile, &szText, &uiLength))
		{
			cFile.Kill();
			continue;
		}
		cSpans.Init();
		cSpans.Scan(szText);
		cFile.Kill();
		for (j = 0; (j < cSpans.NumLinks()) && bResult; j++)
		{
			psLink = cSpans.GetLink(j);
			if (psLink->bSnippet)
			{
				continue;
			}
			CDocsSite::GetLinkPath(psLink->szTarget.Text(), &szPath);
			if (!szPath.EndsWith(szEnd.Text()) || ((szPath.Length() > szEnd.Length()) && (szPath.GetChar(szPath.Length() - szEnd.Length() - 1) != '/')))
			{
				continue;
			}
			if (!cSite.ResolveLink(szPage, psLink->szTarget.Text(), &szFile))
			{
				continue;
			}

			//The class's name is before the link's path's .md; its path starts the link's target.
			uiFile = mpcContent->GetDocuments()->FindEditedFile(paszFiles, szPage);
			bResult = uiFile != MAX_SIZE;
			if (bResult)
			{
				pEditor = mpcContent->GetDocuments()->FindTab(paszFiles->GetText(uiFile))->GetEditor();
				bResult = (size)psLink->iLine < pEditor->NumLines();
			}
			if (bResult)
			{
				uiStart = pEditor->GetLineStart((size)psLink->iLine) + (size)psLink->iColumn + szPath.Length() - 3 - uiNameLength;
				bResult = (uiStart + uiNameLength <= strlen(pEditor->GetText())) && (strncmp(&pEditor->GetText()[uiStart], szName, uiNameLength) == 0);
			}
			if (bResult)
			{
				psPlace = pasPlaces->Add();
				psPlace->uiFile = uiFile;
				psPlace->uiStart = uiStart;
				psPlace->uiKind = IRP_Link;
			}
			else
			{
				pszChanged->Set(szPage);
			}
		}
		cSpans.Kill();
	}
	szFile.Kill();
	szPath.Kill();
	szEnd.Kill();
	aszPages.Kill();
	cSite.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Changes every place psTarget's name is written to szNewName, in each
// file's editor (opening it if it isn't open), as one edit per file and
// one undo across them all (Control+Z).  With the searches remembered for its kind (see
// SetSearches) the name is changed in comments and strings, and as text
// the index doesn't have, too; bScopeComments (a finding's fix) searches
// a parameter's own function's comments whatever they say (and is
// nothing to any other symbol's).  Nothing is changed if any place no longer
// has the old name: the file was edited since it was indexed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::RenameSymbol(SIDERenameTarget* psTarget, const char* szNewName, CArrayChars* paszEdited, CChars* pszStatus, bool bScopeComments)
{
	size				uiAssembly;
	size				uiUnsure;
	CArrayChars			aszFiles;
	CArrayIDEPlaces		asPlaces;
	SIDELocation*		psLocation;
	Ptr<CTextArea>		pEditor;
	size				i;
	size				j;
	size				uiFile;
	size				uiStart;
	size				uiLength;
	size				uiTextLength;
	const char*			szText;
	bool				bChanged;
	CChars				szMessage;
	CChars				szChanged;
	size				auiPlaces[IRP_NumKinds];
	SIDEPlace*			psPlace;
	CArrayTextRange		asRanges;
	STextRange			sRange;
	bool				bFound;
	bool				bComments;
	bool				bText;
	CArrayIDELocations	asUnparsed;
	CChars				szUnparsed;
	size				uiUnparsed;
	CArrayInt			aiScopes;
	CChars				szClash;

	//Each file's editor, opened (not shown) if it isn't open.
	aszFiles.Init();
	asPlaces.Init();
	szChanged.Init();
	uiAssembly = 0;
	uiUnsure = 0;
	bChanged = true;
	for (i = 0; i < psTarget->asLocations.NumElements(); i++)
	{
		psLocation = psTarget->asLocations.Get(i);
		uiFile = mpcContent->GetDocuments()->FindEditedFile(&aszFiles, psLocation->szFileName.Text());
		if (uiFile == MAX_SIZE)
		{
			szChanged.Set(psLocation->szFileName);
			bChanged = false;
			break;
		}

		//The old name must still be there; a destructor's place may include its ~.
		pEditor = mpcContent->GetDocuments()->FindTab(aszFiles.GetText(uiFile))->GetEditor();
		if ((size)psLocation->iLine >= pEditor->NumLines())
		{
			szChanged.Set(psLocation->szFileName);
			bChanged = false;
			break;
		}
		uiStart = pEditor->GetLineStart((size)psLocation->iLine) + (size)psLocation->iColumn;
		uiLength = (size)psLocation->iLength;
		szText = pEditor->GetText();
		uiTextLength = strlen(szText);
		if ((uiStart < uiTextLength) && (szText[uiStart] == '~') && (uiLength == psTarget->szName.Length() + 1))
		{
			uiStart++;
			uiLength--;
		}
		//Its column too must be in the text (before, a closed file that shrank on the disk was read past its end).
		if ((uiLength != psTarget->szName.Length()) || (uiStart + uiLength > uiTextLength) || (strncmp(&szText[uiStart], psTarget->szName.Text(), uiLength) != 0))
		{
			szChanged.Set(psLocation->szFileName);
			bChanged = false;
			break;
		}
		psPlace = asPlaces.Add();
		psPlace->uiFile = uiFile;
		psPlace->uiStart = uiStart;
		psPlace->uiKind = IRP_Index;
	}

	//IntelliJ's searches in comments and strings, and for text occurrences.  A parameter's are its function's own, as
	//IntelliJ searches a local's use scope: its comments and strings, and no text occurrences.  A finding's fix
	//searches a parameter's function's comments whatever the settings say, and only a parameter's: a field's are the
	//whole workspace's, where the name may be another's.
	//A parameter can't take a name its function's code already has.
	bComments = (bScopeComments && IsParameterTarget(psTarget)) || mabComments[psTarget->bType];
	bText = mabText[psTarget->bType];
	aiScopes.Init();
	szClash.Init();
	if (bChanged && IsParameterTarget(psTarget))
	{
		bText = false;
		FindParameterScopes(psTarget, &aszFiles, &aiScopes);
		if (IsNameInScope(&aszFiles, &aiScopes, szNewName, &szClash))
		{
			bChanged = false;
		}
		else if (bComments)
		{
			SearchScopeComments(psTarget, &aszFiles, &aiScopes, &asPlaces);
		}
	}
	else if (bChanged && (bComments || bText))
	{
		bChanged = SearchRenameFiles(psTarget->szName.Text(), bComments, bText, psTarget->uiAssembly == IAR_Type, &aszFiles, &asPlaces, &szChanged);
	}
	if (bChanged && psTarget->bType)
	{
		bChanged = FindClassPageLinks(psTarget->szName.Text(), &aszFiles, &asPlaces, &szChanged);
	}

	if (!bChanged)
	{
		szMessage.Init("Rename stopped: ");
		if (!szClash.Empty())
		{
			szMessage.AppendList(psTarget->szName.Text(), "'s function already has ", szNewName, " (", szClash.Text(), ").", NULL);
		}
		else
		{
			szMessage.Append(szChanged);
			szMessage.Append(" has changed since it was indexed.  Save it and try again once it has been indexed.");
		}
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	else
	{
		//Its name in the code of a unit that didn't parse isn't the index's to rename: said on the status line, unless
		//the search for text occurrences has renamed it.
		asUnparsed.Init();
		szUnparsed.Init();
		uiUnparsed = bText ? 0 : FindUnparsedOccurrences(psTarget->szKey.Text(), &asUnparsed, &szUnparsed);
		KillIDELocations(&asUnparsed);

		//One edit per file, its places in order, the same place once.
		auiPlaces[IRP_Index] = 0;
		auiPlaces[IRP_Text] = 0;
		auiPlaces[IRP_Comment] = 0;
		auiPlaces[IRP_Link] = 0;
		mpcContent->GetEdit()->BeginUndoGroup();
		for (uiFile = 0; uiFile < aszFiles.NumElements(); uiFile++)
		{
			asRanges.Init();
			for (i = 0; i < asPlaces.NumElements(); i++)
			{
				psPlace = asPlaces.Get(i);
				if (psPlace->uiFile != uiFile)
				{
					continue;
				}
				bFound = false;
				for (j = 0; j < asRanges.NumElements(); j++)
				{
					if (asRanges.Get(j)->uiStart >= psPlace->uiStart)
					{
						bFound = (asRanges.Get(j)->uiStart == psPlace->uiStart);
						break;
					}
				}
				if (!bFound)
				{
					sRange.uiStart = psPlace->uiStart;
					sRange.uiEnd = psPlace->uiStart + psTarget->szName.Length();
					asRanges.InsertAt(&sRange, j);
					auiPlaces[psPlace->uiKind]++;
				}
			}
			mpcContent->GetDocuments()->FindTab(aszFiles.GetText(uiFile))->GetEditor()->ReplaceRanges(asRanges.GetData(), asRanges.NumElements(), szNewName);
			asRanges.Kill();
		}
		uiAssembly = RenameAssembly(psTarget, szNewName, &aszFiles, &uiUnsure);
		mpcContent->GetEdit()->EndUndoGroup();

		szMessage.Init("Renamed ");
		szMessage.Append(psTarget->szName);
		szMessage.Append(" to ");
		szMessage.Append(szNewName);
		szMessage.Append(": ");
		szMessage.Append((int)auiPlaces[IRP_Index]);
		szMessage.Append(auiPlaces[IRP_Index] == 1 ? " place" : " places");
		if (auiPlaces[IRP_Text] > 0)
		{
			szMessage.Append(", ");
			szMessage.Append((int)auiPlaces[IRP_Text]);
			szMessage.Append(auiPlaces[IRP_Text] == 1 ? " text occurrence" : " text occurrences");
		}
		if (auiPlaces[IRP_Comment] > 0)
		{
			szMessage.Append(", ");
			szMessage.Append((int)auiPlaces[IRP_Comment]);
			szMessage.Append(" in comments and strings");
		}
		if (auiPlaces[IRP_Link] > 0)
		{
			szMessage.Append(", ");
			AppendIDECount(&szMessage, auiPlaces[IRP_Link], " link to its class page", " links to its class page");
		}
		if (uiAssembly > 0)
		{
			szMessage.Append(", ");
			szMessage.Append((int)uiAssembly);
			szMessage.Append(" in assembly");
		}
		szMessage.Append(" in ");
		szMessage.Append((int)aszFiles.NumElements());
		szMessage.Append(aszFiles.NumElements() == 1 ? " file." : " files.");
		if (uiUnsure > 0)
		{
			szMessage.Append("  ");
			AppendIDECount(&szMessage, uiUnsure, " assembly label fits", " assembly labels fit");
			szMessage.Append(" this overload and another: left, check by hand.");
		}
		if (psTarget->uiFamily > 0)
		{
			szMessage.Append("  ");
			AppendRenamedWith(psTarget, &szMessage);
		}
		if (uiUnparsed > 0)
		{
			szMessage.Append("  ");
			AppendIDECount(&szMessage, uiUnparsed, " place", " places");
			szMessage.Append(" in ")->Append(szUnparsed)->Append(", which didn't parse, ")->Append(uiUnparsed == 1 ? "is" : "are")->Append(" left: rename there by hand.");
		}
		szUnparsed.Kill();
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}

	szChanged.Kill();
	szClash.Kill();
	aiScopes.Kill();
	asPlaces.Kill();
	for (i = 0; paszEdited && bChanged && (i < aszFiles.NumElements()); i++)
	{
		paszEdited->Add(aszFiles.GetText(i));
	}
	aszFiles.Kill();
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol renamed in the solution's hand written assembly (.asm and
// .inc items): in the labels the compiler gives it (FindIDEAssemblyEdits),
// and with the comment search in comments, each file's edits from its end
// back, in its editor (opened, not shown, if it isn't open; added to
// paszFiles).  An overloaded function's label is changed when its
// parameters fit this overload and no other (the labels that fit others
// too are counted in *puiUnsure and left).  The number of places changed
// (a name in a parameter list and its length are one).
//
// What is renamed with the symbol, its overrides and its family, is
// renamed in its own labels too (_CBar__Init with _CFoo__Init).
//
//////////////////////////////////////////////////////////////////////////
size CIDERename::RenameAssembly(SIDERenameTarget* psTarget, const char* szNewName, CArrayChars* paszFiles, size* puiUnsure)
{
	size	uiEdits;
	size	uiUnsure;
	size	i;

	uiEdits = RenameAssemblyOf(psTarget, szNewName, mabComments[psTarget->bType], paszFiles, puiUnsure);
	for (i = 0; i < psTarget->apsWith.NumElements(); i++)
	{
		//The comments have the new name already.
		uiUnsure = 0;
		uiEdits += RenameAssemblyOf(psTarget->apsWith.GetPtr(i), szNewName, false, paszFiles, &uiUnsure);
		*puiUnsure += uiUnsure;
	}
	return uiEdits;
}


//////////////////////////////////////////////////////////////////////////
//
// A rename (or a move) as labels have it, made in every .asm of the
// solutions that has one of the labels: the edits are pcFiles'.  Returns
// how many; *puiUnsure is added to for the labels that fit an overload
// of it too.
//
//////////////////////////////////////////////////////////////////////////
size CIDERename::ApplyAssemblyRename(SIDEAssemblyRename* psRename, CIDEFileEdits* pcFiles, size* puiUnsure)
{
	CIDECodeModel*			pcModel;
	CArrayIDEAssemblyEdits	asEdits;
	SIDEAssemblyEdit*		psEdit;
	CTextFile				cFile;
	const char*				szText;
	const char*				szFileName;
	size					uiLength;
	size					uiEdits;
	size					i;
	size					j;
	bool					bFound;

	pcModel = mpcContent->GetCodeModel();
	uiEdits = 0;
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFileName = pcModel->GetProjectFile(i);
		if (!IsIDEAssemblyFile(szFileName))
		{
			continue;
		}

		//Looked in as it is first, so only a file that has one of the labels is opened.
		cFile.Init();
		asEdits.Init();
		psRename->uiUnsure = 0;
		if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			FindIDEAssemblyEdits(szText, uiLength, psRename, false, &asEdits);
		}
		cFile.Kill();
		bFound = (asEdits.NumElements() > 0);
		KillIDEAssemblyEdits(&asEdits);
		szText = bFound ? pcFiles->GetText(szFileName) : NULL;
		if (!szText)
		{
			//Nothing of it to change here; what may be an overload's is still said.
			*puiUnsure += psRename->uiUnsure;
			continue;
		}
		asEdits.Init();
		psRename->uiUnsure = 0;
		FindIDEAssemblyEdits(szText, strlen(szText), psRename, false, &asEdits);
		for (j = 0; j < asEdits.NumElements(); j++)
		{
			psEdit = asEdits.Get(j);
			pcFiles->GetEdits(szFileName)->Replace(psEdit->uiStart, psEdit->uiStart + psEdit->uiLength, psEdit->szReplacement.Text());
			if (!psEdit->bLength)
			{
				uiEdits++;
			}
		}
		*puiUnsure += psRename->uiUnsure;
		KillIDEAssemblyEdits(&asEdits);
	}
	return uiEdits;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's name changed (szScopeKey its scopes' key, empty for none), in
// hand written assembly: its labels, its name in parameter lists and its
// layout constants, as Rename changes them, but as a refactoring's own
// edits.
//
//////////////////////////////////////////////////////////////////////////
size CIDERename::RenameTypeInAssembly(const char* szOldName, const char* szNewName, const char* szScopeKey, CIDEFileEdits* pcFiles)
{
	SIDEAssemblyRename	sRename;
	size				uiEdits;
	size				uiUnsure;

	uiUnsure = 0;
	sRename.Init(IAR_Type, szOldName, szNewName, szScopeKey);
	uiEdits = ApplyAssemblyRename(&sRename, pcFiles, &uiUnsure);
	sRename.Kill();
	return uiEdits;
}


//////////////////////////////////////////////////////////////////////////
//
// A member or function that goes to other scopes (a member moved to
// another class, szNewScopeKey that class's key; or made a function of no
// class, szNewScopeKey empty), in hand written assembly: the labels the
// compiler gives it, and a field's layout constants, are written with the
// scopes it goes to (SIDEAssemblyRename::SetMove).  szKey is its symbol as
// it is before it moves.  The edits are pcFiles', so they are undone with
// the move; returns how many, and in *puiUnsure the labels that fit it and
// an overload of it both, which are left.  A class, enum or namespace
// that moves has its name with its scopes changed in every label that
// names it.  With bDropInstanceArguments a
// class template's instance's arguments go from the labels too
// ("_CBox__T_i__Fill" to "_CBox__Fill"): the template is a class now.  A
// class or enum that goes to other scopes (Move to Namespace) has its name
// with its scopes changed wherever a label names it (SetTypeMove).  A
// function or variable inside extern "C" is labelled by its name alone,
// so nothing changes.
//
//////////////////////////////////////////////////////////////////////////
size CIDERename::MoveAssembly(const char* szKey, const char* szNewScopeKey, CIDEFileEdits* pcFiles, size* puiUnsure, bool bDropInstanceArguments)
{
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	SIDERenameTarget		sTarget;
	SIDEAssemblyRename		sRename;
	SIDELocation*			psLocation;
	size					uiEdits;
	size					i;
	uint8					uiKind;
	bool					bFound;

	*puiUnsure = 0;
	pcModel = mpcContent->GetCodeModel();

	//Any .asm at all?  Then how its labels name it, from where it is declared.
	bFound = false;
	for (i = 0; !bFound && (i < pcModel->NumProjectFiles()); i++)
	{
		bFound = IsIDEAssemblyFile(pcModel->GetProjectFile(i));
	}
	if (!bFound)
	{
		return 0;
	}
	asLocations.Init();
	pcModel->GetSymbolLocations(szKey, &asLocations, &uiKind);
	sTarget.Init();
	bFound = false;
	for (i = 0; !bFound && (i < asLocations.NumElements()); i++)
	{
		psLocation = asLocations.Get(i);
		bFound = (psLocation->uiRole != CPPIR_Reference) && pcModel->FindRenameTarget(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn, &sTarget);
	}
	KillIDELocations(&asLocations);
	uiEdits = 0;
	if (bFound && ((sTarget.uiAssembly == IAR_Type) || (sTarget.uiAssembly == IAR_Namespace)))
	{
		sRename.Init((EIDEAssemblyRename)sTarget.uiAssembly, sTarget.szName.Text(), sTarget.szName.Text(), "");
		sRename.SetTypeMove(sTarget.szScope.Text(), szNewScopeKey);
		uiEdits = ApplyAssemblyRename(&sRename, pcFiles, puiUnsure);
		sRename.Kill();
	}
	else if (bFound && !sTarget.bCLinkage && ((sTarget.uiAssembly == IAR_Member) || (sTarget.uiAssembly == IAR_Function) || (sTarget.uiAssembly == IAR_Field)))
	{
		sRename.Init((EIDEAssemblyRename)sTarget.uiAssembly, sTarget.szName.Text(), sTarget.szName.Text(), sTarget.szScope.Text());
		sRename.SetMove(szNewScopeKey, bDropInstanceArguments);
		if (sTarget.bOverloaded)
		{
			sRename.szKey.Set(sTarget.szKey);
			for (i = 0; i < sTarget.aszOverloads.NumElements(); i++)
			{
				sRename.aszOverloads.Add(sTarget.aszOverloads.GetText(i));
			}
		}
		uiEdits = ApplyAssemblyRename(&sRename, pcFiles, puiUnsure);
		sRename.Kill();
	}
	sTarget.Kill();
	return uiEdits;
}


//////////////////////////////////////////////////////////////////////////
//
// One symbol renamed in the assembly's labels, and with bComments its
// name in the comments (RenameAssembly).
//
//////////////////////////////////////////////////////////////////////////
size CIDERename::RenameAssemblyOf(SIDERenameTarget* psTarget, const char* szNewName, bool bComments, CArrayChars* paszFiles, size* puiUnsure)
{
	CIDECodeModel*			pcModel;
	SIDEAssemblyRename		sRename;
	EIDEAssemblyRename		eKind;
	CArrayIDEAssemblyEdits	asEdits;
	CTextFile				cFile;
	const char*				szText;
	const char*				szFileName;
	size					uiLength;
	size					uiFile;
	size					uiEdits;
	size					i;
	size					j;
	Ptr<CTextArea>			pEditor;
	STextRange				sRange;
	SIDEAssemblyEdit*		psEdit;

	eKind = (EIDEAssemblyRename)psTarget->uiAssembly;
	*puiUnsure = 0;
	if ((eKind == IAR_None) && !bComments)
	{
		return 0;
	}
	sRename.Init(eKind, psTarget->szName.Text(), szNewName, psTarget->szScope.Text());
	if (psTarget->bOverloaded)
	{
		sRename.szKey.Set(psTarget->szKey);
		for (i = 0; i < psTarget->aszOverloads.NumElements(); i++)
		{
			sRename.aszOverloads.Add(psTarget->aszOverloads.GetText(i));
		}
	}
	pcModel = mpcContent->GetCodeModel();
	uiEdits = 0;
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFileName = pcModel->GetProjectFile(i);
		if (!IsIDEAssemblyFile(szFileName))
		{
			continue;
		}

		//Looked in as it is first, so only files that have the name are opened.  The labels that fit an overload are
		//counted once, by the scan the file is changed by, or this one if it isn't (before, both counted).
		cFile.Init();
		asEdits.Init();
		sRename.uiUnsure = 0;
		if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			FindIDEAssemblyEdits(szText, uiLength, &sRename, bComments, &asEdits);
		}
		cFile.Kill();
		uiFile = (asEdits.NumElements() > 0) ? mpcContent->GetDocuments()->FindEditedFile(paszFiles, szFileName) : MAX_SIZE;
		KillIDEAssemblyEdits(&asEdits);
		if (uiFile == MAX_SIZE)
		{
			*puiUnsure += sRename.uiUnsure;
			continue;
		}
		sRename.uiUnsure = 0;

		pEditor = mpcContent->GetDocuments()->FindTab(paszFiles->GetText(uiFile))->GetEditor();
		asEdits.Init();
		FindIDEAssemblyEdits(pEditor->GetText(), pEditor->GetTextLength(), &sRename, bComments, &asEdits);
		for (j = asEdits.NumElements(); j > 0; j--)
		{
			psEdit = asEdits.Get(j - 1);
			sRange.uiStart = psEdit->uiStart;
			sRange.uiEnd = psEdit->uiStart + psEdit->uiLength;
			pEditor->ReplaceRanges(&sRange, 1, psEdit->szReplacement.Text());
			if (!psEdit->bLength)
			{
				uiEdits++;
			}
		}
		KillIDEAssemblyEdits(&asEdits);
		*puiUnsure += sRename.uiUnsure;
	}
	sRename.Kill();
	return uiEdits;
}


//////////////////////////////////////////////////////////////////////////
//
// What is renamed with psTarget because a template names them by one
// name, as the dialog and the status line say it: "CHolder::Start names
// it and CBar::Init by one name: renamed together."
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::AppendRenamedWith(SIDERenameTarget* psTarget, CChars* pszDest)
{
	pszDest->Append(psTarget->szFamilyWhere.Empty() ? "A template" : psTarget->szFamilyWhere.Text());
	pszDest->Append(" names it and ");
	pszDest->Append(psTarget->szFamily);
	pszDest->Append(" by one name: renamed together.");
}


//////////////////////////////////////////////////////////////////////////
//
// Rename, and with bFiles a type's files renamed with it (RenameFile.txt
// step 6): its files (CIDEFileRename::FindClassFiles) given the new
// name's stem by Rename File, the symbol's places, the #includes and the
// files renamed as one undo group, and every file edited saved, as
// Rename File saves them.  Nothing changes if the files can't be renamed
// (the status line says why).  False if nothing was renamed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::RenameClass(SIDERenameTarget* psTarget, const char* szNewName, bool bFiles)
{
	Ptr<CIDEFileRename>		pFileRename;
	CArrayChars				aszClassFiles;
	CArrayChars				aszEdited;
	CArrayIDEFileRenames	asRenames;
	CChars					szStatus;
	SIDEFileRename*			psRename;
	Ptr<CIDEEditorTab>		pTab;
	size					i;
	size					j;
	bool					bResult;
	bool					bRenamed;

	pFileRename = mpcContent->GetFileRename();
	aszClassFiles.Init();
	asRenames.Init();
	if (!bFiles || !pFileRename->FindClassFiles(psTarget, &aszClassFiles) || !pFileRename->AddClassRenames(psTarget->szName.Text(), szNewName, &aszClassFiles, &asRenames))
	{
		KillIDEFileRenames(&asRenames);
		aszClassFiles.Kill();
		return RenameSymbol(psTarget, szNewName);
	}
	aszClassFiles.Kill();

	szStatus.Init();
	if (pFileRename->FindProblem(&asRenames, &szStatus))
	{
		szStatus.Insert(0, "Can't rename its files: ");
		szStatus.Append('.');
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		KillIDEFileRenames(&asRenames);
		return false;
	}

	aszEdited.Init();
	mpcContent->GetEdit()->BeginUndoGroup();
	bResult = RenameSymbol(psTarget, szNewName, &aszEdited, &szStatus);
	bRenamed = bResult;
	if (bResult)
	{
		szStatus.Append("  ");
		bResult = pFileRename->RenameFiles(&asRenames, mabComments[psTarget->bType], mabText[psTarget->bType], &szStatus);
	}
	mpcContent->GetEdit()->EndUndoGroup();
	if (bRenamed && !bResult)
	{
		//Its files couldn't be renamed (RenameFiles changed nothing): the symbol's edits are undone, nothing saved
		//(before, they were saved under names the files didn't have, and the class's header was left unsaved).
		mpcContent->GetEdit()->UndoLastLogGroup();
	}

	//The symbol's edits are saved too, in the files' new names.
	for (i = 0; bResult && (i < aszEdited.NumElements()); i++)
	{
		for (j = 0; j < asRenames.NumElements(); j++)
		{
			psRename = asRenames.Get(j);
			if (StringCompare(aszEdited.GetText(i), psRename->szOldPath.Text()) == 0)
			{
				aszEdited.Get(i)->Set(psRename->szNewPath);
			}
		}
		pTab = mpcContent->GetDocuments()->FindTab(aszEdited.GetText(i));
		if (pTab.IsNotNull())
		{
			mpcContent->GetDocuments()->SaveFile(pTab);
		}
	}
	mpcContent->ShowStatus(szStatus.Text());
	szStatus.Kill();
	aszEdited.Kill();
	KillIDEFileRenames(&asRenames);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Rename's searches for every kind of symbol, as the script's
// renamesearch step sets them.  Not written to the settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::SetSearches(bool bComments, bool bText)
{
	mabComments[0] = bComments;
	mabComments[1] = bComments;
	mabText[0] = bText;
	mabText[1] = bText;
}


//////////////////////////////////////////////////////////////////////////
//
// Rename's part of how the IDE was left, in the settings' file (see
// CIDESettings): its searches, <Rename SearchInComments="false" .../>.
// One the file doesn't say stays as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::ReadSettings(CMarkupTag* pcSettings)
{
	static const char*	aszAttributes[] = { IDE_RENAME_COMMENTS_ATTRIBUTE, IDE_RENAME_TEXT_ATTRIBUTE, IDE_RENAME_TYPE_COMMENTS_ATTRIBUTE, IDE_RENAME_TYPE_TEXT_ATTRIBUTE };
	bool*				apbValues[] = { &mabComments[0], &mabText[0], &mabComments[1], &mabText[1] };
	CMarkupTag*			pcTag;
	size				i;

	pcTag = pcSettings->GetTag(IDE_RENAME_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	mbFiles = ReadIDEBoolAttribute(pcTag, IDE_RENAME_FILES_ATTRIBUTE, mbFiles);
	for (i = 0; i < 4; i++)
	{
		*apbValues[i] = ReadIDEBoolAttribute(pcTag, aszAttributes[i], *apbValues[i]);
	}
}


void CIDERename::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_RENAME_SETTINGS_TAG);
	pcWriter->Attribute(IDE_RENAME_COMMENTS_ATTRIBUTE, mabComments[0]);
	pcWriter->Attribute(IDE_RENAME_TEXT_ATTRIBUTE, mabText[0]);
	pcWriter->Attribute(IDE_RENAME_TYPE_COMMENTS_ATTRIBUTE, mabComments[1]);
	pcWriter->Attribute(IDE_RENAME_TYPE_TEXT_ATTRIBUTE, mabText[1]);
	pcWriter->Attribute(IDE_RENAME_FILES_ATTRIBUTE, mbFiles);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Where szName, a symbol's name, is in its key: after its scope's last
// "::", before its parameters.  MAX_SIZE if it isn't.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameInKey(const char* szKey, const char* szName)
{
	const char*	szParameters;
	const char*	szFound;
	const char*	szLast;
	size		uiNameLength;

	uiNameLength = strlen(szName);
	szParameters = strchr(szKey, '(');
	szLast = NULL;
	for (szFound = strstr(szKey, szName); szFound && (!szParameters || (szFound < szParameters)); szFound = strstr(szFound + 1, szName))
	{
		szLast = szFound;
	}
	if ((szLast == NULL) || ((szLast[uiNameLength] != '\0') && (szLast[uiNameLength] != '(')))
	{
		return MAX_SIZE;
	}
	return (size)(szLast - szKey);
}


//////////////////////////////////////////////////////////////////////////
//
// Rename (Shift+F6, as IntelliJ IDEA's), while what is at the caret can
// be renamed.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Refactor.Rename", "Rename...", "Shift+F6", Ptr<CImageCel>(), this, &CIDERename::QueueRename)->SetEnabledCheck(this, &CIDERename::CanRename);
}


//////////////////////////////////////////////////////////////////////////
//
// The editors' context menu's Rename, and Refactor's Rename File, Safe
// Delete, Introduce Variable, Change Signature and Extract Method (not
// done yet, so always disabled).
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::AddEditorItems(Ptr<CMenuContainer> pMenu)
{
	Ptr<CMenuContainer>	pRefactor;

	pMenu->AddItem(mpcContent->GetCommands()->Find("Refactor.ContextActions"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Refactor.Rename"));
	pRefactor = pMenu->AddSubMenu("Refactor");
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.RenameFile"));
	mpcContent->GetSafeDelete()->AddEditorItems(pRefactor);
	mpcContent->GetIntroduceVariable()->AddEditorItems(pRefactor);
	mpcContent->GetIntroduceTypedef()->AddEditorItems(pRefactor);
	mpcContent->GetInlineVariable()->AddEditorItems(pRefactor);
	mpcContent->GetChangeSignature()->AddEditorItems(pRefactor);
	mpcContent->GetDefinitions()->AddEditorItems(pRefactor);
	mpcContent->GetMoveMembers()->AddEditorItems(pRefactor);
	mpcContent->GetMoveClass()->AddEditorItems(pRefactor);
	mpcContent->GetMoveNamespace()->AddEditorItems(pRefactor);
	mpcContent->GetExtractMethod()->AddEditorItems(pRefactor);
	mpcContent->GetExtractClass()->AddEditorItems(pRefactor);
	mpcContent->GetEncapsulateField()->AddEditorItems(pRefactor);
	mpcContent->GetIncludes()->AddEditorItems(pRefactor);
	mpcContent->GetConvertMacro()->AddEditorItems(pRefactor);
	mpcContent->GetConvertPointer()->AddEditorItems(pRefactor);
	mpcContent->GetConvertEnum()->AddEditorItems(pRefactor);
	mpcContent->GetTemplateInterface()->AddEditorItems(pRefactor);
	mpcContent->GetMemberQualifier()->AddEditorItems(pRefactor);
	mpcContent->GetConvertMember()->AddEditorItems(pRefactor);
	mpcContent->GetTemplateParameter()->AddEditorItems(pRefactor);
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: Rename is for whatever can be renamed.
//
//////////////////////////////////////////////////////////////////////////
void CIDERename::AddContextActions(SIDECaretContext* psContext)
{
	if (CanRename())
	{
		psContext->Offer("Refactor.Rename");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is at the caret can be renamed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERename::CanRename(void)
{
	SIDERenameTarget	sTarget;
	bool				bRenamable;

	if (IsExplorerFocussed())
	{
		return mpcContent->GetFileRename()->CanRenameExplorerFile();
	}
	sTarget.Init();
	bRenamable = FindRenameTarget(&sTarget) && sTarget.bRenamable;
	sTarget.Kill();
	return bRenamable;
}
