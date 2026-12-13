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
#ifndef __IDE_SOLUTION_PAGE_H__
#define __IDE_SOLUTION_PAGE_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/SettingsDialog.h"
#include "WindowLib/TextField.h"


class CIDEContent;


//Settings' Solution page: a solution's settings, kept in its .hcp65solution beside its .sln and committed with it
//(SSolutionSettings; IncludesPlan.txt B3, B4).  The drop-down chooses which of the open solutions, the startup one
//first; the fields below are the chosen one's: its test data, which Optimise #includes and the #include hygiene
//inspection leave as it is, and its exported headers, whose #includes are what they give their includers.  Each is
//a list of files, ; between, relative to the solution's folder.  Below them, the #includes Optimise #includes found
//needed (RefactoringGapsPlan.txt C3, question 10): "File>Include" entries, ; between, which the command writes and the
//inspection leaves out, shown so that one can be taken out or put in by hand.  OK writes each solution's that changed.
//Design page: Docs/ide/design/refactoring.md
class CIDESolutionPage : public CSettingsPage
{
CONSTRUCTABLE(CIDESolutionPage);
DESTRUCTABLE(CIDESolutionPage);
protected:
	CIDEContent*		mpcContent;  //Not held.
	Ptr<CDialog>		mpDialog;  //The settings dialog's.
	Ptr<CComboBox>		mpSolution;
	Ptr<CTextField>		mpTestData;
	Ptr<CTextField>		mpExported;
	Ptr<CTextField>		mpNeeded;
	Ptr<CForm>			mpBody;
	CArrayInt			maiSolutions;	//The workspace's solution each item of the drop-down is,
	CArrayChars			maszTestData;	//its test data and exported headers as the page has them,
	CArrayChars			maszExported;
	CArrayChars			maszNeeded;		//and the #includes found needed;
	CArrayChars			maszWasTestData;	//and as its .hcp65solution has them.
	CArrayChars			maszWasExported;
	CArrayChars			maszWasNeeded;
	int32				miShown;		//The item whose settings the fields show, -1 for none.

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
	void			SolutionChanged(void);
	void			TakeFields(void);
	void			ShowFields(void);
};


#endif // __IDE_SOLUTION_PAGE_H__
