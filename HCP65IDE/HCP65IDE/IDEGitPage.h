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
#ifndef __IDE_GIT_PAGE_H__
#define __IDE_GIT_PAGE_H__
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Label.h"
#include "WindowLib/SettingsDialog.h"


class CIDEContent;


//Settings' Git page: whether Update Project merges a remote's commits or rebases onto them (CIDEGitUpdate).  OK keeps
//it, and it is written with the IDE's settings.
class CIDEGitPage : public CSettingsPage
{
CONSTRUCTABLE(CIDEGitPage);
DESTRUCTABLE(CIDEGitPage);
protected:
	CIDEContent*		mpcContent;  //Not held.
	Ptr<CComboBox>		mpUpdate;  //Its items are in EIDEGitUpdateMethod's order.
	Ptr<CForm>			mpBody;

public:
	void			Init(CIDEContent* pcContent, Ptr<CDialog> pDialog);
	void			Class(void) override;
	void			Free(void) override;

	const char*		GetTitle(void) const override;
	Ptr<CComponent>	GetBody(void) const override;
	Ptr<CComponent>	GetFirstEditor(void) const override;
	void			Keep(void) override;
	void			ApplyEdits(const char* szEdits);
};


#endif // __IDE_GIT_PAGE_H__
