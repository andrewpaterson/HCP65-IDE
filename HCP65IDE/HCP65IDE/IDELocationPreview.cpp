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
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDELocationPreview.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::Init(CIDEContent* pcContent, Ptr<CCodePreview> pPreview)
{
	PreInit();
	mpcContent = pcContent;
	mpPreview = pPreview;
	muiPreviewChanges = MAX_SIZE;
	SetIDEGutterColumns(mpPreview->GetEditor());
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpPreview);
	U_Size(muiPreviewChanges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// It is being let go of, or the IDE is closing: what it asked to be
// highlighted isn't given to it.
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::Detach(void)
{
	mpcContent->GetEditedFiles()->ForgetPreviewAsker(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The preview shows psLocation: its file's code at its place, the text
// found coloured.  False, and it shows nothing, if the file couldn't be
// read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELocationPreview::ShowLocation(SIDELocation* psLocation)
{
	Ptr<CIDEEditorTab>	pTab;
	CChars				szFile;
	CChars				szShown;
	const char*			szText;
	size				uiChanges;

	pTab = mpcContent->GetDocuments()->FindTab(psLocation->szFileName.Text());
	uiChanges = pTab.IsNotNull() ? pTab->GetEditor()->GetChangeCount() : MAX_SIZE;
	if (!mpPreview->IsShowing(psLocation->szFileName.Text()) || (uiChanges != muiPreviewChanges))
	{
		szFile.Init();
		if (!mpcContent->GetDocuments()->ReadFileText(psLocation->szFileName.Text(), &szFile))
		{
			szFile.Kill();
			mpPreview->Clear();
			return false;
		}
		szShown.Init();
		mpcContent->GetPaths()->AppendShown(&szShown, psLocation->szFileName.Text());
		mpPreview->SetCode(psLocation->szFileName.Text(), szFile.Text(), szShown.Text());
		szShown.Kill();
		muiPreviewChanges = uiChanges;
		mpcContent->GetEditedFiles()->HighlightPreview(this, psLocation->szFileName.Text(), szFile.Text());
		szFile.Kill();
	}

	ShowMarks();
	szText = mpPreview->GetTextArea()->GetText();
	mpPreview->ShowPlace(FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn), (psLocation->iLength > 0) ? (size)psLocation->iLength : 0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The shown file's breakpoints and bookmarks in the gutter, as they are
// now: taken again each time a place is shown, so a change since is in.
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::ShowMarks(void)
{
	const char*	szFile;

	szFile = mpPreview->GetTitle();
	if ((szFile == NULL) || (szFile[0] == '\0'))
	{
		return;
	}
	mpcContent->GetBreakpoints()->ShowGlyphs(mpPreview->GetEditor(), szFile);
	mpcContent->GetBookmarks()->ShowIcons(mpPreview->GetEditor(), szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::Clear(void)
{
	mpPreview->Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// The edits thread highlighted a file for the preview: if the preview
// still shows it, it is coloured as its editor would be.
//
//////////////////////////////////////////////////////////////////////////
void CIDELocationPreview::PreviewHighlighted(const char* szFileName, CArrayHighlights* pacHighlights)
{
	if (mpPreview->IsShowing(szFileName))
	{
		ApplyIDEHighlights(mpPreview->GetTextArea(), pacHighlights, &mpcContent->GetTodo());
	}
}


Ptr<CCodePreview> CIDELocationPreview::GetPreview(void) const { return mpPreview; }

