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
#ifndef __IDE_INSPECTION_REPORT_H__
#define __IDE_INSPECTION_REPORT_H__
#include "StandardLib/Pointer.h"
#include "WindowLib/RichView.h"
#include "IDEFeature.h"


class CIDEContent;
class CInspection;
class CMarkdownBlock;
class CMarkdownDocument;
class CWindow;


//What a check of Analyse Solution's says of itself: its name and tier, what it finds and what to do (CInspection's
//GetFinds and GetDo), Markdown shown as a page's preview shows it.  In the Inspection Results tab (CIDEInspectionDetail)
//and on Settings' Inspections page (CIDEInspectionsPage).
//
//Its links are those of the page the checks are listed on, Docs/ide/analysis.md, beside the IDE's Resources folder.
//One that can't be followed, a reference the open solutions' index doesn't have, and every link where bLinks is false
//(in a dialog), is plain text.
//Design page: Docs/ide/design/analysis.md
class CIDEInspectionReport : public CIDEFeature
{
CONSTRUCTABLE(CIDEInspectionReport);
DESTRUCTABLE(CIDEInspectionReport);
protected:
	Ptr<CRichView>		mpView;
	CMarkdownDocument*	mpcMarkdown;  //Held: what mpView shows, NULL until a check is shown.
	bool				mbLinks;

public:
	void				Init(CIDEContent* pcContent, Ptr<CWindow> pWindow, bool bLinks);
	void				Class(void) override;
	void				Free(void) override;

	void				ShowCheck(CInspection* pcInspection);
	Ptr<CRichView>		GetView(void) const;
	void				LinkPressed(CRichView* pcView, const char* szTarget);

protected:
	void				FindLinks(CMarkdownBlock* pcBlock);
	bool				FindLink(size uiLink);
};


#endif // __IDE_INSPECTION_REPORT_H__

