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
#ifndef __IDE_ANNOTATE_H__
#define __IDE_ANNOTATE_H__
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/ArraySize.h"
#include "SupportLib/ColourARGB32.h"
#include "WindowLib/CodeEditor.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/CommandSet.h"
#include "GitLib/GitBlame.h"
#include "IDEFeature.h"
#include "IDEEditorTab.h"


#define IDE_ANNOTATE_POLL			50		//Milliseconds between looks at a running blame.
#define IDE_ANNOTATE_HASH			8		//Characters of a commit's hash shown, and given to git for its diff.
#define IDE_ANNOTATE_SHADE			0.3f	//How far the newest commit's background goes from the gutter's to the accent.
#define IDE_ANNOTATE_TOGGLE_TAG		100		//The gutter menu's Annotate with Git Blame, apart from the bookmarks' items.
#define IDE_ANNOTATE_CLOSE_TAG		101		//The gutter menu's Close Annotations.
#define IDE_ANNOTATE_COPY_TAG		102		//Its Copy Revision Number, on the annotations' column.
#define IDE_ANNOTATE_DIFF_TAG		103		//Its Show Diff, on the annotations' column.


//One file's annotations: its blame, and how its editor's lines were last matched to the blamed lines.
class CIDEAnnotation
{
public:
	CChars			mszFile;
	CGitBlame		mcBlame;
	CChars			mszHead;			//The repository's head when the blame started.
	bool			mbAgain;			//Saved while the blame ran: blame again once it ends.
	size			muiShownChanges;	//The editor's change count when it was last shown, MAX_SIZE to show it again.
	CArrayUint32	masShades;			//Each of the blame's commits' background, by age.

	void	Init(const char* szFile);
	void	Kill(void);
};


typedef CArrayTemplatePtr<CIDEAnnotation>	CArrayIDEAnnotations;


//Annotate with Git Blame, as IntelliJ IDEA shows it: a column in an editor's gutter, before the line numbers, of each
//line's date and author (CCodeEditor::SetLineAnnotation), shaded by age, the newest commits brightest.  Resting the
//pointer on a line shows its commit; a click opens a diff of the file's changes in that commit.  Lines edited since,
//or not yet committed, are blank, and lines move with edits, matched to the blamed lines as the change bars are to
//the last commit.  git blame runs without waiting, looked at from the window's tick, and again after a save or a
//commit.  The command is a toggle, in Git's menu and first in the gutter's; the gutter's menu on the column itself is
//Close Annotations, Copy Revision Number and Show Diff, for the line it opened on.
//Design page: Docs/ide/design/git.md
class CIDEAnnotate : public CIDEFeature
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEAnnotate);
DESTRUCTABLE(CIDEAnnotate);
protected:
	CArrayIDEAnnotations	mapcAnnotations;  //The annotated files', each Init'd and freed here.
	Ptr<CIDEEditorTab>		mpMenuTab;  //The tab the gutter's menu on the annotations' column opened on.
	size					muiMenuLine;  //Its line, from 0.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddGitItems(Ptr<CMenuContainer> pMenu);
	void	AddGutterItems(Ptr<CMenuContainer> pMenu, Ptr<CIDEEditorTab> pTab, size uiLine, bool bOnAnnotation);
	void	GutterItemClicked(CMenuItem* pcItem);
	bool	ToggleAnnotate(void);
	bool	CanAnnotate(void);
	bool	IsAnnotated(void);
	bool	IsFileAnnotated(const char* szFile);
	bool	Annotate(Ptr<CIDEEditorTab> pTab);
	void	Close(Ptr<CIDEEditorTab> pTab);
	void	AnnotationClicked(CCodeEditor* pcEditor, size uiLine);
	bool	ShowCommit(Ptr<CIDEEditorTab> pTab, size uiLine);
	void	FileSaved(const char* szFile);
	void	TabClosing(Ptr<CIDEEditorTab> pTab);
	int64	PollAnnotations(void);
	bool	IsShown(void);

protected:
	CIDEAnnotation*		Find(const char* szFile, size* puiIndex);
	SGitBlameCommit*	FindLineCommit(Ptr<CIDEEditorTab> pTab, size uiLine);
	bool				Start(CIDEAnnotation* pcAnnotation);
	void				Remove(size uiIndex);
	void				Shade(CIDEAnnotation* pcAnnotation);
	void				Show(CIDEAnnotation* pcAnnotation, Ptr<CIDEEditorTab> pTab);
	void				AppendTip(SGitBlameCommit* psCommit, CChars* pszDest);
};


#endif // __IDE_ANNOTATE_H__
