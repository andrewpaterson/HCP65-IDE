/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __INSPECTION_PROFILE_H__
#define __INSPECTION_PROFILE_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/HashMapString.h"
#include "Inspection.h"


class CWorkspaceFileTexts;


//The profile's file, in any folder: a line for each check it turns off (or on again), or gives a tier, under that folder.
#define INSPECTION_PROFILE_FILE	".inspections"


//What a profile's line says of a check.
enum EInspectionState
{
	IPS_Off,
	IPS_On,			//At the check's own tier (CInspection::GetTier).
	IPS_Warning,	//On, its findings warnings whatever its tier,
	IPS_Review,		//or for review.
};


//One line of a profile that names a check.
struct SInspectionProfileLine
{
	CChars				szCheck;
	int32				iLine;	//From 0.
	EInspectionState	eState;
};


typedef CArrayTemplate<SInspectionProfileLine>	CArrayInspectionProfileLines;


//A .inspections file: "UnusedLocal off" a line, or on, warning or review, with comments from a "#" to its line's end.
struct SInspectionProfileFile
{
	CChars							szFile;
	CArrayInspectionProfileLines	asLines;
	CArrayInt						aiWrong;	//The lines that say none of them, from 0.

	void					Init(const char* szFileName);
	void					Kill(void);
	void					Read(const char* szText);
	SInspectionProfileLine*	Find(const char* szCheck);
};


typedef CArrayTemplate<SInspectionProfileFile>	CArrayInspectionProfileFiles;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//Which checks are turned off for which files, and the tier of those that aren't, by the .inspections files of the
//folders over them, as far up as the run's root: the nearest one that names the check decides, and a check none names is
//on, at its own tier.  A folder's file is read once, when a file under it is first asked about.
class CInspectionProfile
{
protected:
	CChars							mszRoot;	//Ends with a separator; empty for all the way up.
	CWorkspaceFileTexts*			mpcTexts;	//Not held.  NULL reads the files from disk.
	CArrayInspectionProfileFiles	masFiles;
	CHashMapString<size>			mcFolders;	//Each folder asked about: its file's index in masFiles, MAX_SIZE for none.

public:
	void					Init(const char* szRoot, CWorkspaceFileTexts* pcTexts);
	void					Kill(void);

	void					AddFolders(const char* szFileName);
	EInspectionState		GetState(const char* szCheck, const char* szFileName);
	bool					IsOn(const char* szCheck, const char* szFileName);
	bool					IsOnAnywhere(const char* szCheck);
	size					NumFiles(void);
	SInspectionProfileFile*	GetFile(size uiIndex);

	static bool				SetLine(const char* szText, const char* szCheck, EInspectionState eState, CChars* pszDest);
	static const char*		GetStateName(EInspectionState eState);
	static EInspectionTier	GetTier(EInspectionState eState, EInspectionTier eOwn);

protected:
	size					FindFolderFile(const char* szFileName, size uiFolder);
	size					GetParentFolder(const char* szFileName, size uiFolder);
};


#endif // __INSPECTION_PROFILE_H__
