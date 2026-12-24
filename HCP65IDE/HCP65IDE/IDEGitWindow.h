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
#ifndef __IDE_GIT_WINDOW_H__
#define __IDE_GIT_WINDOW_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/TabbedContainer.h"


#define IDE_GIT_ID		"Git"


class CIDEContent;


//The Git tool window, under the editor as IntelliJ IDEA's is: tabs that the Git features give it (the console of what
//git was asked and said, the log, a file's history).  It is hidden until one of them is shown.
//Design page: Docs/ide/design/git.md
class CIDEGitWindow : public CIDEFeature
{
CONSTRUCTABLE(CIDEGitWindow);
DESTRUCTABLE(CIDEGitWindow);
protected:
	Ptr<CTabbedContainer>	mpTabs;
	Ptr<CDockPane>			mpTool;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				CreatePane(SDockPlace* psPlace);
	Ptr<CTabComponent>	AddTab(const char* szName, Ptr<CComponent> pPage, bool bClosable);
	void				RemoveTab(Ptr<CTabComponent> pTab);
	void				ShowTab(Ptr<CTabComponent> pTab);
	bool				IsTabVisible(Ptr<CTabComponent> pTab);
	Ptr<CTabbedContainer>	GetTabs(void) const;
	Ptr<CDockPane>			GetTool(void) const;
};


#endif // __IDE_GIT_WINDOW_H__

