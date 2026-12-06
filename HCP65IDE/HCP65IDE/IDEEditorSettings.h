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
#ifndef __IDE_EDITOR_SETTINGS_H__
#define __IDE_EDITOR_SETTINGS_H__
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"


class CIDEContent;


//What Settings' Editor page says of the editors, kept as <Editor Breadcrumbs="true" StickyLines="true"/> in the
//settings (CleanupPlan3 G12: three features each kept an attribute of it): whether an editor shows breadcrumbs (what
//its caret is in) and sticky lines (the first lines of what the top of its view is in), which CIDEStructure shows,
//whether a name has a tool tip, which CIDEQuickDocumentation shows, and whether a page's preview and its editor scroll
//together (CIDEMarkdownPreview).  Without the tag editors show both, names have tool tips and previews scroll with
//their editors; NameToolTips="false" and PreviewScrollSync="false" are written only when they don't.
class CIDEEditorSettings : public CIDEFeature
{
CONSTRUCTABLE(CIDEEditorSettings);
DESTRUCTABLE(CIDEEditorSettings);
protected:
	bool	mbBreadcrumbs;
	bool	mbStickyLines;
	bool	mbNameToolTips;
	bool	mbPreviewScrollSync;

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	ReadSettings(CMarkupTag* pcSettings);
	void	WriteSettings(CXMLWriter* pcWriter);
	void	Set(bool bBreadcrumbs, bool bStickyLines, bool bNameToolTips, bool bPreviewScrollSync);
	bool	IsBreadcrumbs(void) const;
	bool	IsStickyLines(void) const;
	bool	IsNameToolTips(void) const;
	bool	IsPreviewScrollSync(void) const;
};


#endif // __IDE_EDITOR_SETTINGS_H__

