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
#ifndef __IDE_MARKDOWN_PREVIEWS_H__
#define __IDE_MARKDOWN_PREVIEWS_H__
#include "BaseLib/MapStringInt.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/RichView.h"
#include "IDEFeature.h"
#include "IDEUserFile.h"
#include "IDEMarkdownPreview.h"


class CIDEEditorTab;
struct SIDEEditedFile;


//The documentation pages' previews: each page's tab is given one (CIDEMarkdownPreview)
//when it is opened, in the layout the page was left in, and the page parsed by the edits thread when it comes back.
//The View menu's Editor Only, Editor and Preview and Preview Only (no keys, as IntelliJ IDEA's; the keymap can give
//them some) change the active tab's.  The layouts pages were left in are kept in the workspace's per-user file:
//
//	<PreviewLayout File="D:\...\Docs\ide\editor.md" Layout="PreviewOnly"/>
//
//A press on a link in a preview: a reference to code goes to what it names, as Go to Declaration does (Back returns);
//a link to another page opens it at its anchor's heading, in its own tab; a link to an anchor of the same page scrolls
//the preview to its heading; a link to another website shows its address on the status line and copies it (decision 8:
//the IDE opens no browser).
//Design page: Docs/ide/design/editing.md
class CIDEMarkdownPreviews : public CIDEFeature, public CIDEUserPart
{
CONSTRUCTABLE(CIDEMarkdownPreviews);
DESTRUCTABLE(CIDEMarkdownPreviews);
protected:
	CMapStringInt	mcLayouts;  //A page's full path to the EIDEPreviewLayout its tab was left in, if it isn't the default.
	bool			mbReading;  //The per-user file is being read: the layouts given the tabs aren't changes.

public:
	void						Init(CIDEContent* pcContent);
	void						Class(void) override;
	void						Free(void) override;

	void						AddCommands(Ptr<CCommandSet> pCommands);
	void						AddViewItems(Ptr<CMenuContainer> pMenu);

	void						TabOpened(Ptr<CIDEEditorTab> pTab);
	void						TabClosed(Ptr<CIDEEditorTab> pTab);
	void						PageParsed(Ptr<CIDEEditorTab> pTab, SIDEEditedFile* psFile);
	void						Poll(void);
	int64						GetWait(void);

	void						LinkPressed(CRichView* pcView, const char* szTarget);
	void						FollowLink(SMarkdownLinkTarget* psLink);
	void						LayoutChanged(CIDEMarkdownPreview* pcPreview);
	EIDEPreviewLayout			GetPageLayout(const char* szFileName);

	Ptr<CIDEMarkdownPreview>	GetActivePreview(void);
	bool						HasActivePreview(void);
	void						ShowEditorOnly(void);
	void						ShowEditorAndPreview(void);
	void						ShowPreviewOnly(void);
	bool						IsEditorOnly(void);
	bool						IsEditorAndPreview(void);
	bool						IsPreviewOnly(void);

	void						WriteUser(CXMLWriter* pcWriter) override;
	void						ReadUser(CMarkupTag* pcRoot) override;

protected:
	Ptr<CIDEEditorTab>			FindViewTab(CRichView* pcView);
	Ptr<CIDEEditorTab>			FindPreviewTab(CIDEMarkdownPreview* pcPreview);
	void						GoToReference(SMarkdownLinkTarget* psLink);
	void						OpenPage(SMarkdownLinkTarget* psLink);
	void						GoToAnchor(Ptr<CIDEMarkdownPreview> pPreview, const char* szAnchor);
	int32						FindAnchorLine(const char* szFileName, const char* szAnchor);
	void						SetActiveLayout(EIDEPreviewLayout eLayout);
};


#endif // __IDE_MARKDOWN_PREVIEWS_H__
