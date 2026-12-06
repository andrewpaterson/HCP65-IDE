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
#ifndef __IDE_TODO_PAGE_H__
#define __IDE_TODO_PAGE_H__
#include "BaseLib/ArrayChars.h"
#include "WindowLib/CodeEditor.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/SettingsDialog.h"


class CIDEContent;


//Settings' TODO page, as IntelliJ IDEA's Editor > TODO: the patterns the TODO tool window and the editor look for in
//comments (CIDETodo), a regular expression on each line, case not mattering.  The page says, as they are typed, the
//first that isn't a regular expression; OK keeps those that are, and the editors are coloured again with them.
class CIDETodoPage : public CSettingsPage
{
CONSTRUCTABLE(CIDETodoPage);
DESTRUCTABLE(CIDETodoPage);
protected:
	CIDEContent*		mpcContent;  //Not held.
	Ptr<CDialog>		mpDialog;  //The settings dialog's.
	Ptr<CCodeEditor>	mpPatterns;
	Ptr<CLabel>			mpError;
	Ptr<CGridContainer>	mpBody;

public:
	void			Init(CIDEContent* pcContent, Ptr<CDialog> pDialog);
	void			Class(void) override;
	void			Free(void) override;
	bool			Save(CObjectWriter* pcFile) override;
	bool			Load(CObjectReader* pcFile) override;

	const char*		GetTitle(void) const override;
	Ptr<CComponent>	GetBody(void) const override;
	Ptr<CComponent>	GetFirstEditor(void) const override;
	void			Keep(void) override;
	void			ApplyEdits(const char* szEdits);

protected:
	void			ReadPatterns(CArrayChars* paszDest, CChars* pszError);
	void			TextChanged(void);
};


#endif // __IDE_TODO_PAGE_H__

