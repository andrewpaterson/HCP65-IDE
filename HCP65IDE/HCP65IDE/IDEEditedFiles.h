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
#ifndef __IDE_EDITED_FILES_H__
#define __IDE_EDITED_FILES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDECodeModel.h"
#include "IDEEditorTab.h"


//Whatever previews a file's code (Find in Files' dialog, a results pane) and wants it coloured as an editor is.
class CIDEPreviewAsker
{
public:
	//The file it asked to be highlighted has been: it is coloured if it is still what is shown.
	virtual void	PreviewHighlighted(const char* szFileName, CArrayHighlights* pacHighlights) =0;
};


//A file a preview shows, to be highlighted by the edits thread (CIDEEditedFiles::HighlightPreview): who asked, the file
//and its text until it is given to the thread, and what the thread's file is known by after (its change count).
struct SIDEPreviewRequest
{
	CIDEPreviewAsker*	pcAsker;	//NULL once it no longer wants it.
	CChars				szFileName;
	CChars				szText;
	size				uiToken;
	bool				bGiven;
};


typedef CArrayTemplate<SIDEPreviewRequest>	CArrayIDEPreviewRequests;


//The open files' traffic with the code model's edits thread (before, CIDEDocuments did this beside its tabs):
//each tick the tabs whose text has been left alone for a moment since an edit are given to it, to be highlighted and
//indexed again (UpdateEditedTabs; UpdateEditedTabsNow before a refactoring reads the index), and what it made is taken
//back to the tabs; the files previews show are highlighted by it too (HighlightPreview).  It reaches the tabs through
//CIDEDocuments (NumTabs, GetTab, FindTab).
class CIDEEditedFiles : public CIDEFeature
{
CONSTRUCTABLE(CIDEEditedFiles);
DESTRUCTABLE(CIDEEditedFiles);
protected:
	size						muiIndexings;		//The code model's indexings the tabs have seen (NumIndexings).
	CArrayIDEPreviewRequests	masPreviews;		//The files previews show that are to be, or are being, highlighted.
	size						muiPreviewToken;	//The last request's.

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	int64				UpdateEditedTabs(int64 iNow);
	void				UpdateEditedTabsNow(void);
	void				UpdateEditedSyntaxNow(void);
	void				ReindexAll(void);
	void				ReindexDiscarded(Ptr<CIDEEditorTab> pTab);
	void				ReindexFromDisk(CArrayChars* paszFiles);
	void				HighlightPreview(CIDEPreviewAsker* pcAsker, const char* szFileName, const char* szText);
	void				ForgetPreviewAsker(CIDEPreviewAsker* pcAsker);
	bool				IsHighlightingPreview(void) const;
	bool				IsCaughtUp(void);
	bool				HasStaleIndex(void);

protected:
	int64				GiveEditedTabs(int64 iNow, bool bNow, bool bIndexNow);
	void				AddEditedFile(size uiProject, const char* szFileName, const char* szText, size uiChanges, bool bHighlight, bool bIndex, bool bEdited, CArrayIDEEditedFiles* papsFiles);
	bool				TakeEditedFiles(bool bWait);
	void				GivePreviews(CArrayIDEEditedFiles* papsFiles);
	bool				TakePreview(SIDEEditedFile* psFile);
	void				RemovePreview(size uiIndex);
};


#endif // __IDE_EDITED_FILES_H__
