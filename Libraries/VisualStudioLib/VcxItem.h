/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VisualStudioLib

Codaphela VisualStudioLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VisualStudioLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VisualStudioLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __VCX_ITEM_H__
#define __VCX_ITEM_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"


//The kinds of item a Visual Studio C++ project lists, by the element they are in.
enum EVcxItemType
{
	VIT_ClCompile,
	VIT_ClInclude,
	VIT_None,
	VIT_Text,
	VIT_Image,
	VIT_ResourceCompile,
	VIT_Natvis,
	VIT_CustomBuild,
	VIT_Other,
};


//A file in a project: <ClCompile Include="Source\Main.cpp" />.  Its filter is the folder Solution Explorer shows it in,
//from the .vcxproj.filters file (empty if it is in none).  Its ExcludedFromBuild elements say which configurations
//leave it out of a build, or keep it in one whose item definitions leave its kind out: each for the configuration its
//Condition names, or for every configuration ("") with none.  Its full path, in the case of the file on disk, is found
//once, when the project is read, and kept when it is read again after a change to its items if its Include is the
//same, as the IDE asks it many times after each change to a workspace and each look up asks the disk for every
//directory on the way (ResolveVcxPath); a file whose case is changed on disk keeps the case it had until the project is
//opened again.
class CVcxItem
{
protected:
	EVcxItemType	meType;
	CChars			mszElement;
	CChars			mszInclude;
	CChars			mszFullPath;
	CChars			mszFilter;
	CArrayChars		maszExcluded;
	CArrayChars		maszNotExcluded;

public:
	void				Init(const char* szElement, const char* szInclude, const char* szDirectory, CVcxItem* pcBefore = NULL);
	void				Kill(void);

	EVcxItemType		GetType(void) const;
	const char*			GetElement(void) const;
	const char*			GetInclude(void) const;
	const char*			GetFullPath(void) const;
	const char*			GetFilter(void) const;
	void				SetFilter(const char* szFilter);
	void				SetExcludedFromBuild(const char* szConfiguration, bool bExcluded);
	bool				GetExcludedFromBuild(const char* szConfiguration, bool* pbExcluded);
	const char*			GetFileName(void) const;
	bool				Is(const char* szElement, const char* szInclude);

	static EVcxItemType	TypeOf(const char* szElement);
};


typedef CArrayTemplate<CVcxItem>	CArrayVcxItem;


#endif // __VCX_ITEM_H__

