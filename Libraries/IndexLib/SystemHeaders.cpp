/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//noinspection IncludeHygiene: the registry calls of the Windows code come from it, and Linux's build has none.
#include "BaseLib/WindowsHeaders.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "SystemHeaders.h"


#ifdef LINUX_GNU
//The Windows SDK and MSVC library headers aren't on Linux; the MinGW ones stand in for them: the C++ library's in the
//folder of the newest MinGW GCC installed, then its C library's, then GCC's own.  GCC's own come last, unlike GCC's
//order: they expect __GNUC__, which the index (being MSVC) doesn't define, and found first their stdarg.h defines
//va_start again differently to the _mingw_stdarg.h it includes.  Last, only those the C library hasn't are found there
//(stdbool.h, the intrinsics), as MSVC's own are.
#define MINGW_GCC_DIRECTORY		"/usr/lib/gcc/x86_64-w64-mingw32"
const char* gaszMinGWIncludeDirectories[] =
{
	"/usr/share/mingw-w64/include",
	NULL
};
const char* gaszMinGWGCCLibraryDirectories[] =
{
	"include/c++",
	"include/c++/x86_64-w64-mingw32",
	NULL
};
const char* gaszMinGWGCCOwnDirectories[] =
{
	"include",
	NULL
};

#endif


//A GCC configuration is read with Linux's headers, where g++ looks for them (% is the newest GCC's version): this
//machine's on Linux, a WSL distribution's on Windows (FindGCCHeaderDirectories).
#define LINUX_GCC_DIRECTORY		"/usr/lib/gcc/x86_64-linux-gnu"
const char* gaszLinuxGCCDirectories[] =
{
	"/usr/include/c++/%",
	"/usr/include/x86_64-linux-gnu/c++/%",
	"/usr/lib/gcc/x86_64-linux-gnu/%/include",
	"/usr/include/x86_64-linux-gnu",
	"/usr/include",
	NULL
};


