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
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEEditorSettings.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorSettings::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mbBreadcrumbs = true;
	mbStickyLines = true;
	mbNameToolTips = true;
	mbPreviewScrollSync = true;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorSettings::Class(void)
{
	CIDEFeature::Class();
	U_Bool(mbBreadcrumbs);
	U_Bool(mbStickyLines);
	U_Bool(mbNameToolTips);
	U_Bool(mbPreviewScrollSync);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorSettings::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// <Editor Breadcrumbs="true" StickyLines="true"/> in the settings, with
// NameToolTips="false" when names have no tool tips and
// PreviewScrollSync="false" when a page's preview doesn't scroll with its
// editor.  An attribute that isn't there is true.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorSettings::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;
	bool		bNameToolTips;

	pcTag = pcSettings->GetTag("Editor");
	if (pcTag != NULL)
	{
		szValue = pcTag->GetStringAttribute("Breadcrumbs");
		mbBreadcrumbs = (szValue == NULL) || (StringCompare(szValue, "false") != 0);
		szValue = pcTag->GetStringAttribute("StickyLines");
		mbStickyLines = (szValue == NULL) || (StringCompare(szValue, "false") != 0);
		szValue = pcTag->GetStringAttribute("NameToolTips");
		bNameToolTips = (szValue == NULL) || (StringCompare(szValue, "false") != 0);
		szValue = pcTag->GetStringAttribute("PreviewScrollSync");
		Set(mbBreadcrumbs, mbStickyLines, bNameToolTips, (szValue == NULL) || (StringCompare(szValue, "false") != 0));
	}
}


void CIDEEditorSettings::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin("Editor");
	pcWriter->Attribute("Breadcrumbs", mbBreadcrumbs);
	pcWriter->Attribute("StickyLines", mbStickyLines);
	if (!mbNameToolTips)
	{
		pcWriter->Attribute("NameToolTips", false);
	}
	if (!mbPreviewScrollSync)
	{
		pcWriter->Attribute("PreviewScrollSync", false);
	}
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// The Editor page's OK: kept, not written (the page writes the settings
// once, with its other parts).  A name's tool tip shown goes when tool
// tips are turned off.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorSettings::Set(bool bBreadcrumbs, bool bStickyLines, bool bNameToolTips, bool bPreviewScrollSync)
{
	mbBreadcrumbs = bBreadcrumbs;
	mbStickyLines = bStickyLines;
	mbNameToolTips = bNameToolTips;
	mbPreviewScrollSync = bPreviewScrollSync;
	if (!bNameToolTips)
	{
		mpcContent->GetQuickDocumentation()->ToolTipsTurnedOff();
	}
}


bool CIDEEditorSettings::IsBreadcrumbs(void) const { return mbBreadcrumbs; }
bool CIDEEditorSettings::IsStickyLines(void) const { return mbStickyLines; }
bool CIDEEditorSettings::IsNameToolTips(void) const { return mbNameToolTips; }
bool CIDEEditorSettings::IsPreviewScrollSync(void) const { return mbPreviewScrollSync; }

