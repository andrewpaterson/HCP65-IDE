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
#ifndef __IDE_PROFILE_FILE_H__
#define __IDE_PROFILE_FILE_H__
#include "BaseLib/Chars.h"
#include "InspectionLib/InspectionProfile.h"


class CIDEContent;


//The .inspections file that Disable Inspection, Set Severity and Settings' Inspections page change: the one in the folder Analyse
//Solution names its files from, the first solution's repository or its own folder.  It is read as its editor has it if
//it is open, and changed there too, as one edit that is then saved.  InspectionLib's CInspectionProfile reads the lines
//and puts them in (SetLine), and is what a run asks; the files of the folders under it aren't changed by the IDE.
//Design page: Docs/ide/design/analysis.md
class CIDEProfileFile
{
protected:
	CIDEContent*	mpcContent;  //Not held.
	CChars			mszRoot;  //Ends with a separator; empty if no solution is open.
	CChars			mszFile;
	CChars			mszText;  //As it was read, with the lines set since.
	bool			mbChanged;

public:
	void				Init(CIDEContent* pcContent);
	void				Kill(void);

	bool				HasFile(void);
	const char*			GetRoot(void);
	EInspectionState	GetState(const char* szCheck);
	void				Set(const char* szCheck, EInspectionState eState);
	bool				IsChanged(void);
	bool				Write(void);
};


#endif // __IDE_PROFILE_FILE_H__

