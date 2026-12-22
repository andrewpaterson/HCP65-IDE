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
#ifndef __IDE_MARKDOWN_PREVIEW_H__
#define __IDE_MARKDOWN_PREVIEW_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTheme.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/Toolbar.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/RichView.h"
#include "WindowLib/ComponentEvent.h"
#include "IndexLib/MarkdownDocument.h"


class CIDEContent;


//How a page's tab shows it, as IntelliJ IDEA's Markdown editor does.
enum EIDEPreviewLayout
{
	IPL_EditorOnly,
	IPL_EditorAndPreview,
	IPL_PreviewOnly,

	IPL_Count
};


#define IDE_PREVIEW_LAYOUT_DEFAULT	IPL_EditorAndPreview


//A documentation page's preview in its tab: the page as the website shows it (a
//CRichView) beside its editor, in a split, under a bar whose three buttons at the right choose the layout: the editor
//only, the editor and the preview, or the preview only.  The edits thread parses the page (CIDECodeModel::ParsePage)
//when it is opened and after each pause in its edits; SetMarkdown makes the view's document from it: its blocks, a
//reference to code in the colour of what it names (the error colour if it names nothing), a ```cpp block coloured as
//the editor colours one, a mermaid flowchart drawn.  A link's target in the view is its index among the page's links.
//
//While both are shown the editor's scrolling moves the preview to the same source line and the preview's moves the
//editor (when the Editor settings say so), each by the line at its top as CDiffView keeps its sides together; and
//after an edit the caret's line is kept in view in the preview.
//Design page: Docs/ide/design/editing.md
class CIDEMarkdownPreview : public CObject
{
CONSTRUCTABLE(CIDEMarkdownPreview);
DESTRUCTABLE(CIDEMarkdownPreview);
protected:
	CIDEContent*			mpcContent;  //Not held.
	Ptr<CTextArea>			mpEditor;  //The tab's.
	Ptr<CScrollPane>		mpEditorPane;  //The tab's: the code, scrolled.
	Ptr<CComponent>			mpEditorView;  //The tab's: the code and what is laid over it.
	Ptr<CGridContainer>		mpHolder;  //The bar over the split.
	Ptr<CCommandSet>		mpCommands;  //The bar's: the three layouts.
	Ptr<CToolbar>			mpToolbar;
	Ptr<CSplitContainer>	mpSplit;
	Ptr<CRichView>			mpView;
	CMarkdownDocument*		mpcMarkdown;  //Held: the page as it was last parsed, NULL until it is.
	size					muiChanges;  //The editor's change count it was parsed at.
	EIDEPreviewLayout		meLayout;
	bool					mbExpectEditor;  //The editor was scrolled to msExpectEditor by the preview: its scroll
	SInt32Vec2				msExpectEditor;  //event there isn't followed.
	bool					mbExpectView;  //And the preview by the editor.
	SInt32Vec2				msExpectView;
	int32					miPendingLine;  //A source line to scroll the preview to once it is laid out, -1 for none,
	bool					mbPendingFollow;  //and whether the editor follows that scroll (a link's, not the preview's own).
	bool					mbPendingCaret;  //The caret's line is to be shown in the preview once it is laid out.
	CComponentEvent<CIDEMarkdownPreview>	mcLayoutChanged;

public:
	void					Init(CIDEContent* pcContent, Ptr<CTextArea> pEditor, Ptr<CScrollPane> pEditorPane, Ptr<CComponent> pEditorView, EIDEPreviewLayout eLayout);
	void					Class(void) override;
	void					Free(void) override;

	Ptr<CComponent>			GetHolder(void) const;
	Ptr<CRichView>			GetView(void) const;
	Ptr<CSplitContainer>	GetSplit(void) const;
	Ptr<CToolbar>			GetToolbar(void) const;
	CMarkdownDocument*		GetMarkdown(void);
	size					GetMarkdownChanges(void) const;

	void					SetLayout(EIDEPreviewLayout eLayout);
	EIDEPreviewLayout		GetLayout(void) const;
	bool					IsPreviewShown(void) const;
	bool					IsEditorShown(void) const;
	void					ShowEditorOnly(void);
	void					ShowEditorAndPreview(void);
	void					ShowPreviewOnly(void);
	bool					IsEditorOnly(void);
	bool					IsEditorAndPreview(void);
	bool					IsPreviewOnly(void);
	CComponentEvent<CIDEMarkdownPreview>*	GetLayoutEvent(void);

	void					Detach(void);
	void					SetMarkdown(CMarkdownDocument* pcDocument, size uiChanges);
	void					ScrollToLine(int32 iLine);
	void					Poll(void);
	bool					HasPending(void) const;

	void					EditorScrolled(CScrollPane* pcPane);
	void					ViewScrolled(CScrollPane* pcPane);

	static CRichDocument*	MakeRichDocument(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown);
	static const char*		GetLayoutName(EIDEPreviewLayout eLayout);
	static EIDEPreviewLayout	FindLayout(const char* szName);

protected:
	void					PlaceComponents(void);
	bool					IsScrollSync(void);
	int32					GetEditorLineHeight(void);
	void					ShowCaretLine(void);
	static void				AddBlock(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcParent);
	static void				AddChildren(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcDest);
	static void				AddRuns(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcDest);
	static void				AddCode(CMarkdownBlock* pcBlock, CRichBlock* pcParent);
	static void				AddDiagram(CMarkdownBlock* pcBlock, CRichBlock* pcParent);
	static void				AddClassDiagram(CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcParent);
	static CRichBlock*		AddDiagramBlock(CMarkdownBlock* pcBlock, CRichBlock* pcParent, EMermaidDirection eDirection);
	static void				ColourCpp(CRichBlock* pcCode, CArrayChars* paszLines);
};


#endif // __IDE_MARKDOWN_PREVIEW_H__
