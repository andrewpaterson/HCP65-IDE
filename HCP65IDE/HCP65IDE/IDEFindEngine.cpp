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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "IDEContent.h"
#include "IDEFindEngine.h"


#define IDE_FIND_LINE_LENGTH			200		//The most of a line a result shows.
#define IDE_FIND_LINE_BEFORE			60		//Of a long line, how much is shown before the text found.


//////////////////////////////////////////////////////////////////////////
//
// Nothing looked for yet: no text, as it is, every file.
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindQuery::Init(void)
{
	szText.Init();
	bMatchCase = false;
	bWholeWords = false;
	bRegex = false;
	szFileMask.Init();
}


void SIDEFindQuery::Kill(void)
{
	szFileMask.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// psOther's, or the dialog's (its scope, directory and replacement are
// kept apart).
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindQuery::Set(SIDEFindQuery* psOther)
{
	szText.Set(psOther->szText);
	bMatchCase = psOther->bMatchCase;
	bWholeWords = psOther->bWholeWords;
	bRegex = psOther->bRegex;
	szFileMask.Set(psOther->szFileMask);
}


void SIDEFindQuery::Set(SFindInFilesQuery* psQuery)
{
	szText.Set(psQuery->szText ? psQuery->szText : "");
	bMatchCase = psQuery->bMatchCase;
	bWholeWords = psQuery->bWholeWords;
	bRegex = psQuery->bRegex;
	szFileMask.Set(psQuery->szFileMask ? psQuery->szFileMask : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The search for it: pcSearch is made (Kill it).
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindQuery::InitSearch(CTextSearch* pcSearch)
{
	pcSearch->Init(szText.Text(), bMatchCase, bWholeWords, bRegex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: mbSearch says whether mcSearch is made.
void CIDEFindEngine::Init(CIDEContent* pcContent)
{
	mpcContent = pcContent;
	mbSearch = false;
	mszMask.Init();
	mcScope.Init();
	maszFiles.Init();
	maszDirectories.Init();
	muiNextFile = 0;
	masPlaces.Init();
}


void CIDEFindEngine::Kill(void)
{
	if (mbSearch)
	{
		mcSearch.Kill();
	}
	masPlaces.Kill();
	maszDirectories.Kill();
	maszFiles.Kill();
	mcScope.Kill();
	mszMask.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What psQuery looks for, in pcScope's files (a copy is kept), or for
// a directory the directory to
// list, and nothing found yet.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindEngine::Start(SIDEFindQuery* psQuery, CIDEScope* pcScope)
{
	if (mbSearch)
	{
		mcSearch.Kill();
	}
	psQuery->InitSearch(&mcSearch);
	mbSearch = true;
	mszMask.Set(psQuery->szFileMask);
	mcScope.Copy(pcScope);
	maszFiles.ReInit();
	maszDirectories.ReInit();
	masPlaces.ReInit();
	muiNextFile = 0;
	if (!mcSearch.IsEmpty() && mcSearch.IsValid())
	{
		mcScope.ListFiles(mpcContent, &maszFiles, &maszDirectories);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A little of the search: the next file is searched or, with none left,
// the next directory's files and directories are listed.  False once
// there is nothing left to search.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindEngine::SearchSome(CFindInFilesItems* pcDest)
{
	CChars	szDirectory;

	if (muiNextFile < maszFiles.NumElements())
	{
		SearchFile(muiNextFile, pcDest);
		muiNextFile++;
	}
	else if (maszDirectories.NumElements() > 0)
	{
		szDirectory.Init(maszDirectories.Tail()->Text());
		maszDirectories.RemoveTail();
		ListDirectory(szDirectory.Text());
		szDirectory.Kill();
	}
	return (muiNextFile < maszFiles.NumElements()) || (maszDirectories.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The directory's files are added to those to search, and its
// directories to those to list, the first of them next.  Hidden ones
// (.git) aren't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindEngine::ListDirectory(const char* szDirectory)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszDirectories;
	size		i;

	cFileUtil.FindAllFiles(szDirectory, &maszFiles, false, false);
	aszDirectories.Init();
	cFileUtil.FindAllDirectories(szDirectory, &aszDirectories, false);
	for (i = aszDirectories.NumElements(); i > 0; i--)
	{
		maszDirectories.Add(aszDirectories.GetText(i - 1));
	}
	aszDirectories.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every place the text is in the file, added to the places found and,
// for the dialog, to pcDest (NULL for none) with its line.  In This Class
// only the places in the class's text are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindEngine::SearchFile(size uiFile, CFindInFilesItems* pcDest)
{
	CTextFile				cFile;
	CArrayCPPSyntaxRanges	asRanges;
	SIDEFindPlace*			psPlace;
	const char*				szText;
	const char*				szNewLine;
	const char*				szLineEnd;
	size					uiLength;
	size					uiPosition;
	size					uiLineStart;
	int32					iLine;
	bool					bClass;

	//Only the files the mask lets through.
	if (!IsIDEFileMaskMatch(mszMask.Text(), FindPathFileName(maszFiles.GetText(uiFile))))
	{
		return;
	}

	cFile.Init();
	if (!mpcContent->GetDocuments()->GetFileText(maszFiles.GetText(uiFile), &cFile, &szText, &uiLength))
	{
		cFile.Kill();
		return;
	}

	asRanges.Init();
	bClass = mcScope.GetScope() == IS_ThisClass;
	if (bClass)
	{
		mcScope.FindClassRanges(mpcContent, maszFiles.GetText(uiFile), &asRanges);
	}

	uiLineStart = 0;
	iLine = 0;
	uiPosition = mcSearch.Find(szText, uiLength, 0);
	while (uiPosition != TEXT_SEARCH_NOT_FOUND)
	{
		//The line it is on: the lines between the last one found and it are counted.
		for (;;)
		{
			szNewLine = (const char*)memchr(&szText[uiLineStart], '\n', uiPosition - uiLineStart);
			if (szNewLine == NULL)
			{
				break;
			}
			uiLineStart = (size)(szNewLine - szText) + 1;
			iLine++;
		}

		if (bClass && !IsIDEPlaceInRanges(&asRanges, iLine, (int32)(uiPosition - uiLineStart)))
		{
			uiPosition = mcSearch.Find(szText, uiLength, uiPosition + mcSearch.GetFoundLength());
			continue;
		}

		psPlace = masPlaces.Add();
		psPlace->uiFile = uiFile;
		psPlace->uiPosition = uiPosition;
		psPlace->iLine = iLine;
		psPlace->iColumn = (int32)(uiPosition - uiLineStart);
		psPlace->iLength = (int32)mcSearch.GetFoundLength();
		if (pcDest)
		{
			szLineEnd = (const char*)memchr(&szText[uiPosition], '\n', uiLength - uiPosition);
			AddItem(pcDest, uiFile, psPlace, &szText[uiLineStart], szLineEnd ? szLineEnd : &szText[uiLength], masPlaces.NumElements() - 1);
		}
		uiPosition = mcSearch.Find(szText, uiLength, uiPosition + mcSearch.GetFoundLength());
	}
	asRanges.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A result for the dialog: its line without the white space at its
// ends, its tabs as spaces, and a long line only around the text found;
// and its file's name and line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindEngine::AddItem(CFindInFilesItems* pcDest, size uiFile, SIDEFindPlace* psPlace, const char* szLine, const char* szLineEnd, size uiPlace)
{
	CChars		szShown;
	CChars		szLocation;
	const char*	szMatch;
	const char*	szStart;
	size		uiMatchStart;
	size		i;

	szMatch = szLine + psPlace->iColumn;
	szStart = szLine;
	while ((szStart < szMatch) && ((*szStart == ' ') || (*szStart == '\t')))
	{
		szStart++;
	}
	while ((szLineEnd > szMatch + psPlace->iLength) && IsLineWhitespace(szLineEnd[-1]))
	{
		szLineEnd--;
	}

	szShown.Init();
	if (((size)(szLineEnd - szStart) > IDE_FIND_LINE_LENGTH) && ((size)(szMatch - szStart) > IDE_FIND_LINE_BEFORE))
	{
		szStart = szMatch - IDE_FIND_LINE_BEFORE;
		szShown.Append("...");
	}
	uiMatchStart = szShown.Length() + (size)(szMatch - szStart);
	if ((size)(szLineEnd - szStart) > IDE_FIND_LINE_LENGTH)
	{
		szLineEnd = szStart + IDE_FIND_LINE_LENGTH;
		if (szLineEnd < szMatch + psPlace->iLength)
		{
			szLineEnd = szMatch + psPlace->iLength;
		}
	}
	szShown.AppendSubString(szStart, szLineEnd);
	for (i = 0; i < szShown.Length(); i++)
	{
		//noinspection RepeatedValueSet: what is shown as a space, which FindIDENameColumn's end of a run of tabs has nothing to do with.
		if ((szShown.Text()[i] == '\t') || (szShown.Text()[i] == '\r') || (szShown.Text()[i] == '\n'))
		{
			szShown.Text()[i] = ' ';
		}
	}

	szLocation.Init(FindPathFileName(maszFiles.GetText(uiFile)));
	szLocation.Append(' ');
	szLocation.Append(psPlace->iLine + 1);
	pcDest->Add(szShown.Text(), uiMatchStart, (size)psPlace->iLength, szLocation.Text(), uiFile, uiPlace);
	szLocation.Kill();
	szShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is wrong with what is being looked for: false if nothing is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindEngine::GetProblem(CChars* pszDest)
{
	if (!mbSearch || mcSearch.IsValid())
	{
		return false;
	}
	pszDest->Append("Not a regular expression: ");
	pszDest->Append(mcSearch.GetError());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was found, each by its index (a dialog's item's data), and the
// files they are in.
//
//////////////////////////////////////////////////////////////////////////
size CIDEFindEngine::NumPlaces(void) const { return masPlaces.NumElements(); }
SIDEFindPlace* CIDEFindEngine::GetPlace(size uiIndex) { return masPlaces.Get(uiIndex); }
const char* CIDEFindEngine::GetFileName(size uiFile) { return maszFiles.GetText(uiFile); }
CArrayChars* CIDEFindEngine::GetFiles(void) { return &maszFiles; }
CIDEScope* CIDEFindEngine::GetScope(void) { return &mcScope; }


//////////////////////////////////////////////////////////////////////////
//
// The place of a result, as a location to open: its file name is made,
// for the caller to kill, if it answers true.
//
//////////////////////////////////////////////////////////////////////////
bool GetIDEFindPlaceLocation(CArrayChars* paszFiles, SIDEFindPlace* psPlace, SIDELocation* psDest)
{
	if (psPlace->uiFile >= paszFiles->NumElements())
	{
		return false;
	}
	psDest->Init(paszFiles->GetText(psPlace->uiFile));
	psDest->iLine = psPlace->iLine;
	psDest->iColumn = psPlace->iColumn;
	psDest->iLength = psPlace->iLength;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A name against one piece of a mask: * is any characters and ? any one,
// letters whatever their case.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEMaskPieceMatch(const char* szPiece, size uiPiece, const char* szName)
{
	size	uiStar;
	size	uiStarName;
	size	i;
	size	j;

	uiStar = MAX_SIZE;
	uiStarName = 0;
	i = 0;
	j = 0;
	while (szName[j] != '\0')
	{
		if ((i < uiPiece) && ((szPiece[i] == '?') || (ToLower(szPiece[i]) == ToLower(szName[j]))))
		{
			i++;
			j++;
		}
		else if ((i < uiPiece) && (szPiece[i] == '*'))
		{
			uiStar = i;
			uiStarName = j;
			i++;
		}
		else if (uiStar != MAX_SIZE)
		{
			i = uiStar + 1;
			uiStarName++;
			j = uiStarName;
		}
		else
		{
			return false;
		}
	}
	while ((i < uiPiece) && (szPiece[i] == '*'))
	{
		i++;
	}
	return i == uiPiece;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's name is one a file mask lets through: the mask is
// names with * and ?, parted by commas or semicolons ("*.cpp, *.h"); the
// name must be one of them, unless there are none, and none of those
// with a ! before them ("*.h, !Test*").  An empty mask lets every file
// through.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEFileMaskMatch(const char* szMask, const char* szFileName)
{
	const char*	szPiece;
	const char*	szEnd;
	bool		bAny;
	bool		bMatched;
	bool		bNot;

	bAny = false;
	bMatched = false;
	for (szPiece = szMask; *szPiece != '\0'; szPiece = (*szEnd == '\0') ? szEnd : szEnd + 1)
	{
		while ((*szPiece == ' ') || (*szPiece == '\t'))
		{
			szPiece++;
		}
		for (szEnd = szPiece; (*szEnd != '\0') && (*szEnd != ',') && (*szEnd != ';'); szEnd++)
		{
		}
		bNot = (*szPiece == '!');
		if (bNot)
		{
			szPiece++;
		}
		while ((szEnd > szPiece) && ((szEnd[-1] == ' ') || (szEnd[-1] == '\t')))
		{
			szEnd--;
		}
		if (szEnd > szPiece)
		{
			if (bNot)
			{
				if (IsIDEMaskPieceMatch(szPiece, (size)(szEnd - szPiece), szFileName))
				{
					return false;
				}
			}
			else
			{
				bAny = true;
				bMatched = bMatched || IsIDEMaskPieceMatch(szPiece, (size)(szEnd - szPiece), szFileName);
			}
		}
		while ((*szEnd == ' ') || (*szEnd == '\t'))
		{
			szEnd++;
		}
	}
	return !bAny || bMatched;
}
