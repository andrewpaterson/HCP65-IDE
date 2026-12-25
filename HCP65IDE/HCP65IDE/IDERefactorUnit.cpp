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
#include "CppCompilerLib/SourceFile.h"
#include "CppCompilerLib/TranslationUnit.h"
#include "CppCompilerLib/CPPScope.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "CppCompilerLib/CPPSyntaxNamedTypeSpecifier.h"
#include "CppCompilerLib/CPPSyntaxElaboratedTypeSpecifier.h"
#include "CppCompilerLib/CPPSyntaxParameter.h"
#include "CppCompilerLib/CPPSyntaxSimpleDeclaration.h"
#include "CppCompilerLib/CPPSyntaxFunctionDefinition.h"
#include "CppCompilerLib/CPPSyntaxDeclSpecifiers.h"
#include "CppCompilerLib/CPPSyntaxDeclarator.h"
#include "CppCompilerLib/CPPSyntaxName.h"
#include "IDERename.h"
#include "CppCompilerLib/CPP65Type.h"
#include "IDEContent.h"
#include "IDERefactorUnit.h"
#include "IDEOutline.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETextEdits::Init(void)
{
	masEdits.Init();
	mbOverlap = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETextEdits::Kill(void)
{
	size	i;

	for (i = 0; i < masEdits.NumElements(); i++)
	{
		masEdits.Get(i)->szText.Kill();
	}
	masEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Kept in the order of where they start, one added later after those
// that start at the same place, but an insert before a range replaced
// that starts where it is.  One the same as an edit given (its
// range and text) is made once, and two deletions that overlap are one
// of what both delete.  One that overlaps an edit already given
// (a range inside another's, or two that cross; edits that only touch, an
// insert at another's start or end, don't) isn't kept, and the edits are
// then made nowhere (Apply): written one after the other, both would be
// garbled.
//
//////////////////////////////////////////////////////////////////////////
void CIDETextEdits::Replace(size uiStart, size uiEnd, const char* szText)
{
	SIDETextEdit	sEdit;
	SIDETextEdit*	psOther;
	size			i;

	for (i = 0; i < masEdits.NumElements(); i++)
	{
		psOther = masEdits.Get(i);
		if ((psOther->uiStart == uiStart) && (psOther->uiEnd == uiEnd) && (uiStart != uiEnd) && psOther->szText.Equals(szText))
		{
			//The same edit given again (two parts of a refactoring changing one place the same way): made once.
			return;
		}
		if ((szText[0] == '\0') && psOther->szText.Empty() && (uiStart < uiEnd) && (psOther->uiStart < psOther->uiEnd) && (uiStart < psOther->uiEnd) && (psOther->uiStart < uiEnd))
		{
			//Two deletions that overlap (neighbours each taking a line's end with them): what both delete goes.
			psOther->uiStart = (uiStart < psOther->uiStart) ? uiStart : psOther->uiStart;
			psOther->uiEnd = (uiEnd > psOther->uiEnd) ? uiEnd : psOther->uiEnd;
			return;
		}
		if ((uiStart < psOther->uiEnd) && (psOther->uiStart < uiEnd))
		{
			//Two ranges that share text.
			mbOverlap = true;
		}
		else if ((uiStart == uiEnd) && (psOther->uiStart < uiStart) && (uiStart < psOther->uiEnd))
		{
			//An insert inside a range replaced.
			mbOverlap = true;
		}
		else if ((psOther->uiStart == psOther->uiEnd) && (uiStart < psOther->uiStart) && (psOther->uiStart < uiEnd))
		{
			mbOverlap = true;
		}
	}
	if (mbOverlap)
	{
		return;
	}
	for (i = 0; (i < masEdits.NumElements()) && (masEdits.Get(i)->uiStart <= uiStart); i++)
	{
		if ((uiStart == uiEnd) && (masEdits.Get(i)->uiStart == uiStart) && (masEdits.Get(i)->uiEnd > uiStart))
		{
			//An insert at a replaced range's start goes before what replaces it.
			break;
		}
	}
	sEdit.uiStart = uiStart;
	sEdit.uiEnd = uiEnd;
	sEdit.szText.Init(szText);
	masEdits.InsertAt(&sEdit, i);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETextEdits::Insert(size uiAt, const char* szText)
{
	Replace(uiAt, uiAt, szText);
}


bool CIDETextEdits::HasOverlap(void) const { return mbOverlap; }


//////////////////////////////////////////////////////////////////////////
//
// The edits made as one edit of the editor, which one undo takes back, each
// in its own place: what is kept by its line between them (a bookmark, a
// breakpoint, a usage, a finding) moves with its text, where one
// replacement of all of it would have put it at its end.  False if there
// were none, or some overlapped (Replace): then nothing is changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDETextEdits::Apply(Ptr<CTextArea> pEditor)
{
	CArrayTextRange		asRanges;
	CArrayChars			aszTexts;
	SIDETextEdit*		psEdit;
	STextRange*			psRange;
	size				i;
	bool				bResult;

	if ((masEdits.NumElements() == 0) || mbOverlap)
	{
		return false;
	}
	asRanges.Init();
	aszTexts.Init();
	for (i = 0; i < masEdits.NumElements(); i++)
	{
		psEdit = masEdits.Get(i);
		psRange = asRanges.SafeGet(asRanges.NumElements() - 1);
		if (psRange && (psEdit->uiStart < psRange->uiEnd))
		{
			//A deletion that grew over this one (Replace).
			aszTexts.Get(aszTexts.NumElements() - 1)->Append(psEdit->szText);
			if (psEdit->uiEnd > psRange->uiEnd)
			{
				psRange->uiEnd = psEdit->uiEnd;
			}
		}
		else
		{
			psRange = asRanges.Add();
			psRange->uiStart = psEdit->uiStart;
			psRange->uiEnd = psEdit->uiEnd;
			aszTexts.Add(psEdit->szText.Text());
		}
	}
	bResult = pEditor->ReplaceRanges(asRanges.GetData(), asRanges.NumElements(), &aszTexts);
	aszTexts.Kill();
	asRanges.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A text with the edits made, added to pszDest: what a refactoring would
// leave, for checking it before the editor is changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDETextEdits::ApplyTo(const char* szText, CChars* pszDest)
{
	SIDETextEdit*	psEdit;
	size			uiAt;
	size			i;

	uiAt = 0;
	for (i = 0; i < masEdits.NumElements(); i++)
	{
		psEdit = masEdits.Get(i);
		if (psEdit->uiStart > uiAt)
		{
			pszDest->AppendSubString(szText, uiAt, psEdit->uiStart);
		}
		pszDest->Append(psEdit->szText);
		if (psEdit->uiEnd > uiAt)
		{
			uiAt = psEdit->uiEnd;
		}
	}
	pszDest->Append(&szText[uiAt]);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a position of the text as it was is once the edits are made: a
// position in what an edit replaces is the start of what replaces it.
//
//////////////////////////////////////////////////////////////////////////
size CIDETextEdits::AdjustPosition(size uiPosition)
{
	SIDETextEdit*	psEdit;
	size			uiAdjusted;
	size			i;

	uiAdjusted = uiPosition;
	for (i = 0; i < masEdits.NumElements(); i++)
	{
		psEdit = masEdits.Get(i);
		if (psEdit->uiEnd <= uiPosition)
		{
			uiAdjusted = uiAdjusted + psEdit->szText.Length() - (psEdit->uiEnd - psEdit->uiStart);
		}
		else if (psEdit->uiStart < uiPosition)
		{
			uiAdjusted = uiAdjusted - (uiPosition - psEdit->uiStart);
		}
	}
	return uiAdjusted;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileEdits::Init(CIDEContent* pcContent)
{
	mpcContent = pcContent;
	maszFiles.Init();
	mapcEdits.Init();
	maszNotes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Something an edit is made for once, however often it is asked for (a
// class's forward declaration, that two members added need): true the
// first time it is noted.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFileEdits::NoteOnce(const char* szNote)
{
	if (maszNotes.GetIndex(szNote) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	maszNotes.Add(szNote);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileEdits::Kill(void)
{
	size	i;

	for (i = 0; i < mapcEdits.NumElements(); i++)
	{
		mapcEdits.GetPtr(i)->Kill();
		free(mapcEdits.GetPtr(i));
	}
	maszNotes.Kill();
	mapcEdits.Kill();
	maszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's editor, opened (not shown) if it isn't open.  NULL if it
// can't be.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTextArea> CIDEFileEdits::GetEditor(const char* szFileName)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->OpenFileTab(szFileName, false);
	return pTab.IsNotNull() ? (Ptr<CTextArea>)pTab->GetEditor() : Ptr<CTextArea>();
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text as its editor has it, NULL if it can't be opened.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEFileEdits::GetText(const char* szFileName)
{
	Ptr<CTextArea>	pEditor;

	pEditor = GetEditor(szFileName);
	return pEditor.IsNotNull() ? pEditor->GetText() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The edits of a file, which is one of the files changed from now on.
//
//////////////////////////////////////////////////////////////////////////
CIDETextEdits* CIDEFileEdits::GetEdits(const char* szFileName)
{
	CIDETextEdits*	pcEdits;
	size			i;

	i = maszFiles.GetIndexIgnoreCase(szFileName);
	if (i != ARRAY_ELEMENT_NOT_FOUND)
	{
		return mapcEdits.GetPtr(i);
	}
	pcEdits = NewMalloc<CIDETextEdits>();
	pcEdits->Init();
	maszFiles.Add(szFileName);
	mapcEdits.Add(pcEdits);
	return pcEdits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIDEFileEdits::NumFiles(void) const
{
	return maszFiles.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The errors the checks of the files to be changed have, as they are or
// (bEdited) as they would be with the edits made, as keys
// (CIDERefactorUnit::FindErrorKeys), sorted, in paszDest.  Each file is
// checked in its unit; a header's new text is every unit's while they are
// checked, and a file's unit has its new text too if it is one of the
// files.  A file that can't be parsed is the key "(not parsed)".
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileEdits::FindErrors(bool bEdited, CArrayChars* paszDest)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszTexts;
	CArrayChars		aszFileErrors;
	CChars			szNew;
	CChars			szUnit;
	const char*		szText;
	size			uiProject;
	size			uiUnit;
	size			i;
	size			j;

	pcModel = mpcContent->GetCodeModel();
	aszTexts.Init();
	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		szNew.Init();
		szText = GetText(maszFiles.GetText(i));
		if (szText && bEdited)
		{
			mapcEdits.GetPtr(i)->ApplyTo(szText, &szNew);
		}
		else if (szText)
		{
			szNew.Append(szText);
		}
		aszTexts.Add(szNew.Text());
		szNew.Kill();
	}

	pcModel->WaitForIndexing();
	szUnit.Init();
	aszFileErrors.Init();
	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		//The headers' texts again each time: checking a header gives the code model that header's text.  Not one whose
		//text couldn't be had: it would be "" and not be set back.
		for (j = 0; bEdited && (j < maszFiles.NumElements()); j++)
		{
			if ((FindSourceFileKind(maszFiles.GetText(j)) == SFK_Header) && GetText(maszFiles.GetText(j)))
			{
				pcModel->SetHeaderText(maszFiles.GetText(j), aszTexts.GetText(j));
			}
		}
		uiUnit = MAX_SIZE;
		if (bEdited && pcModel->GetIncluder(maszFiles.GetText(i), &uiProject, &szUnit) && (StringInsensitiveCompare(szUnit.Text(), maszFiles.GetText(i)) != 0))
		{
			uiUnit = maszFiles.GetIndexIgnoreCase(szUnit.Text());
			uiUnit = (uiUnit == ARRAY_ELEMENT_NOT_FOUND) ? MAX_SIZE : uiUnit;
		}
		//Each file's errors are found into a list of their own, which a check starts empty, and added to all the files'.
		FindIDETrialErrors(pcModel, &mpcContent->GetDocuments(), maszFiles.GetText(i), bEdited ? aszTexts.GetText(i) : NULL, (uiUnit != MAX_SIZE) ? maszFiles.GetText(uiUnit) : NULL,
						   (uiUnit != MAX_SIZE) ? aszTexts.GetText(uiUnit) : NULL, &aszFileErrors);
		for (j = 0; j < aszFileErrors.NumElements(); j++)
		{
			paszDest->Add(aszFileErrors.GetText(j));
		}
	}
	aszFileErrors.Kill();
	szUnit.Kill();
	for (i = 0; bEdited && (i < maszFiles.NumElements()); i++)
	{
		szText = GetText(maszFiles.GetText(i));
		if (szText && (FindSourceFileKind(maszFiles.GetText(i)) == SFK_Header))
		{
			pcModel->SetHeaderText(maszFiles.GetText(i), szText);
		}
	}
	aszTexts.Kill();
	paszDest->QuickSort();
}


//////////////////////////////////////////////////////////////////////////
//
// The errors the files would have with the edits made that they haven't
// as they are: a refactoring that can't tell by
// itself whether what it leaves compiles does nothing if there are any.
// Compared, not counted, so a false error the edits take away doesn't
// hide a real one they bring (H3).
//
//////////////////////////////////////////////////////////////////////////
size CIDEFileEdits::CountNewErrors(void)
{
	CArrayChars	aszBefore;
	CArrayChars	aszAfter;
	size		uiNew;

	aszBefore.Init();
	FindErrors(false, &aszBefore);
	aszAfter.Init();
	FindErrors(true, &aszAfter);
	uiNew = CountIDENewErrors(&aszBefore, &aszAfter);
	aszAfter.Kill();
	aszBefore.Kill();
	return uiNew;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's edits overlapped, so none can be made.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFileEdits::HasOverlap(void)
{
	size	i;

	for (i = 0; i < mapcEdits.NumElements(); i++)
	{
		if (mapcEdits.GetPtr(i)->HasOverlap())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every file's edits made, as one undo group.  False, with nothing
// changed, if a file's edits overlapped (CIDETextEdits::Replace): the
// refactoring says it can't, rather than garble the code.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFileEdits::Apply(void)
{
	Ptr<CTextArea>	pEditor;
	size			i;

	if (HasOverlap())
	{
		return false;
	}
	mpcContent->GetEdit()->BeginUndoGroup();
	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		pEditor = GetEditor(maszFiles.GetText(i));
		if (pEditor.IsNotNull())
		{
			mapcEdits.GetPtr(i)->Apply(pEditor);
		}
	}
	mpcContent->GetEdit()->EndUndoGroup();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::Init(void)
{
	mpcModel = NULL;
	mcUnit.Init();
	mcPass.Init();
	mcHighlighter.Init();
	mpcFile = NULL;
	mszFileName.Init();
	mszErrors.Init();
	mbParsed = false;
	mbChecked = false;
	mpaszHeaderFiles = NULL;
	mpaszHeaderTexts = NULL;
	mbLazyHeaders = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The check is killed before the tree its types are of.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::Kill(void)
{
	mszErrors.Kill();
	mszFileName.Kill();
	mcHighlighter.Kill();
	mcPass.Kill();
	mcUnit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before the unit of szFileName is parsed.  False if it isn't in a project.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::BeginParse(CIDECodeModel* pcModel, const char* szFileName, size* puiProject)
{
	mpcModel = pcModel;
	mszFileName.Set(szFileName);
	*puiProject = pcModel->FindProjectOfFile(szFileName);
	if (*puiProject == WORKSPACE_NO_PROJECT)
	{
		return false;
	}

	//Nothing else is preprocessing while the files' texts are given and read.
	pcModel->WaitForIndexing();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// After the unit is parsed (bResult), with mpcFile set: checked if bCheck.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::EndParse(bool bResult, bool bCheck, CCPPTarget* pcTarget)
{
	mbParsed = bResult && (mpcFile != NULL);
	if (mbParsed && bCheck)
	{
		mcUnit.Check(&mcPass, true, pcTarget);
		mbChecked = true;
	}
	return mbParsed;
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName (a full path, one of the workspace's projects' files)
// parsed from the text pcTexts has for it: its editor's if it is open.
// A header is parsed in the unit that included it when it was indexed,
// that unit's text from pcTexts too, the header's text given to this
// parse alone.  With bCheck its expressions are
// typed, in a check that is kept.  False if it isn't in a project, its
// text can't be had, or nothing of it is in the unit (the unit no longer
// includes it).  The check is for what the file's build configuration
// compiles it for (the host's sizes unless it is an HCP65 one), or for
// pcTarget if one is given: a processor's, for the labels its functions
// have there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::Parse(CIDECodeModel* pcModel, CWorkspaceFileTexts* pcTexts, const char* szFileName, bool bCheck, CCPPTarget* pcTarget)
{
	CTextFile		cFile;
	CTextFile		cUnitFile;
	const char*		szText;
	const char*		szUnitText;
	size			uiLength;
	size			uiProject;
	size			uiUnitProject;
	CChars			szUnit;
	ESourceFileKind	eType;
	bool			bResult;

	if (!BeginParse(pcModel, szFileName, &uiProject))
	{
		return false;
	}
	cFile.Init();
	cUnitFile.Init();
	szUnit.Init();
	bResult = pcTexts->GetFileText(szFileName, &cFile, &szText, &uiLength);
	eType = FindSourceFileKind(szFileName);
	if (bResult && (eType == SFK_Header) && pcModel->GetIncluder(szFileName, &uiUnitProject, &szUnit) && (StringInsensitiveCompare(szUnit.Text(), szFileName) != 0))
	{
		//The header's text is given to this parse alone: the index and other parses keep theirs, and this can run on the
		//edits thread (code completion's checked parse), which mustn't wait for the projects' other users as setting a
		//header's text for everyone does (CWorkspaceIndex::SetHeaderText).
		UseHeaderRecords(uiUnitProject);
		bResult = pcTexts->GetFileText(szUnit.Text(), &cUnitFile, &szUnitText, &uiLength) && pcModel->ParseUnit(uiUnitProject, szUnit.Text(), szUnitText, &mcUnit, &mszErrors, szFileName, szText, mpaszHeaderFiles, mpaszHeaderTexts);
		mpcFile = bResult ? pcModel->FindFileInUnit(&mcUnit, szFileName) : NULL;
	}
	else if (bResult)
	{
		UseHeaderRecords(uiProject);
		bResult = pcModel->ParseUnit(uiProject, szFileName, szText, &mcUnit, &mszErrors, NULL, NULL, mpaszHeaderFiles, mpaszHeaderTexts);
		mpcFile = bResult ? mcUnit.mpcUnit : NULL;
	}
	szUnit.Kill();
	cUnitFile.Kill();
	cFile.Kill();

	return EndParse(bResult, bCheck, pcTarget);
}


//////////////////////////////////////////////////////////////////////////
//
// The unit szUnit parsed from the text pcTexts has for it, with
// szHeaderText the text of the header szHeader wherever the unit includes
// it, given to this parse alone: a header's change checked in a unit
// other than the one that indexed it.  With bCheck its expressions are
// typed.  False if it isn't in a project or its text can't be had.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::ParseWithHeader(CIDECodeModel* pcModel, CWorkspaceFileTexts* pcTexts, const char* szUnit, const char* szHeader, const char* szHeaderText, bool bCheck)
{
	CTextFile	cFile;
	const char*	szText;
	size		uiLength;
	size		uiProject;
	bool		bResult;

	if (!BeginParse(pcModel, szUnit, &uiProject))
	{
		return false;
	}
	cFile.Init();
	bResult = pcTexts->GetFileText(szUnit, &cFile, &szText, &uiLength) && pcModel->ParseUnit(uiProject, szUnit, szText, &mcUnit, &mszErrors, szHeader, szHeaderText, mpaszHeaderFiles, mpaszHeaderTexts);
	cFile.Kill();
	mpcFile = bResult ? mcUnit.mpcUnit : NULL;
	return EndParse(bResult, bCheck, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// More headers given texts of their own in the parses that follow (Parse
// and ParseWithHeader), one text for each file: the other headers a
// change edits, so that the unit is parsed as all of it would leave it
// (CWorkspaceIndex::ParseUnit's paszHeaderFiles).  The caller's lists,
// kept by it while the unit is; NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::SetHeaderTexts(CArrayChars* paszFiles, CArrayChars* paszTexts)
{
	mpaszHeaderFiles = paszFiles;
	mpaszHeaderTexts = paszTexts;
}


//////////////////////////////////////////////////////////////////////////
//
// With bLazyHeaders the next Parse leaves its headers' declarations
// unparsed until they are used, if the project has records of them; it
// makes none.  For a unit that is only asked about its file's expressions,
// and freed on the edits thread before a header can be edited, as code
// completion's is.  A refactoring's unit parses everything: it reads
// other headers' declarations from the tree.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::SetLazyHeaders(bool bLazyHeaders)
{
	mbLazyHeaders = bLazyHeaders;
}


//////////////////////////////////////////////////////////////////////////
//
// The unit, of the workspace's project uiProject, is about to be parsed.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::UseHeaderRecords(size uiProject)
{
	if (mbLazyHeaders)
	{
		mpcModel->UseHeaderRecords(&mcUnit, uiProject, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The errors of the unit the file was parsed in: its preprocessing's (a
// line each), its parse's and, if it was checked, its check's.  A
// refactoring that checks what it would leave compares this with what
// there was.
//
//////////////////////////////////////////////////////////////////////////
size CIDERefactorUnit::NumErrors(void)
{
	size	uiErrors;
	size	i;

	uiErrors = mcUnit.mcTree.NumErrors() + (mbChecked ? mcPass.GetErrors()->NumErrors() : 0);
	for (i = 0; i < mszErrors.Length(); i++)
	{
		if ((mszErrors.Text()[i] == '\n') || ((i + 1 == mszErrors.Length()) && (mszErrors.Text()[i] != '\n')))
		{
			uiErrors++;
		}
	}
	return uiErrors;
}


//////////////////////////////////////////////////////////////////////////
//
// An error as a key that stays the same when a refactoring moves lines:
// the name of its file (without its folder) and its message with the
// places in it taken out ("(12, 7)", and "(12)"), and the macro use it
// was made in (" (in READ_DIAL at Use.cpp (49, 11))"), so an error in a
// macro's body is the same error when Convert Macro makes the macro a
// function.
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEErrorKey(const char* szFile, const char* szMessage, CChars* pszDest)
{
	const char*	szName;
	const char*	szAt;
	const char*	szEnd;
	int			iDepth;

	szName = szFile ? FindPathFileName(szFile) : "";
	pszDest->Append(szName)->Append(": ");
	for (szAt = szMessage; *szAt; szAt++)
	{
		if (strncmp(szAt, " (in ", 5) == 0)
		{
			iDepth = 0;
			for (szEnd = szAt + 1; *szEnd; szEnd++)
			{
				iDepth += (*szEnd == '(') ? 1 : ((*szEnd == ')') ? -1 : 0);
				if (iDepth == 0)
				{
					break;
				}
			}
			if ((*szEnd == ')') && (strstr(szAt, " at ") != NULL) && (strstr(szAt, " at ") < szEnd))
			{
				szAt = szEnd;
				continue;
			}
		}
		if (*szAt == '(')
		{
			szEnd = szAt + 1;
			while ((*szEnd >= '0') && (*szEnd <= '9'))
			{
				szEnd++;
			}
			if ((szEnd > szAt + 1) && (*szEnd == ','))
			{
				szEnd++;
				while (*szEnd == ' ')
				{
					szEnd++;
				}
				while ((*szEnd >= '0') && (*szEnd <= '9'))
				{
					szEnd++;
				}
			}
			if ((szEnd > szAt + 1) && (*szEnd == ')'))
			{
				szAt = szEnd;
				continue;
			}
		}
		pszDest->Append(*szAt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The part of an error's text after its place ("Fault.cpp (3, 5): ").
//
//////////////////////////////////////////////////////////////////////////
static const char* FindIDEErrorMessage(const char* szError)
{
	const char*	szMessage;

	szMessage = strstr(szError, "): ");
	return szMessage ? szMessage + 3 : szError;
}


//////////////////////////////////////////////////////////////////////////
//
// The errors NumErrors counts, each as a key (AppendIDEErrorKey), sorted,
// for a trial check to be compared with the check as the file is: a
// refactoring is worse when its check has an error the other hasn't
// (HasIDENewErrors), not when it has more (errors one takes away hide one
// it adds).  An error in a system header isn't one: those are the front
// end's, not the code's.  A unit that wasn't parsed has the one key
// "(not parsed)".
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::FindErrorKeys(CArrayChars* paszDest)
{
	CArrayChars			aszSystem;
	CArrayChars			aszLines;
	CCPPErrors*			apcErrors[2];
	CCPPErrors*			pcErrors;
	SPreprocessedToken*	psSource;
	CSourceFile*		pcLast;
	CChars				szKey;
	const char*			szFile;
	const char*			szName;
	size				i;
	size				j;
	int32				iToken;
	bool				bSystem;

	paszDest->ReInit();
	if (!mbParsed)
	{
		paszDest->Add("(not parsed)");
		return;
	}

	//The system headers' names, for errors that have no token.
	aszSystem.Init();
	pcLast = NULL;
	for (i = 0; i < mcUnit.mcTokeniser.NumTokens(); i++)
	{
		psSource = mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get(i));
		if (psSource && psSource->pcFile && (psSource->pcFile != pcLast))
		{
			pcLast = psSource->pcFile;
			if (pcLast->IsSystemFile())
			{
				aszSystem.AddIfUnique(pcLast->ShortName());
			}
		}
	}

	aszLines.Init();
	aszLines.Split(mszErrors.Text(), '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (aszLines.Get(i)->Empty())
		{
			continue;
		}
		szKey.Init();
		szName = strstr(aszLines.GetText(i), " (");
		if (szName)
		{
			szKey.Append(aszLines.GetText(i), szName - aszLines.GetText(i));
		}
		if (aszSystem.Contains(FindPathFileName(szKey.Text())))
		{
			szKey.Kill();
			continue;
		}
		szName = FindIDEErrorMessage(aszLines.GetText(i));
		szFile = szKey.Empty() ? NULL : szKey.Text();
		paszDest->Add()->Init();
		AppendIDEErrorKey(szFile, szName, paszDest->Tail());
		szKey.Kill();
	}
	aszLines.Kill();

	apcErrors[0] = mcUnit.mcTree.GetErrors();
	apcErrors[1] = mbChecked ? mcPass.GetErrors() : NULL;
	for (j = 0; j < 2; j++)
	{
		pcErrors = apcErrors[j];
		for (i = 0; pcErrors && (i < pcErrors->NumErrors()); i++)
		{
			iToken = pcErrors->GetToken(i);
			psSource = ((iToken >= 0) && ((size)iToken < mcUnit.mcTokeniser.NumTokens())) ? mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get(iToken)) : NULL;
			szFile = pcErrors->GetFile(i);
			if (psSource && psSource->pcFile)
			{
				bSystem = psSource->pcFile->IsSystemFile();
			}
			else
			{
				bSystem = szFile && aszSystem.Contains(FindPathFileName(szFile));
			}
			if (!bSystem)
			{
				AppendIDEErrorKey(szFile, FindIDEErrorMessage(pcErrors->Get(i)), paszDest->Add());
			}
		}
	}
	aszSystem.Kill();
	paszDest->QuickSort();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of paszAfter's errors (a trial check's FindErrorKeys)
// paszBefore (the check as the files are) hasn't: each key counted as
// many times more as it is there.  Both are sorted.
//
//////////////////////////////////////////////////////////////////////////
size CountIDENewErrors(CArrayChars* paszBefore, CArrayChars* paszAfter)
{
	size	i;
	size	j;
	size	uiNew;
	int		iCompare;

	j = 0;
	uiNew = 0;
	for (i = 0; i < paszAfter->NumElements(); i++)
	{
		iCompare = -1;
		while (j < paszBefore->NumElements())
		{
			iCompare = StringCompare(paszBefore->GetText(j), paszAfter->GetText(i));
			if (iCompare >= 0)
			{
				break;
			}
			j++;
		}
		if ((j == paszBefore->NumElements()) || (iCompare != 0))
		{
			uiNew++;
		}
		else
		{
			j++;
		}
	}
	return uiNew;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether paszAfter has an error more times than paszBefore has it.
//
//////////////////////////////////////////////////////////////////////////
bool HasIDENewErrors(CArrayChars* paszBefore, CArrayChars* paszAfter)
{
	return CountIDENewErrors(paszBefore, paszAfter) > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The token written at a place in the file: the one the place is in, or
// that ends there if none starts there (a caret after a name is on it).
// -1 if there is none: the place is in a comment, in white space, in code
// the configuration leaves out, or in what a macro's use was replaced by.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDERefactorUnit::FindTokenAt(int iLine, int iColumn)
{
	size				i;
	SPreprocessedToken*	psSource;
	int32				iEnding;

	iEnding = -1;
	for (i = 0; mbParsed && (i < mcUnit.mcTokeniser.NumTokens()); i++)
	{
		psSource = mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get(i));
		if ((psSource->pcFile != mpcFile) || (psSource->iExpansion != -1) || (psSource->iLine != iLine))
		{
			continue;
		}
		if ((iColumn >= psSource->iColumn) && (iColumn < psSource->iColumn + (int32)psSource->uiLength))
		{
			return (int32)i;
		}
		if (iColumn == psSource->iColumn + (int32)psSource->uiLength)
		{
			iEnding = (int32)i;
		}
	}
	return iEnding;
}


//Finds the innermost node that has a run of tokens (CIDERefactorUnit::FindNodeOfTokens).
class CIDERefactorNodeFinder : public CCPPSyntaxChildVisitor
{
public:
	int32		miFirstToken;
	int32		miLastToken;
	CCPPSyntax*	mpcFound;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if ((pcChild->miFirstToken >= 0) && (pcChild->miFirstToken <= miFirstToken) && (pcChild->miLastToken >= miLastToken))
		{
			mpcFound = pcChild;
			pcChild->VisitFields(this);
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The innermost node of the tree that all of the tokens from iFirstToken
// to iLastToken are in, NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CIDERefactorUnit::FindNodeOfTokens(int32 iFirstToken, int32 iLastToken)
{
	CIDERefactorNodeFinder	cFinder;

	if (!mbParsed || (iFirstToken < 0) || (iLastToken < iFirstToken) || !mcUnit.mcTree.GetRoot())
	{
		return NULL;
	}
	cFinder.miFirstToken = iFirstToken;
	cFinder.miLastToken = iLastToken;
	cFinder.mpcFound = NULL;
	mcUnit.mcTree.GetRoot()->VisitFields(&cFinder);
	return cFinder.mpcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost node the token at a place is in (FindTokenAt).
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CIDERefactorUnit::FindNodeAt(int iLine, int iColumn)
{
	int32	iToken;

	iToken = FindTokenAt(iLine, iColumn);
	return FindNodeOfTokens(iToken, iToken);
}


//////////////////////////////////////////////////////////////////////////
//
// pcNode, or the nearest node it is in, of eKind; NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CIDERefactorUnit::FindAncestor(CCPPSyntax* pcNode, ECPPSyntax eKind)
{
	while (pcNode && (pcNode->GetKind() != eKind))
	{
		pcNode = pcNode->mpcParent;
	}
	return pcNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The declarator pcNode is in (or is), the outermost of those nested in
// each other ("(*p)[3]" is one in another): the one whose parent is its
// init declarator or its declaration.  NULL if pcNode is NULL or in none.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxDeclarator* CIDERefactorUnit::FindOutermostDeclarator(CCPPSyntax* pcNode)
{
	CCPPSyntaxDeclarator*	pcDeclarator;

	pcDeclarator = (CCPPSyntaxDeclarator*)FindAncestor(pcNode, CPPS_Declarator);
	while (pcDeclarator && pcDeclarator->mpcParent && (pcDeclarator->mpcParent->GetKind() == CPPS_Declarator))
	{
		pcDeclarator = (CCPPSyntaxDeclarator*)pcDeclarator->mpcParent;
	}
	return pcDeclarator;
}


//////////////////////////////////////////////////////////////////////////
//
// What declares pcDeclarator (an outermost one, FindOutermostDeclarator):
// its parent, or its init declarator's parent if it has an init declarator
// (given to ppcInit, NULL if it has none) - a simple declaration, a member
// declaration, a function definition, a parameter and so on.  NULL if
// pcDeclarator is NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CIDERefactorUnit::FindDeclarationOf(CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntaxInitDeclarator** ppcInit)
{
	CCPPSyntax*					pcParent;
	CCPPSyntaxInitDeclarator*	pcInit;

	pcParent = pcDeclarator ? pcDeclarator->mpcParent : NULL;
	pcInit = (pcParent && (pcParent->GetKind() == CPPS_InitDeclarator)) ? (CCPPSyntaxInitDeclarator*)pcParent : NULL;
	if (ppcInit)
	{
		*ppcInit = pcInit;
	}
	return pcInit ? pcInit->mpcParent : pcParent;
}


//////////////////////////////////////////////////////////////////////////
//
// What a node, or a run of tokens, was written from in the file: false
// if its first or last token isn't written there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::GetRange(CCPPSyntax* pcNode, SCPPSyntaxRange* psDest)
{
	return mbParsed && pcNode && mcHighlighter.GetSyntaxRange(mpcFile, &mcUnit.mcTokeniser, pcNode, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a call's argument, an initialiser's element or a declaration's
// parameter is written.  One a macro makes its first or last token of
// (NULL, MAX(a, b), "int* p = NULL") has no range of its own: it is then
// what is written between the ( or , before it and the , or ) after it
// (GetEnclosedRange: without it such a call wasn't read as a call, and
// such a parameter refused the change).  False if those aren't written
// in the file either: a macro makes the list.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::GetArgumentRange(CCPPSyntax* pcArgument, SCPPSyntaxRange* psDest)
{
	int32	iBefore;
	int32	iAfter;

	if (GetRange(pcArgument, psDest))
	{
		return true;
	}
	if (!pcArgument)
	{
		return false;
	}
	iBefore = pcArgument->miFirstToken - 1;
	iAfter = pcArgument->miLastToken + 1;
	return (IsToken(iBefore, "(") || IsToken(iBefore, ",") || IsToken(iBefore, "{")) && (IsToken(iAfter, ")") || IsToken(iAfter, ",") || IsToken(iAfter, "}")) && GetEnclosedRange(pcArgument, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// What is written in the file between the token before a node and the
// token after it, without the white space at its ends: where the node is
// written when a macro makes its first or last token, and so it has no
// range of its own ("return NULL;": NULL).  False if those two tokens
// aren't written in the file, or nothing is between them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::GetEnclosedRange(CCPPSyntax* pcNode, SCPPSyntaxRange* psDest)
{
	SCPPSyntaxRange	sBefore;
	SCPPSyntaxRange	sAfter;
	const char*		szText;
	size			uiStart;
	size			uiEnd;

	szText = (mbParsed && mpcFile) ? mpcFile->GetContents() : NULL;
	if (!szText || !pcNode || (pcNode->miFirstToken < 1) || !GetTokensRange(pcNode->miFirstToken - 1, pcNode->miFirstToken - 1, &sBefore) ||
		!GetTokensRange(pcNode->miLastToken + 1, pcNode->miLastToken + 1, &sAfter))
	{
		return false;
	}
	uiStart = FindIDETextOffset(szText, sBefore.iEndLine, sBefore.iEndColumn);
	uiEnd = FindIDETextOffset(szText, sAfter.iLine, sAfter.iColumn);
	while ((uiStart < uiEnd) && IsWhitespace(szText[uiStart]))
	{
		uiStart++;
	}
	while ((uiEnd > uiStart) && IsWhitespace(szText[uiEnd - 1]))
	{
		uiEnd--;
	}
	if (uiStart == uiEnd)
	{
		return false;
	}
	FindIDELineColumn(szText, uiStart, &psDest->iLine, &psDest->iColumn);
	FindIDELineColumn(szText, uiEnd, &psDest->iEndLine, &psDest->iEndColumn);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::GetTokensRange(int32 iFirstToken, int32 iLastToken, SCPPSyntaxRange* psDest)
{
	return mbParsed && mcHighlighter.GetTokensRange(mpcFile, &mcUnit.mcTokeniser, iFirstToken, iLastToken, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the tokens from iFirstToken to iLastToken start and end in
// szText, the unit's file's text.  False if they aren't the unit's
// (Convert Member and Convert Pointer each had a copy of it).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::GetTokensOffsets(const char* szText, int32 iFirstToken, int32 iLastToken, size* puiStart, size* puiEnd)
{
	SCPPSyntaxRange	sRange;

	if (!GetTokensRange(iFirstToken, iLastToken, &sRange))
	{
		return false;
	}
	FindIDERangeOffsets(szText, &sRange, puiStart, puiEnd);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether token iToken is szText (a punctuator or a keyword, say).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::IsToken(int32 iToken, const char* szText)
{
	SPreprocessedToken*	psSource;
	size				uiLength;

	if (!mbParsed || (iToken < 0) || ((size)iToken >= mcUnit.mcTokeniser.NumTokens()))
	{
		return false;
	}
	psSource = mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get((size)iToken));
	uiLength = strlen(szText);
	return (psSource->uiLength == uiLength) && (memcmp(psSource->szText, szText, uiLength) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token is from a range of the file: written there (a macro's
// argument is, wherever the macro's body put it), or made by a macro
// whose name is written there.  Where that is in *piLine and *piColumn,
// and the macro's use in *piBy (-1 if the token is written there itself).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::IsTokenFrom(int32 iToken, int iLine, int iColumn, int iEndLine, int iEndColumn, int32* piLine, int32* piColumn, int32* piBy)
{
	CPreprocessedTokens*	pcTokens;
	SMacroExpansion*		psExpansion;
	SPreprocessedToken*		psSource;
	int32					iExpansion;

	psSource = mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get((size)iToken));
	if (psSource->iExpansion == -1)
	{
		*piLine = psSource->iLine;
		*piColumn = psSource->iColumn;
		*piBy = -1;
		return (psSource->pcFile == mpcFile) && !ComesBeforeIDEPlace(psSource->iLine, psSource->iColumn, iLine, iColumn) &&
			   (ComesBeforeIDEPlace(psSource->iLine, psSource->iColumn, iEndLine, iEndColumn));
	}
	pcTokens = mcUnit.mpcUnit->GetTokens();
	for (iExpansion = psSource->iExpansion; iExpansion != -1; iExpansion = psExpansion->iParent)
	{
		psExpansion = pcTokens->GetExpansion((size)iExpansion);
		if ((psExpansion->pcFile == mpcFile) && !ComesBeforeIDEPlace(psExpansion->iLine, psExpansion->iColumn, iLine, iColumn) &&
			(ComesBeforeIDEPlace(psExpansion->iLine, psExpansion->iColumn, iEndLine, iEndColumn)))
		{
			*piLine = psExpansion->iLine;
			*piColumn = psExpansion->iColumn;
			*piBy = iExpansion;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens a macro's use is in the unit: the use written in a range of
// the file (from its name to the end of its arguments), every token it
// was replaced by, its arguments' among them.  The first run of them: a
// use that is another macro's argument is there as often as that macro's
// body has the argument.  False if no macro is used there or it made
// nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::FindExpansionTokens(int iLine, int iColumn, int iEndLine, int iEndColumn, int32* piFirstToken, int32* piLastToken)
{
	CPreprocessedTokens*	pcTokens;
	SMacroExpansion*		psExpansion;
	size					i;
	int32					iAtLine;
	int32					iAtColumn;
	int32					iBy;
	bool					bFound;

	*piFirstToken = -1;
	*piLastToken = -1;
	if (!mbParsed)
	{
		return false;
	}
	pcTokens = mcUnit.mpcUnit->GetTokens();
	bFound = false;
	for (i = 0; (i < pcTokens->NumExpansions()) && !bFound; i++)
	{
		psExpansion = pcTokens->GetExpansion(i);
		bFound = (psExpansion->pcFile == mpcFile) && (psExpansion->iLine == iLine) && (psExpansion->iColumn == iColumn);
	}
	for (i = 0; bFound && (i < mcUnit.mcTokeniser.NumTokens()); i++)
	{
		if (IsTokenFrom((int32)i, iLine, iColumn, iEndLine, iEndColumn, &iAtLine, &iAtColumn, &iBy))
		{
			if (*piFirstToken < 0)
			{
				*piFirstToken = (int32)i;
			}
			*piLastToken = (int32)i;
		}
		else if (*piFirstToken >= 0)
		{
			break;
		}
	}
	return *piFirstToken >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens, from iFrom to iTo, that are from a range of the file
// (IsTokenFrom): an argument of a macro's use, the first of the uiCopies
// times the macro's body has it.  False if there are none, or they aren't
// one run.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::FindSpelledTokens(int iLine, int iColumn, int iEndLine, int iEndColumn, int32 iFrom, int32 iTo, size uiCopies, int32* piFirstToken, int32* piLastToken)
{
	size	uiTokens;
	size	uiTaken;
	int32	i;
	int32	iAtLine;
	int32	iAtColumn;
	int32	iBy;

	*piFirstToken = -1;
	*piLastToken = -1;
	uiTokens = 0;
	for (i = iFrom; mbParsed && (i <= iTo) && ((size)i < mcUnit.mcTokeniser.NumTokens()); i++)
	{
		uiTokens += IsTokenFrom(i, iLine, iColumn, iEndLine, iEndColumn, &iAtLine, &iAtColumn, &iBy) ? 1 : 0;
	}
	if ((uiTokens == 0) || (uiCopies == 0) || ((uiTokens % uiCopies) != 0))
	{
		return false;
	}
	uiTaken = 0;
	for (i = iFrom; (i <= iTo) && (uiTaken < uiTokens / uiCopies); i++)
	{
		if (IsTokenFrom(i, iLine, iColumn, iEndLine, iEndColumn, &iAtLine, &iAtColumn, &iBy))
		{
			if (*piFirstToken < 0)
			{
				*piFirstToken = i;
			}
			*piLastToken = i;
			uiTaken++;
		}
		else if (*piFirstToken >= 0)
		{
			//Something else is in among them.
			*piFirstToken = -1;
			*piLastToken = -1;
			return false;
		}
	}
	return *piFirstToken >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What an expression's type is of, appended as the index keys it: the
// class or enum a reference, a pointer or an array of it is to, however
// many levels of pointer and array (*piLevels, if asked for).  The file
// must have been checked.  False if the expression has no type, or one
// with no name of its own (an int).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::AppendTypeKey(CCPPSyntax* pcExpression, CChars* pszDest, int32* piLevels)
{
	SCPP65Type*	psType;
	CChars		szKey;
	int32		iLevels;
	bool		bResult;

	iLevels = 0;
	psType = mbChecked ? mcPass.GetType(pcExpression) : NULL;
	while (psType && (psType->IsReference() || psType->IsPointer() || psType->IsArray()) && psType->psBase)
	{
		iLevels += psType->IsReference() ? 0 : 1;
		psType = psType->psBase;
	}
	szKey.Init();
	bResult = psType && (psType->IsClass() || (psType->pcEnum != NULL)) && mcPass.AppendType(psType->Unqualified(), &szKey);
	if (bResult)
	{
		szKey.StripWhitespace();
		pszDest->Append(szKey);
		if (piLevels)
		{
			*piLevels = iLevels;
		}
	}
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDETrialTexts::GetFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength)
{
	if (mszText && (StringInsensitiveCompare(szFileName, mszFileName) == 0))
	{
		*pszText = mszText;
		*puiLength = strlen(mszText);
		return true;
	}
	if (mszUnitText && mszUnit && (StringInsensitiveCompare(szFileName, mszUnit) == 0))
	{
		*pszText = mszUnitText;
		*puiLength = strlen(mszUnitText);
		return true;
	}
	return mpcTexts->GetFileText(szFileName, pcFile, pszText, puiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A line of code (szCode, without its line end) given before the token at
// uiToken: a statement, or a body's } (bIn: the line is a level further
// in than the token's).  Where code shares the token's line (a one-line
// body, { miA = 0; }), the line is broken before the token and the token
// goes on to a line of its own; it isn't put before all of the line.
//
//////////////////////////////////////////////////////////////////////////
void InsertIDELineBefore(CIDETextEdits* pcEdits, const char* szText, size uiToken, const char* szCode, bool bIn)
{
	CChars	szPrefix;
	CChars	szIndent;
	CChars	szLine;
	size	uiAt;

	szPrefix.Init();
	szIndent.Init();
	uiAt = FindIDELineBefore(szText, uiToken, &szPrefix, &szIndent);
	szLine.Init();
	if (szPrefix.Empty())
	{
		szLine.AppendSubString(szText, uiAt, SkipSourceBlanks(szText, uiAt));
		szLine.Append(bIn ? "\t" : "")->Append(szCode)->Append('\n');
	}
	else
	{
		//The blanks before the token go with the break.
		szLine.Append('\n')->Append(szIndent)->Append('\t')->Append(szCode)->Append('\n');
		szLine.Append(szIndent)->Append(bIn ? "" : "\t");
		pcEdits->Replace(SkipIDEBlanksBack(szText, uiAt), uiAt, szLine.Text());
		szLine.Kill();
		szIndent.Kill();
		szPrefix.Kill();
		return;
	}
	pcEdits->Insert(uiAt, szLine.Text());
	szLine.Kill();
	szIndent.Kill();
	szPrefix.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The errors a file's check has (its preprocessing's and its parse's
// too), with szText as its text (as it is, if NULL) and szUnitText as the
// text of szUnit, the unit it is parsed in, as keys
// (CIDERefactorUnit::FindErrorKeys) in paszDest.  False if it can't be
// parsed.  A header checked with a text is left with that text in the
// code model: the caller gives it back its own
// (CWorkspaceIndex::SetHeaderText).  paszHeaderFiles and paszHeaderTexts
// are other headers and the texts they have in this check
// (CIDERefactorUnit::SetHeaderTexts).
//
//////////////////////////////////////////////////////////////////////////
bool FindIDETrialErrors(CIDECodeModel* pcModel, CWorkspaceFileTexts* pcTexts, const char* szFileName, char* szText, const char* szUnit, char* szUnitText, CArrayChars* paszDest, CArrayChars* paszHeaderFiles, CArrayChars* paszHeaderTexts)
{
	CIDETrialTexts		cTexts;
	CIDERefactorUnit	cUnit;
	bool				bParsed;

	cTexts.mpcTexts = pcTexts;
	cTexts.mszFileName = szFileName;
	cTexts.mszText = szText;
	cTexts.mszUnit = szUnit;
	cTexts.mszUnitText = szUnitText;
	cUnit.Init();
	cUnit.SetHeaderTexts(paszHeaderFiles, paszHeaderTexts);
	bParsed = cUnit.Parse(pcModel, &cTexts, szFileName, true);
	cUnit.FindErrorKeys(paszDest);
	cUnit.Kill();
	return bParsed;
}


//////////////////////////////////////////////////////////////////////////
//
// The errors the unit szUnit's check has, with szUnitText as its text (as
// it is, if NULL) and szHeaderText as the header szHeader's wherever it
// includes it (CIDERefactorUnit::ParseWithHeader), as keys in paszDest.
// paszHeaderFiles and paszHeaderTexts are other headers and the texts
// they have in this check.  False if it can't be parsed.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDEUnitTrialErrors(CIDECodeModel* pcModel, CWorkspaceFileTexts* pcTexts, const char* szUnit, char* szUnitText, const char* szHeader, const char* szHeaderText, CArrayChars* paszDest, CArrayChars* paszHeaderFiles, CArrayChars* paszHeaderTexts)
{
	CIDETrialTexts		cTexts;
	CIDERefactorUnit	cUnit;
	bool				bParsed;

	cTexts.mpcTexts = pcTexts;
	cTexts.mszFileName = szUnit;
	cTexts.mszText = szUnitText;
	cTexts.mszUnit = NULL;
	cTexts.mszUnitText = NULL;
	cUnit.Init();
	cUnit.SetHeaderTexts(paszHeaderFiles, paszHeaderTexts);
	bParsed = cUnit.ParseWithHeader(pcModel, &cTexts, szUnit, szHeader, szHeaderText, true);
	cUnit.FindErrorKeys(paszDest);
	cUnit.Kill();
	return bParsed;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens written in a range of the file (a selection): the first
// that starts in it and the last that ends in it.  False if there are
// none, or one of them is only partly in it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::FindTokensIn(int iLine, int iColumn, int iEndLine, int iEndColumn, int32* piFirstToken, int32* piLastToken)
{
	size				i;
	SPreprocessedToken*	psSource;
	int32				iTokenEnd;
	bool				bStartsIn;
	bool				bEndsIn;
	bool				bStartsBeforeEnd;
	bool				bEndsAfterStart;

	*piFirstToken = -1;
	*piLastToken = -1;
	for (i = 0; mbParsed && (i < mcUnit.mcTokeniser.NumTokens()); i++)
	{
		psSource = mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get(i));
		if ((psSource->pcFile != mpcFile) || (psSource->iExpansion != -1))
		{
			continue;
		}
		iTokenEnd = psSource->iColumn + (int32)psSource->uiLength;
		bStartsIn = !ComesBeforeIDEPlace(psSource->iLine, psSource->iColumn, iLine, iColumn) &&
					(ComesBeforeIDEPlace(psSource->iLine, psSource->iColumn, iEndLine, iEndColumn));
		bEndsIn = ComesBeforeIDEPlace(iLine, iColumn, psSource->iLine, iTokenEnd) &&
				  (!ComesBeforeIDEPlace(iEndLine, iEndColumn, psSource->iLine, iTokenEnd));
		bStartsBeforeEnd = ComesBeforeIDEPlace(psSource->iLine, psSource->iColumn, iEndLine, iEndColumn);
		bEndsAfterStart = ComesBeforeIDEPlace(iLine, iColumn, psSource->iLine, iTokenEnd);
		if (bStartsBeforeEnd && bEndsAfterStart && (!bStartsIn || !bEndsIn))
		{
			//Cut by an end of the range.
			return false;
		}
		if (bStartsIn && bEndsIn)
		{
			if (*piFirstToken < 0)
			{
				*piFirstToken = (int32)i;
			}
			*piLastToken = (int32)i;
		}
	}
	return *piFirstToken >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a node is an expression that has a value of its own: not a
// list of initialisers.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::IsExpression(CCPPSyntax* pcNode)
{
	ECPPSyntax	eKind;

	eKind = pcNode->GetKind();
	return (eKind >= CPPS_LiteralExpression) && (eKind <= CPPS_NoexceptExpression) && (eKind != CPPS_InitializerList) && (eKind != CPPS_ParenthesisedInitializer);
}


//////////////////////////////////////////////////////////////////////////
//
// A run of tokens' text as it would be written on one line: a space
// between two tokens where leaving it out would join them (two words),
// and after a comma.  For comparing what is written in two places, and
// for writing a type that was written elsewhere.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnit::AppendTokens(int32 iFirstToken, int32 iLastToken, CChars* pszDest)
{
	if (mbParsed)
	{
		AppendIDETokens(&mcUnit.mcTokeniser, iFirstToken, iLastToken, pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A type as a declaration wrote it (Refactorings.txt, F2), for a new
// variable that is to hold a value of it: the specifiers ("const char",
// "uint32", "CArray<CFoo>") without those that aren't of the type
// (static, extern, typedef and the like), then the declarator's pointers
// ("*", "* const*").  A reference is what it refers to.  Without a
// pointer, const and volatile are left out: the new variable is assigned
// to.  False if it can't be written that way: it is an array or a
// function, or one of its names is a template's parameter or is declared
// in a class (it may not mean the same where it is to be written).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::AppendDeclaredTypeOf(CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CChars* pszDest)
{
	CCPPSyntax*				pcPrefix;
	SPreprocessedToken*		psSource;
	SCPPTokenSymbol*		psSymbol;
	CChars					szPointers;
	CChars					szSpecifiers;
	int32					i;
	size					j;
	bool					bLeftOut;
	bool					bPointer;

	if (!pcSpecifiers || (pcSpecifiers->miFirstToken < 0))
	{
		return false;
	}

	//The declarator: only pointers, and a reference, before its name; nothing after it but a function's parameters.
	szPointers.Init();
	bPointer = false;
	for (j = 0; pcDeclarator && (j < pcDeclarator->macpPrefix.NumElements()); j++)
	{
		pcPrefix = pcDeclarator->macpPrefix.GetPtr(j);
		if (pcPrefix->GetKind() != CPPS_PointerOperator)
		{
			continue;
		}
		if (IsToken(pcPrefix->miFirstToken, "&") || IsToken(pcPrefix->miFirstToken, "&&"))
		{
			continue;
		}
		bPointer = true;
		AppendTokens(pcPrefix->miFirstToken, pcPrefix->miLastToken, &szPointers);
	}
	if (pcDeclarator && (pcDeclarator->mpcNested || ((pcDeclarator->macpSuffixes.NumElements() > 0) && !pcDeclarator->IsFunction())))
	{
		szPointers.Kill();
		return false;
	}

	szSpecifiers.Init();
	for (i = pcSpecifiers->miFirstToken; i <= pcSpecifiers->miLastToken; i++)
	{
		psSource = mcUnit.mcTokeniser.GetSource(mcUnit.mcTokeniser.Get((size)i));
		bLeftOut = false;
		for (j = 0; j < NumIDENotTypeWords(); j++)
		{
			bLeftOut |= IsToken(i, GetIDENotTypeWord(j));
		}
		if (!bPointer)
		{
			bLeftOut |= IsToken(i, "const") || IsToken(i, "volatile");
		}
		if (bLeftOut)
		{
			continue;
		}
		psSymbol = mcUnit.mcTree.GetTokenSymbol(i);
		if (psSymbol && psSymbol->pcSymbol)
		{
			if (psSymbol->pcSymbol->IsTemplateParameter() ||
				(psSymbol->pcSymbol->mpcScope && (psSymbol->pcSymbol->mpcScope->meKind == CPPSC_Class)))
			{
				szSpecifiers.Kill();
				szPointers.Kill();
				return false;
			}
		}
		if (!szSpecifiers.Empty() && (IsAsciiNameCharacter(szSpecifiers.Text()[szSpecifiers.Length() - 1]) && IsAsciiNameCharacter(psSource->szText[0])))
		{
			szSpecifiers.Append(' ');
		}
		else if (!szSpecifiers.Empty() && (szSpecifiers.Text()[szSpecifiers.Length() - 1] == ','))
		{
			szSpecifiers.Append(' ');
		}
		szSpecifiers.Append(psSource->szText, psSource->uiLength);
	}
	if (szSpecifiers.Empty())
	{
		szSpecifiers.Kill();
		szPointers.Kill();
		return false;
	}
	pszDest->Append(szSpecifiers);
	pszDest->Append(szPointers);
	szSpecifiers.Kill();
	szPointers.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the type is named that what is declared at a place (a variable's,
// a field's, a parameter's or a function's name, in a declaration of it)
// is declared with: the name its declaration's specifiers have, its last
// part if it is qualified ("CTank" of "const Plant::CTank*").  False if
// the place isn't a declared name or its type has no name of its own (a
// built in type, auto, decltype, a class written there).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::FindDeclaredTypeName(int iLine, int iColumn, SCPPSyntaxRange* psDest)
{
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxName*				pcName;
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcParent;
	int32						iToken;

	iToken = FindTokenAt(iLine, iColumn);
	pcNode = (iToken != -1) ? FindNodeOfTokens(iToken, iToken) : NULL;
	pcDeclarator = FindOutermostDeclarator(pcNode);
	pcName = pcDeclarator ? pcDeclarator->GetName() : NULL;
	if (!pcName || (iToken < pcName->miFirstToken) || (iToken > pcName->miLastToken))
	{
		return false;
	}

	pcParent = FindDeclarationOf(pcDeclarator);
	pcSpecifiers = NULL;
	if (pcParent && (pcParent->GetKind() == CPPS_SimpleDeclaration))
	{
		pcSpecifiers = ((CCPPSyntaxSimpleDeclaration*)pcParent)->mpcSpecifiers;
	}
	else if (pcParent && (pcParent->GetKind() == CPPS_Parameter))
	{
		pcSpecifiers = ((CCPPSyntaxParameter*)pcParent)->mpcSpecifiers;
	}
	else if (pcParent && (pcParent->GetKind() == CPPS_FunctionDefinition))
	{
		pcSpecifiers = ((CCPPSyntaxFunctionDefinition*)pcParent)->mpcSpecifiers;
	}

	pcName = NULL;
	if (pcSpecifiers && pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_NamedTypeSpecifier))
	{
		pcName = ((CCPPSyntaxNamedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName;
	}
	else if (pcSpecifiers && pcSpecifiers->mpcType && (pcSpecifiers->mpcType->GetKind() == CPPS_ElaboratedTypeSpecifier))
	{
		pcName = ((CCPPSyntaxElaboratedTypeSpecifier*)pcSpecifiers->mpcType)->mpcName;
	}
	return pcName && pcName->GetLast() && GetTokensRange(pcName->GetLast()->miFirstToken, pcName->GetLast()->miFirstToken, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The type of an expression as its declaration wrote it, where the
// expression is one thing with a declared type: a variable, a parameter
// or a field named (x, o.m, p->m), or a call of a function, whose
// declared type is what it returns.  So a typedef the declaration used
// (uint32, size) is the type, where the compiler's own type has none.
// Parentheses around it are looked through.  False if it isn't such an
// expression or its declaration isn't in the unit parsed; the compiler's
// type is written then (CCPPSemanticPass::AppendType).  It needs a kept
// check, for what a member or a call was resolved to.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::AppendDeclaredType(CCPPSyntax* pcExpression, CChars* pszDest)
{
	CCPPSyntaxName*				pcName;
	CCPPSymbol*					pcSymbol;
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntax*					pcDeclaration;
	CCPPSyntax*					pcParent;
	SCPPResolvedName*			psResolved;
	bool						bCall;

	if (!mbChecked || !pcExpression)
	{
		return false;
	}
	pcExpression = pcExpression->WithoutParentheses();
	bCall = false;
	if (pcExpression && (pcExpression->GetKind() == CPPS_CallExpression))
	{
		bCall = true;
		pcExpression = ((CCPPSyntaxCallExpression*)pcExpression)->mpcCallee;
		pcExpression = pcExpression ? pcExpression->WithoutParentheses() : NULL;
	}
	pcName = NULL;
	if (pcExpression && (pcExpression->GetKind() == CPPS_IdExpression))
	{
		pcName = ((CCPPSyntaxIdExpression*)pcExpression)->mpcName;
	}
	else if (pcExpression && (pcExpression->GetKind() == CPPS_MemberExpression))
	{
		pcName = ((CCPPSyntaxMemberExpression*)pcExpression)->mpcName;
	}
	if (!pcName || !pcName->GetLast())
	{
		return false;
	}

	psResolved = mcPass.GetResolved(pcName->GetLast()->miName);
	pcSymbol = psResolved ? psResolved->pcSymbol : pcName->mpcSymbol;
	pcDeclarator = psResolved ? psResolved->pcDeclarator : NULL;
	if (psResolved && mcPass.GetNextResolved(psResolved))
	{
		//It is different things in a template's instances.
		return false;
	}
	if (bCall)
	{
		//The function's declarator: its specifiers are its declaration's, or its definition's.
		if (!pcDeclarator)
		{
			return false;
		}
		pcParent = FindDeclarationOf(pcDeclarator);
		if (pcParent && (pcParent->GetKind() == CPPS_SimpleDeclaration))
		{
			return AppendDeclaredTypeOf(((CCPPSyntaxSimpleDeclaration*)pcParent)->mpcSpecifiers, pcDeclarator, pszDest);
		}
		if (pcParent && (pcParent->GetKind() == CPPS_FunctionDefinition))
		{
			return AppendDeclaredTypeOf(((CCPPSyntaxFunctionDefinition*)pcParent)->mpcSpecifiers, pcDeclarator, pszDest);
		}
		return false;
	}

	if (!pcSymbol || !IsCPPVariableKind(pcSymbol->meKind))
	{
		return false;
	}
	pcDeclaration = pcSymbol->mpcDeclaration;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_Declarator))
	{
		pcDeclaration = pcDeclaration->mpcParent;
	}
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_InitDeclarator) && pcDeclaration->mpcParent && (pcDeclaration->mpcParent->GetKind() == CPPS_SimpleDeclaration))
	{
		return AppendDeclaredTypeOf(((CCPPSyntaxSimpleDeclaration*)pcDeclaration->mpcParent)->mpcSpecifiers, ((CCPPSyntaxInitDeclarator*)pcDeclaration)->mpcDeclarator, pszDest);
	}
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_Parameter))
	{
		return AppendDeclaredTypeOf(((CCPPSyntaxParameter*)pcDeclaration)->mpcSpecifiers, ((CCPPSyntaxParameter*)pcDeclaration)->mpcDeclarator, pszDest);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The label the compiler gives the function whose name is written at a
// place in the file (in a declaration or a definition of it), for the
// target the unit was checked for (CCPPSemanticPass::AppendFunctionLabel).
// False if there is no function's declarator there, or the unit wasn't
// checked.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERefactorUnit::AppendFunctionLabel(int iLine, int iColumn, CChars* pszDest)
{
	CCPPSyntaxDeclarator*	pcDeclarator;
	CCPPSyntax*				pcNode;

	if (!mbChecked)
	{
		return false;
	}
	pcNode = FindNodeAt(iLine, iColumn);
	pcDeclarator = FindOutermostDeclarator(pcNode);
	return pcDeclarator && mcPass.AppendFunctionLabel(pcDeclarator, pszDest);
}


bool CIDERefactorUnit::IsParsed(void) const { return mbParsed; }
bool CIDERefactorUnit::IsChecked(void) const { return mbChecked; }
const char* CIDERefactorUnit::GetFileName(void) const { return mszFileName.Text(); }
CCPPTokeniser* CIDERefactorUnit::GetTokeniser(void) { return &mcUnit.mcTokeniser; }
CCPPSyntaxTree* CIDERefactorUnit::GetTree(void) { return &mcUnit.mcTree; }
CCPPSemanticPass* CIDERefactorUnit::GetPass(void) { return &mcPass; }
//Whether the file's build configuration compiles it with exceptions (CCPPCompileOptions::mbExceptions).
bool CIDERefactorUnit::IsExceptions(void) const { return mcUnit.mcOptions.mbExceptions; }
CSourceFile* CIDERefactorUnit::GetFile(void) { return mpcFile; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnits::Init(CIDEContent* pcContent, bool bChecked)
{
	mpcContent = pcContent;
	mapcUnits.Init();
	mbChecked = bChecked;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnits::Kill(void)
{
	Clear();
	mapcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file parsed (and checked, if these were made checked), once while
// the refactoring works.  NULL if it can't be.
//
//////////////////////////////////////////////////////////////////////////
CIDERefactorUnit* CIDERefactorUnits::Get(const char* szFileName)
{
	CIDERefactorUnit*	pcUnit;
	size				i;

	for (i = 0; i < mapcUnits.NumElements(); i++)
	{
		pcUnit = mapcUnits.GetPtr(i);
		if (StringInsensitiveCompare(pcUnit->GetFileName(), szFileName) == 0)
		{
			return (mbChecked ? pcUnit->IsChecked() : pcUnit->IsParsed()) ? pcUnit : NULL;
		}
	}
	pcUnit = NewMalloc<CIDERefactorUnit>();
	pcUnit->Init();
	mapcUnits.Add(pcUnit);
	return (pcUnit->Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), szFileName, mbChecked) && (!mbChecked || pcUnit->IsChecked())) ? pcUnit : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The files parsed are forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactorUnits::Clear(void)
{
	size	i;

	for (i = 0; i < mapcUnits.NumElements(); i++)
	{
		mapcUnits.GetPtr(i)->Kill();
		free(mapcUnits.GetPtr(i));
	}
	mapcUnits.ReInit();
}
