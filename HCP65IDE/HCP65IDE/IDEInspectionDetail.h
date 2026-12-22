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
#ifndef __IDE_INSPECTION_DETAIL_H__
#define __IDE_INSPECTION_DETAIL_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/Button.h"
#include "WindowLib/ButtonBar.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/RichView.h"
#include "WindowLib/TextArea.h"
#include "IDEFeature.h"


class CIDEContent;
class CInspection;
class CMarkdownBlock;
class CMarkdownDocument;


//The right side of the Inspection Results tab (CIDEInspectionResults), as IntelliJ's: for a finding, a strip of
//buttons of what can be done with it (its fix, named for what it does, and Suppress), its whole message wrapped on
//lines of its own, and the code at its place, which is the results pane's own preview.  For a check, a button that
//fixes all it found, and its report: what it finds and what to do (CInspection's GetFinds and GetDo), Markdown shown
//as a page's preview shows it.  Its links are the page's the checks are listed on, Docs/ide/analysis.md, beside the
//IDE's Resources folder; one that can't be followed, and a reference the open solutions' index doesn't have, is plain
//text.  For any other row there is only the preview, empty.
//Design page: Docs/ide/design/analysis.md
class CIDEInspectionDetail : public CIDEFeature
{
CONSTRUCTABLE(CIDEInspectionDetail);
DESTRUCTABLE(CIDEInspectionDetail);
protected:
	Ptr<CGridContainer>	mpHolder;
	Ptr<CButtonBar>		mpStrip;
	Ptr<CButton>		mpFix;
	Ptr<CButton>		mpSuppress;
	Ptr<CButton>		mpFixAll;
	Ptr<CTextArea>		mpMessage;
	Ptr<CGridContainer>	mpMessageHolder;  //The message, in from the edges.
	bool				mbStrip;  //Whether the strip and the message are in the holder: a component is shown by being in it.
	bool				mbMessage;
	bool				mbReport;  //And the report, in the preview's place.
	uint8				muiButtons;  //Those in the strip.
	bool				mbFixEnabled;
	bool				mbSuppressEnabled;
	bool				mbFixAllEnabled;
	Ptr<CComponent>		mpPreview;
	Ptr<CRichView>		mpReport;
	CMarkdownDocument*	mpcReport;  //Held: what mpReport shows, NULL until a check is.

public:
	void				Init(CIDEContent* pcContent, Ptr<CCommand> pFixCommand, Ptr<CCommand> pSuppressCommand, Ptr<CCommand> pFixAllCommand);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CComponent>		GetHolder(void) const;
	Ptr<CButton>		GetFixButton(void) const;
	Ptr<CButton>		GetSuppressButton(void) const;
	void				AddPreview(Ptr<CComponent> pPreview);
	void				ShowFinding(const char* szFix, bool bFixEnabled, bool bSuppressEnabled, const char* szMessage);
	void				ShowCheck(CInspection* pcInspection, bool bFixes, bool bFixAllEnabled);
	void				Clear(void);
	void				LinkPressed(CRichView* pcView, const char* szTarget);
	Ptr<CRichView>		GetReport(void) const;  //Null unless a check is shown.
	void				Print(CChars* pszDest);

protected:
	void				SetButtons(uint8 uiButtons);
	void				ShowReport(bool bShow);
	void				MakeReport(CInspection* pcInspection);
	void				FindLinks(CMarkdownBlock* pcBlock);
	bool				FindLink(size uiLink);
	void				SetEnabled(Ptr<CButton> pButton, bool* pbEnabled, bool bEnabled);
	void				SetShown(Ptr<CComponent> pComponent, bool* pbShown, bool bShow, int iRow);
};


#endif // __IDE_INSPECTION_DETAIL_H__

