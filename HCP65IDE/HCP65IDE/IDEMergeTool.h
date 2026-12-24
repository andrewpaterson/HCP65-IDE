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
#ifndef __IDE_MERGE_TOOL_H__
#define __IDE_MERGE_TOOL_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "IDEEditedFiles.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/MergeView.h"
#include "WindowLib/MessageDialog.h"
#include "GitLib/GitConflictFile.h"


#define IDE_MERGE_TOOL_WIDTH		1200
#define IDE_MERGE_TOOL_HEIGHT		760
#define IDE_MERGE_TOOL_MINIMUM		400
#define IDE_MERGE_TOOL_GAP			8
#define IDE_MERGE_TOOL_COLOUR_WAIT	300	//Milliseconds after an edit of the result before it is coloured again.


//What the merge tool was closed with.
enum EIDEMergeOutcome
{
	IMO_Refused,		//It wasn't opened: the file isn't one it merges.
	IMO_Cancelled,		//The file is as it was, still in conflict.
	IMO_AcceptedLeft,	//The left pane's whole text is wanted: nothing is written yet.
	IMO_AcceptedRight,
	IMO_Applied,		//The result was written to the file.
};


//The three-pane merge tool, as IntelliJ IDEA's: a file in conflict's two versions either side of an editor holding the
//result, in a window over the IDE.  The Conflicts dialog's Merge... opens it (Merge), and marks the file resolved by
//what it was closed with.
//
//The left pane is the user's own work and the right what it is being joined with (CGitConflictFile, which reads the
//versions and says what each is); the result starts as the version before either.  Accept Left and Accept Right take
//a pane's whole text, Apply Changes writes the result, and Cancel leaves the file in conflict.  Each asks first only
//when it would lose something: work done in the result, or changes still not resolved.
//
//What is written is the result's bytes, with a carriage return put before a bare line feed if its first line ends
//with one, as an editor tab saves (AppendIDESavedText).  An editor tab of the file is read again.
//
//The panes are coloured as the editors are: the sides once, and the result again a moment after each edit, by the
//edits thread (CIDEEditedFiles::HighlightPreview), from the window's own ticks.
//Design page: Docs/ide/design/git.md
class CIDEMergeTool : public CIDEFeature, public CIDEPreviewAsker
{
CONSTRUCTABLE(CIDEMergeTool);
DESTRUCTABLE(CIDEMergeTool);
protected:
	CGitConflictFile	mcFile;			//The file being merged, or merged last.
	CChars				mszFileName;	//Its full path as an editor tab has it: mcFile's has '/'s on Windows too.
	Ptr<CWindow>		mpOwner;		//The window it is over, while it is shown.
	Ptr<CDialog>		mpDialog;
	Ptr<CMergeView>		mpView;
	Ptr<CMessageDialog>	mpQuestion;		//While one is asked.
	Ptr<CButton>		mpAcceptLeft;
	Ptr<CButton>		mpAcceptRight;
	size				muiProject;		//The file's, for its colours.
	int64				miColourAt;		//When the result is to be coloured again, 0 if it isn't.
	size				muiColouring;	//The result's undo state that was given to be coloured.
	bool				mbColouring;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	EIDEMergeOutcome	Merge(CGitRepository* pcRepository, const char* szFullPath, Ptr<CWindow> pOwner, CChars* pszRefusal);
	CGitConflictFile*	GetFile(void);
	void				DialogTick(void);
	bool				IsColouring(void) const;
	Ptr<CDialog>		GetDialog(void) const;
	Ptr<CMergeView>		GetView(void) const;
	bool				ScriptStep(const char* szStep);
	void				Print(CChars* pszDest);
	void				PreviewHighlighted(const char* szFileName, CArrayHighlights* pacHighlights) override;

protected:
	void				AppendRefusal(CChars* pszRefusal);
	void				MakeDialog(Ptr<CWindow> pOwner);
	void				ShowTexts(void);
	void				AppendTitle(SGitConflictVersion* psVersion, CChars* pszDest);
	void				AppendCommit(SGitConflictVersion* psVersion, CChars* pszDest);
	bool				Closed(EIDEMergeOutcome eOutcome);
	bool				Ask(const char* szTitle, const char* szMessage, const char* szButton);
	bool				WriteResult(void);
	void				ViewChanged(void);
	void				AcceptLeft(CButton* pcButton);
	void				AcceptRight(CButton* pcButton);
	bool				ParseScriptChange(const char* szStep, lsize* puiChange, ETextMergeSide* peSide);
	bool				ScriptCaret(const char* szStep);
	bool				ScriptCaretKey(EComponentInputCommand eCommand);
	bool				ScriptToolTip(const char* szStep);
};


#endif // __IDE_MERGE_TOOL_H__

