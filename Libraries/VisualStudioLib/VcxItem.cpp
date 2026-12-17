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
#include "BaseLib/StringHelper.h"
#include "VcxPath.h"
#include "VcxItem.h"


//////////////////////////////////////////////////////////////////////////
//
// An item of a project in szDirectory: its full path is found now, or
// is pcBefore's, the same item as it was before the project was read
// again (CVcxProject::ReadAgain).
//
//////////////////////////////////////////////////////////////////////////
void CVcxItem::Init(const char* szElement, const char* szInclude, const char* szDirectory, CVcxItem* pcBefore)
{
	meType = TypeOf(szElement);
	mszElement.Init(szElement);
	mszInclude.Init(szInclude);
	mszFullPath.Init();
	if (pcBefore)
	{
		mszFullPath.Append(pcBefore->GetFullPath());
	}
	else
	{
		ResolveVcxPath(szDirectory, szInclude, &mszFullPath);
	}
	mszFilter.Init();
	maszExcluded.Init();
	maszNotExcluded.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVcxItem::Kill(void)
{
	maszNotExcluded.Kill();
	maszExcluded.Kill();
	mszFilter.Kill();
	mszFullPath.Kill();
	mszInclude.Kill();
	mszElement.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An <ExcludedFromBuild> of the item: for szConfiguration, or for every
// configuration if it is "".
//
//////////////////////////////////////////////////////////////////////////
void CVcxItem::SetExcludedFromBuild(const char* szConfiguration, bool bExcluded)
{
	(bExcluded ? &maszExcluded : &maszNotExcluded)->Add(szConfiguration);
}


//////////////////////////////////////////////////////////////////////////
//
// What the item says of a build of szConfiguration: what it says for that
// configuration, else what it says for every one.  False if it says
// nothing (its kind's item definition then decides).
//
//////////////////////////////////////////////////////////////////////////
bool CVcxItem::GetExcludedFromBuild(const char* szConfiguration, bool* pbExcluded)
{
	const char*	aszNames[2] = { szConfiguration, "" };
	int			i;

	for (i = 0; i < 2; i++)
	{
		if (maszExcluded.Contains(aszNames[i]) || maszNotExcluded.Contains(aszNames[i]))
		{
			*pbExcluded = maszExcluded.Contains(aszNames[i]);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EVcxItemType CVcxItem::TypeOf(const char* szElement)
{
	if (StringCompare(szElement, "ClCompile") == 0)
	{
		return VIT_ClCompile;
	}
	else if (StringCompare(szElement, "ClInclude") == 0)
	{
		return VIT_ClInclude;
	}
	else if (StringCompare(szElement, "None") == 0)
	{
		return VIT_None;
	}
	else if (StringCompare(szElement, "Text") == 0)
	{
		return VIT_Text;
	}
	else if (StringCompare(szElement, "Image") == 0)
	{
		return VIT_Image;
	}
	else if (StringCompare(szElement, "ResourceCompile") == 0)
	{
		return VIT_ResourceCompile;
	}
	else if (StringCompare(szElement, "Natvis") == 0)
	{
		return VIT_Natvis;
	}
	else if (StringCompare(szElement, "CustomBuild") == 0)
	{
		return VIT_CustomBuild;
	}
	return VIT_Other;
}


//////////////////////////////////////////////////////////////////////////
//
// The last part of the item's path: its file's name.
//
//////////////////////////////////////////////////////////////////////////
const char* CVcxItem::GetFileName(void) const
{
	const char*	szInclude;
	const char*	szSlash;
	const char*	szBackslash;

	szInclude = mszInclude.Text();
	szSlash = strrchr(szInclude, '/');
	szBackslash = strrchr(szInclude, '\\');
	if ((szBackslash != NULL) && ((szSlash == NULL) || (szBackslash > szSlash)))
	{
		szSlash = szBackslash;
	}
	return (szSlash != NULL) ? szSlash + 1 : szInclude;
}


//////////////////////////////////////////////////////////////////////////
//
// The same element and the same path, whatever the case of the path
// (Windows paths aren't case sensitive).
//
//////////////////////////////////////////////////////////////////////////
bool CVcxItem::Is(const char* szElement, const char* szInclude)
{
	return mszElement.Equals(szElement) && (StringInsensitiveCompare(mszInclude.Text(), szInclude) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVcxItem::SetFilter(const char* szFilter)
{
	mszFilter.Set(szFilter);
}


EVcxItemType CVcxItem::GetType(void) const { return meType; }
const char* CVcxItem::GetElement(void) const { return mszElement.Text(); }
const char* CVcxItem::GetInclude(void) const { return mszInclude.Text(); }
const char* CVcxItem::GetFullPath(void) const { return mszFullPath.Text(); }
const char* CVcxItem::GetFilter(void) const { return mszFilter.Text(); }