//////////////////////////////////////////////////////////////////////////
//
// Whether the version folder called szName ("14.29.30133", "10.0.19041.0",
// MinGW's "13-win32") is newer than the one called szOther, NULL for
// none, by its numbers in turn (CompareGCCVersions).  A name that doesn't
// start with a number isn't.  Of one version, MinGW's win32 threads are
// preferred.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNewerVersion(const char* szName, const char* szOther)
{
	int		iCompare;

	if ((szName[0] < '0') || (szName[0] > '9'))
	{
		return false;
	}
	if (szOther == NULL)
	{
		return true;
	}
	iCompare = CompareGCCVersions(szName, szOther);
	if (iCompare != 0)
	{
		return iCompare > 0;
	}
	return (strstr(szName, "win32") != NULL) && (strstr(szOther, "win32") == NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The name of szDirectory's folder with the newest version name that has
// szInside in it ("" for any), set in pszName.  False if it has none
// (before, MinGW's, GCC's and Windows' were each found so).
//
//////////////////////////////////////////////////////////////////////////
static bool FindNewestVersion(const char* szDirectory, const char* szInside, CChars* pszName)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFound;
	CChars		szName;
	CChars		szParent;
	CChars		szPath;
	size		i;

	aszFound.Init();
	szName.Init();
	szParent.Init();
	szPath.Init();
	pszName->Set("");
	if (cFileUtil.IsDirectory(szDirectory))
	{
		cFileUtil.FindAllDirectories(szDirectory, &aszFound);
	}
	for (i = 0; i < aszFound.NumElements(); i++)
	{
		szName.Set("");
		szParent.Set("");
		cFileUtil.SplitPath(aszFound.GetText(i), &szName, &szParent);
		szPath.Set(aszFound.GetText(i));
		szPath.Append('/');
		szPath.Append(szInside);
		if (((szInside[0] == '\0') || cFileUtil.IsDirectory(szPath.Text())) && IsNewerVersion(szName.Text(), pszName->Empty() ? NULL : pszName->Text()))
		{
			pszName->Set(szName);
		}
	}
	szPath.Kill();
	szParent.Kill();
	szName.Kill();
	aszFound.Kill();
	return !pszName->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// The folders paszDirectories names (to NULL), each after szPrefix and
// with a % in it replaced by szVersion, added to paszDest if they are
// there.  False if any isn't (it is logged).  Before, MinGW's, GCC's and
// the Windows SDK's were each added so.
//
//////////////////////////////////////////////////////////////////////////
static bool AddSystemDirectories(const char* szPrefix, const char** paszDirectories, const char* szVersion, CArrayChars* paszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	size		i;
	bool		bFound;

	bFound = true;
	szName.Init();
	for (i = 0; paszDirectories[i] != NULL; i++)
	{
		szName.Set(szPrefix);
		szName.Append(paszDirectories[i]);
		if (szVersion != NULL)
		{
			szName.Replace("%", szVersion);
		}
		if (cFileUtil.IsDirectory(szName.Text()))
		{
			paszDest->Add(szName.Text());
		}
		else
		{
			bFound = false;
			gcLogger.Info2(__METHOD__, " System headers [", szName.Text(), "] aren't there.", NULL);
		}
	}
	szName.Kill();
	return bFound;
}


#ifdef _WIN32
//The folders Visual Studio is installed in, each holding <version>\<edition>\VC\Tools\MSVC\<toolset>.
static const char* gaszVisualStudioDirectories[] = { "C:/Program Files (x86)/Microsoft Visual Studio", "C:/Program Files/Microsoft Visual Studio", NULL };
#define WINDOWS_KITS_INCLUDE_DIRECTORY	"C:/Program Files (x86)/Windows Kits/10/Include"
//The Windows SDK's folders MSVC's INCLUDE has, in its order (after the toolset's own include).
static const char* gaszWindowsKitsDirectories[] = { "ucrt", "shared", "um", NULL };


//////////////////////////////////////////////////////////////////////////
//
// The full path of szDirectory's folder with the newest version name
// that has szInside in it, appended to pszDest.  False if it has none.
//
//////////////////////////////////////////////////////////////////////////
static bool FindNewestVersionDirectory(const char* szDirectory, const char* szInside, CChars* pszDest)
{
	CChars		szNewest;
	bool		bFound;

	szNewest.Init();
	bFound = FindNewestVersion(szDirectory, szInside, &szNewest);
	if (bFound)
	{
		pszDest->Append(szDirectory);
		pszDest->Append('/');
		pszDest->Append(szNewest);
	}
	szNewest.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The newest MSVC toolset's include folder (VC\Tools\MSVC\<toolset>\
// include) of any Visual Studio installed, set in pszDest.  False if
// there is none.
//
//////////////////////////////////////////////////////////////////////////
static bool FindVisualStudioInclude(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszVersions;
	CArrayChars	aszEditions;
	CChars		szTools;
	CChars		szToolset;
	CChars		szNewest;
	CChars		szName;
	CChars		szParent;
	size		i;
	size		j;
	size		k;

	szNewest.Init();
	szName.Init();
	szParent.Init();
	for (i = 0; gaszVisualStudioDirectories[i] != NULL; i++)
	{
		aszVersions.Init();
		if (cFileUtil.IsDirectory(gaszVisualStudioDirectories[i]))
		{
			cFileUtil.FindAllDirectories(gaszVisualStudioDirectories[i], &aszVersions);
		}
		for (j = 0; j < aszVersions.NumElements(); j++)
		{
			aszEditions.Init();
			cFileUtil.FindAllDirectories(aszVersions.GetText(j), &aszEditions);
			for (k = 0; k < aszEditions.NumElements(); k++)
			{
				szTools.Init(aszEditions.GetText(k));
				szTools.Append("/VC/Tools/MSVC");
				szToolset.Init();
				if (FindNewestVersionDirectory(szTools.Text(), "include", &szToolset))
				{
					szName.Set("");
					szParent.Set("");
					cFileUtil.SplitPath(szToolset.Text(), &szName, &szParent);
					if (szNewest.Empty() || IsNewerVersion(szName.Text(), szNewest.Text()))
					{
						szNewest.Set(szName);
						pszDest->Set(szToolset);
						pszDest->Append("/include");
					}
				}
				szToolset.Kill();
				szTools.Kill();
			}
			aszEditions.Kill();
		}
		aszVersions.Kill();
	}
	szParent.Kill();
	szName.Kill();
	szNewest.Kill();
	return !pszDest->Empty();
}
#endif


//////////////////////////////////////////////////////////////////////////
//
// The compiler's own headers on this machine, those that exist, added to
// paszDest; those that don't are logged and the result is false, as
// without them almost nothing can be parsed: MinGW's on Linux, and on
// Windows the newest Visual Studio MSVC toolset's and Windows SDK's, in
// MSVC's INCLUDE order.  For checking, HCP65_IDE_SYSTEM_ROOT is where
// MinGW's are looked for in place of the root folder.
//
//////////////////////////////////////////////////////////////////////////
bool FindSystemHeaderDirectories(CArrayChars* paszDest)
{
	bool		bFound;

	bFound = true;
#ifdef LINUX_GNU
	CChars		szRoot;
	CChars		szPath;
	CChars		szNewest;

	szRoot.Init((getenv("HCP65_IDE_SYSTEM_ROOT") != NULL) ? getenv("HCP65_IDE_SYSTEM_ROOT") : "");
	szPath.Init(szRoot);
	szPath.Append(MINGW_GCC_DIRECTORY);
	szNewest.Init();
	if (FindNewestVersion(szPath.Text(), "", &szNewest))
	{
		szPath.Append('/');
		szPath.Append(szNewest);
		szPath.Append('/');
		bFound &= AddSystemDirectories(szPath.Text(), gaszMinGWGCCLibraryDirectories, NULL, paszDest);
	}
	else
	{
		bFound = false;
		gcLogger.Info2(__METHOD__, " No MinGW GCC is in [", szPath.Text(), "].", NULL);
	}
	bFound &= AddSystemDirectories(szRoot.Text(), gaszMinGWIncludeDirectories, NULL, paszDest);
	if (!szNewest.Empty())
	{
		bFound &= AddSystemDirectories(szPath.Text(), gaszMinGWGCCOwnDirectories, NULL, paszDest);
	}
	szNewest.Kill();
	szPath.Kill();
	szRoot.Kill();
#endif
#ifdef _WIN32
	//As MSVC's INCLUDE has them: the toolset's own headers, then the Windows SDK's.
	CChars		szInclude;
	CChars		szKits;

	szInclude.Init();
	if (FindVisualStudioInclude(&szInclude))
	{
		szInclude.Replace('\\', '/');
		paszDest->Add(szInclude.Text());
	}
	else
	{
		bFound = false;
		gcLogger.Info2(__METHOD__, " No Visual Studio MSVC toolset was found.", NULL);
	}
	szInclude.Kill();

	szKits.Init();
	if (FindNewestVersionDirectory(WINDOWS_KITS_INCLUDE_DIRECTORY, "ucrt", &szKits))
	{
		szKits.Replace('\\', '/');
		szKits.Append('/');
		bFound &= AddSystemDirectories(szKits.Text(), gaszWindowsKitsDirectories, NULL, paszDest);
	}
	else
	{
		bFound = false;
		gcLogger.Info2(__METHOD__, " No Windows SDK is in [", WINDOWS_KITS_INCLUDE_DIRECTORY, "].", NULL);
	}
	szKits.Kill();
#endif
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// GCC versions' folders' names compared by their numbers, each in turn
// (4.10 is newer than 4.9.2, 13 than 9): <0, 0 or >0.
//
//////////////////////////////////////////////////////////////////////////
int CompareGCCVersions(const char* szLeft, const char* szRight)
{
	long	lLeft;
	long	lRight;
	char*	szEnd;

	while ((*szLeft != '\0') || (*szRight != '\0'))
	{
		lLeft = strtol(szLeft, &szEnd, 10);
		szLeft = szEnd;
		lRight = strtol(szRight, &szEnd, 10);
		szRight = szEnd;
		if (lLeft != lRight)
		{
			return (lLeft < lRight) ? -1 : 1;
		}
		if ((*szLeft != '.') || (*szRight != '.'))
		{
			return (*szLeft == '.') ? 1 : (*szRight == '.') ? -1 : 0;
		}
		szLeft++;
		szRight++;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The folders of Linux's GCC headers under szRoot ("" for this machine's
// root folder), as FindGCCHeaderDirectories finds them; false if GCC
// isn't there or one of them isn't.
//
//////////////////////////////////////////////////////////////////////////
static bool FindGCCHeaderDirectoriesIn(const char* szRoot, CArrayChars* paszDest)
{
	CChars		szPath;
	CChars		szNewest;  //The newest version's folder's name.
	bool		bFound;

	//The folder of the newest version, by its numbers (13 over 9, 4.10 over 4.9.2), named as it is (before, the folder
	//was made from the first number, so 4.9.2's was 4).
	szPath.Init(szRoot);
	szPath.Append(LINUX_GCC_DIRECTORY);
	szNewest.Init();
	bFound = FindNewestVersion(szPath.Text(), "", &szNewest);
	if (bFound)
	{
		bFound = AddSystemDirectories(szRoot, gaszLinuxGCCDirectories, szNewest.Text(), paszDest);
	}
	szNewest.Kill();
	szPath.Kill();
	return bFound;
}


#ifdef _WIN32
#pragma comment(lib, "advapi32.lib")
//Where WSL keeps its distributions: a key for each, named by its GUID, with its DistributionName, and the default's
//GUID in DefaultDistribution.
#define WSL_DISTRIBUTIONS_KEY	"Software\\Microsoft\\Windows\\CurrentVersion\\Lxss"
//A distribution's files, by its name.  \\wsl$ fails at once when WSL can't start; \\wsl.localhost takes ten seconds.
//Written with backslashes: BaseLib takes a path that starts with // for a relative one on Windows.
#define WSL_ROOT				"\\\\wsl$\\"


//////////////////////////////////////////////////////////////////////////
//
// The string value szValue of the registry key hKey, set in pszDest.
// False if it has none.
//
//////////////////////////////////////////////////////////////////////////
static bool GetRegistryString(HKEY hKey, const char* szValue, CChars* pszDest)
{
	char	szText[MAX_PATH];
	DWORD	uiType;
	DWORD	uiLength;

	uiLength = sizeof(szText) - 1;
	if ((RegQueryValueExA(hKey, szValue, NULL, &uiType, (BYTE*)szText, &uiLength) != ERROR_SUCCESS) || (uiType != REG_SZ))
	{
		return false;
	}
	szText[uiLength] = '\0';
	pszDest->Set(szText);
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the user's WSL distributions ("Ubuntu"), the default
// first, added to paszDest.
//
//////////////////////////////////////////////////////////////////////////
static void FindWSLDistributions(CArrayChars* paszDest)
{
	HKEY	hKey;
	HKEY	hDistribution;
	char	szGUID[MAX_PATH];
	DWORD	uiLength;
	DWORD	uiIndex;
	CChars		szDefault;		//The default's GUID,
	CChars		szDefaultName;	//and its name.
	CChars		szName;
	CArrayChars	aszOthers;
	size		i;

	if (RegOpenKeyExA(HKEY_CURRENT_USER, WSL_DISTRIBUTIONS_KEY, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
	{
		return;
	}
	szDefault.Init();
	GetRegistryString(hKey, "DefaultDistribution", &szDefault);
	szDefaultName.Init();
	szName.Init();
	aszOthers.Init();
	for (uiIndex = 0;; uiIndex++)
	{
		uiLength = sizeof(szGUID);
		if (RegEnumKeyExA(hKey, uiIndex, szGUID, &uiLength, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
		{
			break;
		}
		if (RegOpenKeyExA(hKey, szGUID, 0, KEY_READ, &hDistribution) == ERROR_SUCCESS)
		{
			if (GetRegistryString(hDistribution, "DistributionName", &szName))
			{
				if (szDefault.EqualsIgnoreCase(szGUID))
				{
					szDefaultName.Set(szName);
				}
				else
				{
					aszOthers.Add(szName.Text());
				}
			}
			RegCloseKey(hDistribution);
		}
	}
	if (!szDefaultName.Empty())
	{
		paszDest->Add(szDefaultName.Text());
	}
	for (i = 0; i < aszOthers.NumElements(); i++)
	{
		paszDest->Add(aszOthers.GetText(i));
	}
	aszOthers.Kill();
	szName.Kill();
	szDefaultName.Kill();
	szDefault.Kill();
	RegCloseKey(hKey);
}
#endif


//////////////////////////////////////////////////////////////////////////
//
// GCC's own headers for Linux, added to paszDest in g++'s order: the
// newest GCC's C++ library, GCC's own, then the C library's.  On Linux
// they are this machine's; on Windows those of the first WSL distribution
// (the default first) that has GCC, read through \\wsl$ (its files are
// only there while WSL runs; reading them starts it).  False if GCC isn't
// found or one of them isn't.  HCP65_IDE_SYSTEM_ROOT is where they are
// looked for in place of the root folder, on either.
//
//////////////////////////////////////////////////////////////////////////
bool FindGCCHeaderDirectories(CArrayChars* paszDest)
{
	const char*		szRoot;

	szRoot = getenv("HCP65_IDE_SYSTEM_ROOT");
	if (szRoot != NULL)
	{
		return FindGCCHeaderDirectoriesIn(szRoot, paszDest);
	}
#ifdef _WIN32
	CArrayChars		aszDistributions;
	CArrayChars		aszFound;
	CFileUtil		cFileUtil;
	CChars			szDistributionRoot;
	CChars			szPath;
	bool			bFound;
	size			i;
	size			j;

	bFound = false;
	aszDistributions.Init();
	FindWSLDistributions(&aszDistributions);
	szDistributionRoot.Init();
	szPath.Init();
	for (i = 0; i < aszDistributions.NumElements(); i++)
	{
		szDistributionRoot.Set(WSL_ROOT);
		szDistributionRoot.Append(aszDistributions.GetText(i));
		szPath.Set(szDistributionRoot);
		szPath.Append(LINUX_GCC_DIRECTORY);
		szPath.Replace('/', '\\');
		if (cFileUtil.IsDirectory(szPath.Text()))
		{
			//Its folders with backslashes all through, so each is a network path (\\wsl$\Ubuntu\usr\include).
			aszFound.Init();
			bFound = FindGCCHeaderDirectoriesIn(szDistributionRoot.Text(), &aszFound);
			for (j = 0; j < aszFound.NumElements(); j++)
			{
				szPath.Set(aszFound.GetText(j));
				szPath.Replace('/', '\\');
				paszDest->Add(szPath.Text());
			}
			aszFound.Kill();
			break;
		}
		gcLogger.Info2(__METHOD__, " The WSL distribution [", aszDistributions.GetText(i), "] has no GCC in [", szPath.Text(), "].", NULL);
	}
	if (aszDistributions.NumElements() == 0)
	{
		gcLogger.Info2(__METHOD__, " No WSL distribution is installed.", NULL);
	}
	szPath.Kill();
	szDistributionRoot.Kill();
	aszDistributions.Kill();
	return bFound;
#else
	return FindGCCHeaderDirectoriesIn("", paszDest);
#endif
}
