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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEGitWindow.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitWindow::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	PostInit();
}


void CIDEGitWindow::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpTabs);
	M_Pointer(mpTool);
}


void CIDEGitWindow::Free(void) {}


//////////////////////////////////////////////////////////////////////////
//
// The tool window, put at psPlace with no tabs yet, and hidden.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitWindow::CreatePane(SDockPlace* psPlace)
{
	CreateTabs(mpTabs);
	mpTool = mpcContent->GetDock()->AddPane(IDE_GIT_ID, "Git", NULL, mpTabs, DPK_Tool, psPlace, false);
}


Ptr<CTabComponent> CIDEGitWindow::AddTab(const char* szName, Ptr<CComponent> pPage, bool bClosable) { return mpTabs->AddTab(szName, pPage, NULL, bClosable); }
void CIDEGitWindow::RemoveTab(Ptr<CTabComponent> pTab) { mpTabs->RemoveTab(pTab); }


//////////////////////////////////////////////////////////////////////////
//
// The tool window shown with pTab in front.  The keys stay where they
// are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitWindow::ShowTab(Ptr<CTabComponent> pTab)
{
	mpTabs->Select(pTab);
	mpcContent->GetDock()->Show(mpTool);
}


bool CIDEGitWindow::IsTabVisible(Ptr<CTabComponent> pTab) { return mpcContent->GetDock()->IsPaneVisible(mpTool) && (mpTabs->GetSelected() == pTab); }
Ptr<CTabbedContainer> CIDEGitWindow::GetTabs(void) const { return mpTabs; }
Ptr<CDockPane> CIDEGitWindow::GetTool(void) const { return mpTool; }

