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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEText.h"
#include "IDEScope.h"
#include "IDETodo.h"


#define IDE_TODO_SETTINGS_TAG		"Todo"
#define IDE_TODO_PATTERN_TAG		"Pattern"
#define IDE_TODO_FILES_PER_TICK		20		//The Project tab's search, at each tick.


//The patterns to start with, IntelliJ IDEA's, case not mattering.
static const char* gaszIDETodoPatterns[] = { "\\bTODO\\b", "\\bFIXME\\b" };


//IntelliJ IDEA's TODO colour (its Darcula scheme's), over the comment's green.
static const uint8 gauiIDETodoColour[3] = { 0xA8, 0xC0, 0x23 };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetIDETodoColour(void)
{
	return Set32BitColour(gauiIDETodoColour[0], gauiIDETodoColour[1], gauiIDETodoColour[2]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::Init(CIDEContent* pcContent)
{
	CArrayChars	aszPatterns;
	size		i;

	PreInit();
	mpcContent = pcContent;
	maszPatterns.Init();
	macRegexes.Init();
	maszProjectFiles.Init();
	muiNextFile = 0;
	mbProjectStarted = false;
	masProject.Init();
	mszShownFile.Init();
	muiShownChanges = 0;
	mbShownAny = false;
	maszShownFile.Init();
	masShown.Init();

	aszPatterns.Init();
	for (i = 0; i < sizeof(gaszIDETodoPatterns) / sizeof(gaszIDETodoPatterns[0]); i++)
	{
		aszPatterns.Add(gaszIDETodoPatterns[i]);
	}
	SetPatterns(&aszPatterns);
	aszPatterns.Kill();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpTabs);
	M_Pointer(mpProjectPane);
	M_Pointer(mpFilePane);
	M_Pointer(mpProjectTab);
	M_Pointer(mpFileTab);
	M_Pointer(mpTool);
	U_Unknown(CArrayChars, maszPatterns);
	U_Unknown(CArrayTemplate<CRegex>, macRegexes);
	U_Unknown(CArrayChars, maszProjectFiles);
	U_Size(muiNextFile);
	U_Bool(mbProjectStarted);
	U_Unknown(CArrayIDETodoItems, masProject);
	U_String(mszShownFile);
	U_Size(muiShownChanges);
	U_Bool(mbShownAny);
	U_Unknown(CArrayChars, maszShownFile);
	U_Unknown(CArrayIDETodoItems, masShown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::Free(void)
{
	if (mpProjectPane.IsNotNull())
	{
		mpProjectPane->Detach();
	}
	if (mpFilePane.IsNotNull())
	{
		mpFilePane->Detach();
	}
	masShown.Kill();
	maszShownFile.Kill();
	mszShownFile.Kill();
	masProject.Kill();
	maszProjectFiles.Kill();
	KillRegexes();
	macRegexes.Kill();
	maszPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The TODO tool window, put at psPlace: Project's and Current File's
// results panes, each with the view commands, in tabs.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::CreatePane(SDockPlace* psPlace)
{
	OMallocHeld<CIDEResultsPane>(mpProjectPane, mpcContent, this, "TODO items", false);
	mpProjectPane->AddViewCommands();
	OMallocHeld<CIDEResultsPane>(mpFilePane, mpcContent, this, "TODO items", false);
	mpFilePane->AddViewCommands();
	OMallocHeld<CTabbedContainer>(mpTabs, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpTabs->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpProjectTab = mpTabs->AddTab("Project", mpProjectPane->GetComponent());
	mpFileTab = mpTabs->AddTab("Current File", mpFilePane->GetComponent());
	mpTabs->Select(mpProjectTab);
	mpTool = mpcContent->GetDock()->AddPane(IDE_TODO_ID, "TODO", NULL, mpTabs, DPK_Tool, psPlace);
	ShowItems(mpProjectPane, &masProject, &maszProjectFiles, "Nothing has been searched yet");
}


//////////////////////////////////////////////////////////////////////////
//
// The patterns, each compiled whatever its case (one that doesn't
// compile is kept as typed but finds nothing).  The tabs are searched
// again.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::SetPatterns(CArrayChars* paszPatterns)
{
	CRegex*	pcRegex;
	size	i;

	KillRegexes();
	maszPatterns.ReInit();
	for (i = 0; i < paszPatterns->NumElements(); i++)
	{
		if (paszPatterns->Get(i)->Length() > 0)
		{
			maszPatterns.Add(paszPatterns->GetText(i));
		}
	}

	//Made all at once so none moves once made.
	macRegexes.ReInit();
	macRegexes.Resize(maszPatterns.NumElements());
	for (i = 0; i < maszPatterns.NumElements(); i++)
	{
		pcRegex = macRegexes.Get(i);
		pcRegex->Init();
		pcRegex->Compile(maszPatterns.GetText(i), false);
	}
	mbProjectStarted = false;
	mbShownAny = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::KillRegexes(void)
{
	size	i;

	for (i = 0; i < macRegexes.NumElements(); i++)
	{
		macRegexes.Get(i)->Kill();
	}
	macRegexes.ReInit();
}


CArrayChars* CIDETodo::GetPatterns(void) { return &maszPatterns; }


//////////////////////////////////////////////////////////////////////////
//
// Where the first pattern match is in the comment's part from uiStart to
// uiEnd (on one line); false if none matches there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETodo::FindInComment(const char* szText, size uiStart, size uiEnd, size* puiMatch)
{
	SRegexMatch	sMatch;
	CRegex*		pcRegex;
	bool		bFound;
	size		i;

	bFound = false;
	for (i = 0; i < macRegexes.NumElements(); i++)
	{
		pcRegex = macRegexes.Get(i);
		if (pcRegex->IsCompiled() && pcRegex->Find(szText, uiEnd, uiStart, &sMatch) && (sMatch.uiStart < uiEnd))
		{
			if (!bFound || (sMatch.uiStart < *puiMatch))
			{
				*puiMatch = sMatch.uiStart;
				bFound = true;
			}
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The end of a TODO item from uiMatch on a comment's line that ends at
// uiEnd: white space and a block comment's */ at its end left out.
//
//////////////////////////////////////////////////////////////////////////
static size TrimIDETodoEnd(const char* szText, size uiMatch, size uiEnd)
{
	while ((uiEnd > uiMatch) && ((szText[uiEnd - 1] == ' ') || (szText[uiEnd - 1] == '\t') || (szText[uiEnd - 1] == '\r')))
	{
		uiEnd--;
	}
	if ((uiEnd >= uiMatch + 2) && (szText[uiEnd - 2] == '*') && (szText[uiEnd - 1] == '/'))
	{
		uiEnd -= 2;
		while ((uiEnd > uiMatch) && ((szText[uiEnd - 1] == ' ') || (szText[uiEnd - 1] == '\t')))
		{
			uiEnd--;
		}
	}
	return uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The TODO items of a C or C++ file's text, added to pasDest in their
// order, each as in uiFile: on each line of each comment, the first
// pattern match to the comment's end on that line.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::FindTodos(const char* szText, size uiLength, size uiFile, CArrayIDETodoItems* pasDest)
{
	SIDETodoItem*	psItem;
	const char*		szNewLine;
	size			i;
	size			j;
	size			uiLineStart;  //Of line iLine.
	size			uiCounted;  //The lines are counted to here.
	size			uiPart;
	size			uiPartEnd;
	size			uiMatch;
	int32			iLine;
	int				iSkipped;

	if (macRegexes.NumElements() == 0)
	{
		return;
	}
	iLine = 0;
	uiLineStart = 0;
	uiCounted = 0;
	i = 0;
	while (i < uiLength)
	{
		j = i;
		iSkipped = SkipSourceNonCode(szText, uiLength, &j);
		if (iSkipped == SOURCE_SKIPPED_NOTHING)
		{
			i++;
			continue;
		}
		if (iSkipped == SOURCE_SKIPPED_COMMENT)
		{
			//Each of the comment's lines.
			for (uiPart = i; uiPart < j; uiPart = uiPartEnd + 1)
			{
				szNewLine = (const char*)memchr(&szText[uiPart], '\n', j - uiPart);
				uiPartEnd = szNewLine ? (size)(szNewLine - szText) : j;
				if (FindInComment(szText, uiPart, uiPartEnd, &uiMatch))
				{
					while ((szNewLine = (const char*)memchr(&szText[uiCounted], '\n', uiMatch - uiCounted)) != NULL)
					{
						uiCounted = (size)(szNewLine - szText) + 1;
						uiLineStart = uiCounted;
						iLine++;
					}
					uiCounted = uiMatch;
					psItem = pasDest->Add();
					psItem->uiFile = uiFile;
					psItem->iLine = iLine;
					psItem->iColumn = (int32)(uiMatch - uiLineStart);
					psItem->iLength = (int32)(TrimIDETodoEnd(szText, uiMatch, uiPartEnd) - uiMatch);
				}
			}
		}
		i = (j > i) ? j : i + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's comments' TODO items coloured, over the comments' colour:
// each comment span of pacHighlights is a part of a line.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::ColourTodos(Ptr<CTextArea> pTextArea, CArrayHighlights* pacHighlights)
{
	SCPPHighlight*	psHighlight;
	const char*		szText;
	const char*		szNewLine;
	size			uiStart;
	size			uiEnd;
	size			uiMatch;
	size			uiLength;
	size			i;

	if (macRegexes.NumElements() == 0)
	{
		return;
	}
	szText = pTextArea->GetText();
	uiLength = strlen(szText);
	for (i = 0; i < pacHighlights->NumElements(); i++)
	{
		psHighlight = pacHighlights->Get(i);
		if ((psHighlight->uiKind != CPPH_Comment) || (psHighlight->iLine < 0) || ((size)psHighlight->iLine >= pTextArea->NumLines()))
		{
			continue;
		}
		uiStart = pTextArea->GetLineStart((size)psHighlight->iLine) + (size)psHighlight->iColumn;
		uiEnd = uiStart + (size)psHighlight->iLength;
		if (uiEnd > uiLength)
		{
			uiEnd = uiLength;
		}
		szNewLine = (uiStart < uiEnd) ? (const char*)memchr(&szText[uiStart], '\n', uiEnd - uiStart) : NULL;
		if (szNewLine)
		{
			uiEnd = (size)(szNewLine - szText);
		}
		if ((uiStart < uiEnd) && FindInComment(szText, uiStart, uiEnd, &uiMatch))
		{
			pTextArea->AddSpan(uiMatch, TrimIDETodoEnd(szText, uiMatch, uiEnd) - uiMatch, GetIDETodoColour());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each status line tick: the Current File tab follows the active
// editor's text, and the Project tab is searched once the window is
// shown.  True while the Project tab's search goes on.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETodo::Update(void)
{
	if (mpTool.IsNull())
	{
		return false;
	}
	UpdateFile();
	if (!mbProjectStarted && mpcContent->GetSolutions()->IsSolutionOpen() && mpcContent->GetDock()->IsPaneVisible(mpTool))
	{
		StartProject();
	}
	if (mbProjectStarted && (muiNextFile < maszProjectFiles.NumElements()))
	{
		return SearchProject();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The Project tab's search started: the workspace's C and C++ files, as
// the index has them.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::StartProject(void)
{
	CIDEScope	cScope;
	CArrayChars	aszFiles;
	CArrayChars	aszDirectories;
	size		i;

	mbProjectStarted = true;
	masProject.ReInit();
	maszProjectFiles.ReInit();
	muiNextFile = 0;
	cScope.Init();
	cScope.Capture(mpcContent, IS_Solution, NULL);
	aszFiles.Init();
	aszDirectories.Init();
	cScope.ListFiles(mpcContent, &aszFiles, &aszDirectories);
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		if (FindSourceFileKind(aszFiles.GetText(i)) != SFK_Other)
		{
			maszProjectFiles.AddIfUnique(aszFiles.GetText(i));
		}
	}
	aszDirectories.Kill();
	aszFiles.Kill();
	cScope.Kill();
	if (maszProjectFiles.NumElements() == 0)
	{
		ShowItems(mpProjectPane, &masProject, &maszProjectFiles, "No C or C++ files to search");
	}
	else
	{
		ShowItems(mpProjectPane, &masProject, &maszProjectFiles, "Searching...");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next few files of the Project tab's search; the tab shown when
// the last is done.  True while there are more.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETodo::SearchProject(void)
{
	size	uiEnd;

	uiEnd = muiNextFile + IDE_TODO_FILES_PER_TICK;
	for (; (muiNextFile < uiEnd) && (muiNextFile < maszProjectFiles.NumElements()); muiNextFile++)
	{
		SearchFileText(maszProjectFiles.GetText(muiNextFile), muiNextFile, &masProject);
	}
	if (muiNextFile < maszProjectFiles.NumElements())
	{
		return true;
	}
	ShowItems(mpProjectPane, &masProject, &maszProjectFiles, "No TODO items found");
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's items, as its editor has it if it is open.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::SearchFileText(const char* szFile, size uiFile, CArrayIDETodoItems* pasDest)
{
	CTextFile	cFile;
	const char*	szText;
	size		uiLength;

	cFile.Init();
	if (mpcContent->GetDocuments()->GetFileText(szFile, &cFile, &szText, &uiLength))
	{
		FindTodos(szText, uiLength, uiFile, pasDest);
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Current File tab: the active editor's file's items, searched again
// when its text has changed.  Those of the Project tab's for the file are
// replaced by them, so it follows the edits too.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::UpdateFile(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CArrayIDETodoItems	asKept;
	SIDETodoItem*		psItem;
	const char*			szFileName;
	CChars				szNone;
	size				uiChanges;
	size				uiFile;
	size				i;
	bool				bCode;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	szFileName = pTab.IsNotNull() ? pTab->GetFileName() : "";
	uiChanges = pTab.IsNotNull() ? pTab->GetEditor()->GetChangeCount() : 0;
	if (mbShownAny && mszShownFile.Equals(szFileName) && (muiShownChanges == uiChanges))
	{
		return;
	}
	mbShownAny = true;
	mszShownFile.Set(szFileName);
	muiShownChanges = uiChanges;
	masShown.ReInit();
	maszShownFile.ReInit();
	maszShownFile.Add(szFileName);

	szNone.Init();
	bCode = pTab.IsNotNull() && (FindSourceFileKind(szFileName) != SFK_Other);
	if (pTab.IsNull())
	{
		szNone.Append("No file is open");
	}
	else
	{
		if (bCode)
		{
			FindTodos(pTab->GetEditor()->GetText(), strlen(pTab->GetEditor()->GetText()), 0, &masShown);
		}
		szNone.Append("No TODO items in ")->Append(FindPathFileName(szFileName));
	}
	ShowItems(mpFilePane, &masShown, &maszShownFile, szNone.Text());
	szNone.Kill();

	//The Project tab's items of the file are these now.
	if (!bCode || !mbProjectStarted)
	{
		return;
	}
	for (uiFile = 0; (uiFile < maszProjectFiles.NumElements()) && !maszProjectFiles.Get(uiFile)->EqualsIgnoreCase(szFileName); uiFile++)
	{
	}
	if ((uiFile == maszProjectFiles.NumElements()) || (uiFile >= muiNextFile))
	{
		return;
	}
	asKept.Init();
	for (i = 0; i < masProject.NumElements(); i++)
	{
		psItem = masProject.Get(i);
		if (psItem->uiFile < uiFile)
		{
			*asKept.Add() = *psItem;
		}
	}
	for (i = 0; i < masShown.NumElements(); i++)
	{
		psItem = asKept.Add();
		*psItem = *masShown.Get(i);
		psItem->uiFile = uiFile;
	}
	for (i = 0; i < masProject.NumElements(); i++)
	{
		psItem = masProject.Get(i);
		if (psItem->uiFile > uiFile)
		{
			*asKept.Add() = *psItem;
		}
	}
	masProject.ReInit();
	for (i = 0; i < asKept.NumElements(); i++)
	{
		*masProject.Add() = *asKept.Get(i);
	}
	asKept.Kill();
	if (muiNextFile == maszProjectFiles.NumElements())
	{
		ShowItems(mpProjectPane, &masProject, &maszProjectFiles, "No TODO items found");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pasItems shown in pPane: a group for each file, "Shapes.cpp  2 items",
// and under it a row for each, its comment's line with the item marked.
// szNone alone if there are none.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::ShowItems(Ptr<CIDEResultsPane> pPane, CArrayIDETodoItems* pasItems, CArrayChars* paszFiles, const char* szNone)
{
	CIDEFileLines	cLines;
	SIDETodoItem*	psItem;
	CChars			szDetail;
	const char*		szFile;
	int64			iSelected;
	int32			iGroup;
	size			i;
	size			j;
	size			k;

	iSelected = pPane->BeginShow(true);
	if (pasItems->NumElements() == 0)
	{
		pPane->GetTree()->AddNode(TREE_NO_NODE, szNone, NULL, 0);
		pPane->EndShow(0);
		return;
	}
	cLines.Init(&mpcContent->GetDocuments());
	for (i = 0; i < pasItems->NumElements(); i = j)
	{
		szFile = paszFiles->GetText(pasItems->Get(i)->uiFile);
		for (j = i; (j < pasItems->NumElements()) && (pasItems->Get(j)->uiFile == pasItems->Get(i)->uiFile); j++)
		{
		}
		szDetail.Init("  ");
		AppendIDECount(&szDetail, j - i, " item", " items");
		iGroup = pPane->AddFileGroup(TREE_NO_NODE, szFile, szDetail.Text());
		szDetail.Kill();
		for (k = i; k < j; k++)
		{
			psItem = pasItems->Get(k);
			pPane->AddResult(iGroup, &cLines, szFile, psItem->iLine, psItem->iColumn, psItem->iLength, NULL, (int64)k + 1);
		}
	}
	cLines.Kill();
	pPane->EndShow(iSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// Where an item (a row's data, from 1) is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETodo::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	CArrayIDETodoItems*	pasItems;
	CArrayChars*		paszFiles;
	SIDETodoItem*		psItem;

	pasItems = (pcPane == &mpFilePane) ? &masShown : &masProject;
	paszFiles = (pcPane == &mpFilePane) ? &maszShownFile : &maszProjectFiles;
	if ((iData <= 0) || ((size)iData > pasItems->NumElements()))
	{
		return false;
	}
	psItem = pasItems->Get((size)iData - 1);
	psDest->Init(paszFiles->GetText(psItem->uiFile));
	psDest->iLine = psItem->iLine;
	psDest->iColumn = psItem->iColumn;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Rerun: the Project tab is searched again (the Current File tab follows
// the editor by itself).
//
//////////////////////////////////////////////////////////////////////////
bool CIDETodo::RerunsResults(void) { return true; }
bool CIDETodo::CanRerunResults(CIDEResultsPane* pcPane) { return (pcPane == &mpProjectPane) && mpcContent->GetSolutions()->IsSolutionOpen(); }
void CIDETodo::RerunResults(CIDEResultsPane* pcPane) { StartProject(); }


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: the Project tab is searched again when there
// are solutions and the window is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::Clear(void)
{
	mbProjectStarted = false;
	masProject.ReInit();
	maszProjectFiles.ReInit();
	muiNextFile = 0;
	if (mpProjectPane.IsNotNull())
	{
		ShowItems(mpProjectPane, &masProject, &maszProjectFiles, "Nothing has been searched yet");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its part of the settings' file (see CIDESettings): the patterns and its
// panes', <Todo NavigateWithSingleClick="true" ...><Pattern
// Text="\bTODO\b"/>...</Todo>.  With no <Pattern> the patterns are left
// as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodo::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*		pcTag;
	CMarkupTag*		pcPattern;
	STagIterator	sIter;
	CArrayChars		aszPatterns;
	char*			szText;

	pcTag = pcSettings->GetTag(IDE_TODO_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	aszPatterns.Init();
	pcPattern = pcTag->GetTag(IDE_TODO_PATTERN_TAG, &sIter);
	while (pcPattern)
	{
		szText = pcPattern->GetStringAttribute("Text");
		if (szText != NULL)
		{
			aszPatterns.Add(szText);
		}
		pcPattern = pcTag->GetNextTag(&sIter);
	}
	if (aszPatterns.NumElements() > 0)
	{
		SetPatterns(&aszPatterns);
	}
	aszPatterns.Kill();
	if (mpProjectPane.IsNotNull())
	{
		mpProjectPane->ReadSettings(pcTag);
		mpProjectPane->RefreshToolbar();
		mpFilePane->ReadSettings(pcTag);
		mpFilePane->RefreshToolbar();
	}
}


void CIDETodo::WriteSettings(CXMLWriter* pcWriter)
{
	size	i;

	pcWriter->Begin(IDE_TODO_SETTINGS_TAG);
	if (mpProjectPane.IsNotNull())
	{
		GetShownPane()->WriteSettings(pcWriter);
	}
	for (i = 0; i < maszPatterns.NumElements(); i++)
	{
		pcWriter->Begin(IDE_TODO_PATTERN_TAG);
		pcWriter->Attribute("Text", maszPatterns.GetText(i));
		pcWriter->End();
	}
	pcWriter->End();
}


const char* CIDETodo::GetResultsWindowName(void) { return "todo"; }
Ptr<CIDEResultsPane> CIDETodo::GetResultsPane(void) { return GetShownPane(); }
Ptr<CIDEResultsPane> CIDETodo::GetShownPane(void) { return IsFileTabShown() ? mpFilePane : mpProjectPane; }
Ptr<CIDEResultsPane> CIDETodo::GetProjectPane(void) const { return mpProjectPane; }
Ptr<CIDEResultsPane> CIDETodo::GetFilePane(void) const { return mpFilePane; }
Ptr<CDockPane> CIDETodo::GetTool(void) const { return mpTool; }
void CIDETodo::ShowFileTab(bool bFile) { mpTabs->Select(bFile ? mpFileTab : mpProjectTab); }
bool CIDETodo::IsFileTabShown(void) { return mpTabs->GetSelected() == mpFileTab; }
Ptr<CDockPane> CIDETodo::GetSteppablePane(void) const { return mpTool; }
const char* CIDETodo::GetSteppableName(void) { return "TODO"; }
bool CIDETodo::HasSteps(void) { return mpTool.IsNotNull() && GetShownPane()->HasResults(); }
bool CIDETodo::Step(bool bNext, bool bKeepKeys) { return GetShownPane()->Step(bNext, bKeepKeys); }

