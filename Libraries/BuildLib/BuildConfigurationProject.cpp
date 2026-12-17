/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BuildLib

Codaphela BuildLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BuildLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BuildLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "VisualStudioLib/VcxConfiguration.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "BuildConfiguration.h"


//What a project says in its .vcxproj for an HCP65 configuration, each a setting of a
//tool as MSVC's are of ClCompile and Link:
//
//  <ItemDefinitionGroup Condition="'$(Platform)'=='HCP65C816'">
//    <HCP65Compile>
//      <NoFloats>true</NoFloats>
//    </HCP65Compile>
//    <HCP65Link>
//      <Executable>modplay.exe</Executable>
//      <Entry>UserStart</Entry>
//      <Limit>0x200000</Limit>
//      <Symbols>UserHeapSize=0x180000</Symbols>
//    </HCP65Link>
//  </ItemDefinitionGroup>
//
//HCP65Compile's settings are named as CBuildConfiguration's comment names them.  Those of the whole program
//are read from the startup project's group; those about one project's code (gaszOwnOptions) from each project's
//own, the startup project's being what a project that says nothing has.  HCP65Link is the startup project's: one of Executable, Module or Image names the file
//linked, with Entry and Limit, an executable's Symbols (Name=Value;...), and an image's Size, Fill, Load, Text,
//Regions (Start-End@Offset;...) and HexFile.  A setting a project hasn't is as the configuration had it.
#define HCP65_COMPILE	"HCP65Compile."
#define HCP65_LINK		"HCP65Link."

static const char* gaszOwnOptions[] = { "Debug", "Unoptimised", "WarnMissingOverride", "WarnStringToPointer", "WarnNarrowing", "MultiWordCasts", "CConversions", NULL };


//////////////////////////////////////////////////////////////////////////
//
// A tool's setting in the configuration, NULL if it hasn't it or it is
// empty.
//
//////////////////////////////////////////////////////////////////////////
static char* GetSetting(CVcxConfiguration* pcConfiguration, const char* szTool, const char* szName)
{
	CChars	szProperty;
	char*	szValue;

	szProperty.Init(szTool);
	szProperty.Append(szName);
	szValue = pcConfiguration->GetProperty(szProperty.Text());
	szProperty.Kill();
	return (szValue && (szValue[0] != '\0')) ? szValue : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A true or false setting: false, and *pbValue as it was, if the
// configuration hasn't it.
//
//////////////////////////////////////////////////////////////////////////
static bool GetBoolean(CVcxConfiguration* pcConfiguration, const char* szName, bool* pbValue)
{
	char*	szValue;

	szValue = GetSetting(pcConfiguration, HCP65_COMPILE, szName);
	if (szValue == NULL)
	{
		return false;
	}
	*pbValue = StringInsensitiveCompare(szValue, "true") == 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A number, in hexadecimal (0x) or decimal, that fits 32 bits: all of
// szText to cEnd (or its end).  False if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
static bool ParseNumber(const char* szText, char cEnd, int64 iMaximum, int64* piValue, const char** pszAfter)
{
	char*		szEnd;
	long long	lli;

	lli = strtoll(szText, &szEnd, 0);
	if ((szEnd == szText) || ((*szEnd != cEnd) && (*szEnd != '\0')) || (lli < 0) || (lli > iMaximum))
	{
		return false;
	}
	*piValue = (int64)lli;
	if (pszAfter)
	{
		*pszAfter = (*szEnd != '\0') ? szEnd + 1 : szEnd;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An HCP65Link number: uiDefault if the configuration hasn't it.  False
// if it has and it isn't one.
//
//////////////////////////////////////////////////////////////////////////
static bool GetNumber(CVcxConfiguration* pcConfiguration, const char* szName, uint32 uiDefault, uint32* puiValue)
{
	char*	szValue;
	int64	iValue;

	*puiValue = uiDefault;
	szValue = GetSetting(pcConfiguration, HCP65_LINK, szName);
	if (szValue == NULL)
	{
		return true;
	}
	if (!ParseNumber(szValue, '\0', 0xFFFFFFFFLL, &iValue, NULL))
	{
		return false;
	}
	*puiValue = (uint32)iValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes from the startup project's configuration what it says of the
// whole program: HCP65Compile's NoFloats, MathTables, PreferSize,
// Exceptions, KeepUnusedObjects, StubMissing and UseProfile, and what HCP65Link links
// it into.  Its own options (ReadOwnOptions) become the program's too:
// they are what the runtime and a project that says nothing of its own
// are compiled with.  What it doesn't say is left as it is.  False, with
// the setting that is wrong in pszError, if HCP65Link can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::ReadProject(CVcxConfiguration* pcConfiguration, CChars* pszError)
{
	bool	bValue;

	if (!IsHCP65() || (pcConfiguration == NULL))
	{
		return true;
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_NO_FLOATS, &bValue))
	{
		SetNoFloats(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_MATH_TABLES, &bValue))
	{
		SetMathTables(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_PREFER_SIZE, &bValue))
	{
		SetPreferSize(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_EXCEPTIONS, &bValue))
	{
		SetExceptions(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_KEEP_UNUSED_OBJECTS, &bValue))
	{
		SetKeepUnusedObjects(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_STUB_MISSING, &bValue))
	{
		SetStubMissing(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_DEBUG, &bValue))
	{
		SetDebug(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_USE_PROFILE, &bValue))
	{
		SetUseProfile(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_WARN_MISSING_OVERRIDE, &bValue))
	{
		SetWarnMissingOverride(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_WARN_STRING_TO_POINTER, &bValue))
	{
		SetWarnStringToPointer(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_WARN_NARROWING, &bValue))
	{
		SetWarnNarrowing(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_MULTI_WORD_CASTS, &bValue))
	{
		SetMultiWordCasts(bValue);
	}
	if (GetBoolean(pcConfiguration, BUILD_CONFIGURATION_C_CONVERSIONS, &bValue))
	{
		SetCConversions(bValue);
	}
	return ReadProjectLink(pcConfiguration, pszError);
}


//////////////////////////////////////////////////////////////////////////
//
// The names in szNames, separated by semicolons, added to paszNames.
//
//////////////////////////////////////////////////////////////////////////
static void SplitNames(const char* szNames, CArrayChars* paszNames)
{
	CChars		szAll;
	CArrayChars	aszParts;
	size		i;

	szAll.Init(szNames);
	aszParts.Init();
	szAll.Split(&aszParts, ';');
	for (i = 0; i < aszParts.NumElements(); i++)
	{
		if (aszParts.GetText(i)[0] != '\0')
		{
			paszNames->Add(aszParts.GetText(i));
		}
	}
	aszParts.Kill();
	szAll.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image's late code (CAsm65Image::SetLate) from HCP65Link's LateFile,
// LateRegion (Start-End) and LateEntries (separated by semicolons): all
// three or none.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadLate(CVcxConfiguration* pcConfiguration, CAsm65Image* pcImage, CChars* pszError)
{
	char*		szFile;
	char*		szRegion;
	char*		szEntries;
	const char*	sz;
	int64		iStart;
	int64		iEnd;
	CArrayChars	aszEntries;
	size		i;
	bool		bResult;

	szFile = GetSetting(pcConfiguration, HCP65_LINK, "LateFile");
	szRegion = GetSetting(pcConfiguration, HCP65_LINK, "LateRegion");
	szEntries = GetSetting(pcConfiguration, HCP65_LINK, "LateEntries");
	if (!szFile && !szRegion && !szEntries)
	{
		return true;
	}
	bResult = szFile && szRegion && szEntries && (szFile[0] != '\0') && ParseNumber(szRegion, '-', 0xFFFFFFFFLL, &iStart, &sz) && ParseNumber(sz, '\0', 0xFFFFFFFFLL, &iEnd, NULL) && (iEnd > iStart);
	if (!bResult)
	{
		pszError->Set("HCP65Link's LateFile, LateRegion (Start-End) and LateEntries go together.");
		return false;
	}
	pcImage->SetLate(szFile, (uint32)iStart, (uint32)iEnd);
	aszEntries.Init();
	SplitNames(szEntries, &aszEntries);
	for (i = 0; i < aszEntries.NumElements(); i++)
	{
		pcImage->AddLateEntry(aszEntries.GetText(i));
	}
	bResult = aszEntries.NumElements() > 0;
	aszEntries.Kill();
	if (!bResult)
	{
		pszError->Set("HCP65Link's LateEntries names no entry.");
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// An image's seldom code (CAsm65Image::SetSeldom) from HCP65Link's
// SeldomFile and SeldomEntries (separated by semicolons), which go
// together, and SeldomForbidden, which needs them.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadSeldom(CVcxConfiguration* pcConfiguration, CAsm65Image* pcImage, CChars* pszError)
{
	char*		szFile;
	char*		szEntries;
	char*		szForbidden;
	CArrayChars	aszNames;
	size		i;
	bool		bResult;

	szFile = GetSetting(pcConfiguration, HCP65_LINK, "SeldomFile");
	szEntries = GetSetting(pcConfiguration, HCP65_LINK, "SeldomEntries");
	szForbidden = GetSetting(pcConfiguration, HCP65_LINK, "SeldomForbidden");
	if (!szFile && !szEntries && !szForbidden)
	{
		return true;
	}
	aszNames.Init();
	if (szEntries)
	{
		SplitNames(szEntries, &aszNames);
	}
	bResult = szFile && (szFile[0] != '\0') && (aszNames.NumElements() > 0);
	if (!bResult)
	{
		aszNames.Kill();
		pszError->Set("HCP65Link's SeldomFile and SeldomEntries go together, and SeldomForbidden needs them.");
		return false;
	}
	pcImage->SetSeldom(szFile);
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		pcImage->AddSeldomEntry(aszNames.GetText(i));
	}
	aszNames.Kill();
	if (szForbidden)
	{
		aszNames.Init();
		SplitNames(szForbidden, &aszNames);
		for (i = 0; i < aszNames.NumElements(); i++)
		{
			pcImage->AddSeldomForbidden(aszNames.GetText(i));
		}
		aszNames.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the project's HCP65Link links the program into, in place of what
// the configuration had; nothing changes if it names no file.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::ReadProjectLink(CVcxConfiguration* pcConfiguration, CChars* pszError)
{
	CAsm65Executable*	pcExecutable;
	CAsm65Image*		pcImage;
	char*				szExecutable;
	char*				szModule;
	char*				szCoprocessor;
	char*				szImage;
	char*				szHex;
	char*				szEntry;
	char*				szList;
	const char*			sz;
	const char*			szEquals;
	CChars				szName;
	uint32				uiLimit;
	uint32				uiSize;
	uint32				uiFill;
	uint32				uiLoad;
	uint32				uiText;
	int64				iStart;
	int64				iEnd;
	int64				iOffset;
	bool				bResult;

	szExecutable = GetSetting(pcConfiguration, HCP65_LINK, BUILD_CONFIGURATION_EXECUTABLE);
	szModule = GetSetting(pcConfiguration, HCP65_LINK, BUILD_CONFIGURATION_MODULE);
	szCoprocessor = GetSetting(pcConfiguration, HCP65_LINK, BUILD_CONFIGURATION_COPROCESSOR);
	szImage = GetSetting(pcConfiguration, HCP65_LINK, BUILD_CONFIGURATION_IMAGE);
	if (!szExecutable && !szModule && !szCoprocessor && !szImage)
	{
		return true;
	}
	if (((szExecutable != NULL) + (szModule != NULL) + (szCoprocessor != NULL) + (szImage != NULL)) != 1)
	{
		pszError->Set("HCP65Link names more than one of Executable, Module, Coprocessor and Image.");
		return false;
	}

	szEntry = GetSetting(pcConfiguration, HCP65_LINK, "Entry");
	bResult = GetNumber(pcConfiguration, "Limit", 0, &uiLimit);
	if (!bResult)
	{
		pszError->Set("HCP65Link's Limit isn't a number.");
	}
	else if (szImage)
	{
		bResult = GetNumber(pcConfiguration, "Size", 0, &uiSize) && GetNumber(pcConfiguration, "Fill", 0, &uiFill) && (uiFill <= 0xFF) && GetNumber(pcConfiguration, "Load", 0, &uiLoad) && GetNumber(pcConfiguration, "Text", 0, &uiText) && (uiSize != 0);
		if (!bResult)
		{
			pszError->Set("HCP65Link's Image needs a Size, and its Size, Fill, Load and Text are numbers.");
			return false;
		}
		pcImage = SetImage(szImage, uiSize, (uint8)uiFill, uiLimit, uiLoad);
		pcImage->SetText(uiText);
		szHex = GetSetting(pcConfiguration, HCP65_LINK, "HexFile");
		if (szHex)
		{
			pcImage->SetHex(szHex);
		}
		szList = GetSetting(pcConfiguration, HCP65_LINK, "Regions");
		for (sz = szList; bResult && sz && (*sz != '\0'); )
		{
			bResult = ParseNumber(sz, '-', 0xFFFFFFFFLL, &iStart, &sz) && ParseNumber(sz, '@', 0xFFFFFFFFLL, &iEnd, &sz) && ParseNumber(sz, ';', 0xFFFFFFFFLL, &iOffset, &sz);
			if (bResult)
			{
				pcImage->AddRegion((uint32)iStart, (uint32)iEnd, (uint32)iOffset);
			}
		}
		if (!bResult)
		{
			pszError->Set("HCP65Link's Regions are Start-End@Offset, separated by semicolons.");
		}
		else
		{
			bResult = ReadLate(pcConfiguration, pcImage, pszError) && ReadSeldom(pcConfiguration, pcImage, pszError);
		}
	}
	else if (szEntry == NULL)
	{
		bResult = false;
		pszError->Set("HCP65Link's Executable, Module or Coprocessor needs an Entry.");
	}
	else if (szModule)
	{
		SetModule(szModule, szEntry, uiLimit);
	}
	else if (szCoprocessor)
	{
		SetCoprocessor(szCoprocessor, szEntry, uiLimit);
	}
	else
	{
		pcExecutable = SetExecutable(szExecutable, szEntry, uiLimit);
		szList = GetSetting(pcConfiguration, HCP65_LINK, "Symbols");
		for (sz = szList; bResult && sz && (*sz != '\0'); )
		{
			szEquals = strchr(sz, '=');
			bResult = (szEquals != NULL) && (szEquals != sz);
			if (bResult)
			{
				szName.Init();
				szName.Append(sz, (size)(szEquals - sz));
				bResult = ParseNumber(szEquals + 1, ';', 0x7FFFFFFFFFFFFFFFLL, &iStart, &sz);
				if (bResult)
				{
					pcExecutable->AddSymbol(szName.Text(), iStart);
				}
				szName.Kill();
			}
		}
		if (!bResult)
		{
			pszError->Set("HCP65Link's Symbols are Name=Value, separated by semicolons.");
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What a project's configuration says of its own code, added to
// paszOptions as "Name=true" or "Name=false", those it says: Debug,
// Unoptimised, WarnMissingOverride, WarnStringToPointer, WarnNarrowing,
// MultiWordCasts and CConversions.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::ReadOwnOptions(CVcxConfiguration* pcConfiguration, CArrayChars* paszOptions)
{
	CChars	szOption;
	bool	bValue;
	size	i;

	for (i = 0; gaszOwnOptions[i] != NULL; i++)
	{
		if (GetBoolean(pcConfiguration, gaszOwnOptions[i], &bValue))
		{
			szOption.Init(gaszOwnOptions[i]);
			szOption.Append(bValue ? "=true" : "=false");
			paszOptions->Add(szOption.Text());
			szOption.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of a project's own options (ReadOwnOptions' "Debug=true") set in
// pcOptions, or for Unoptimised in *pbUnoptimised.  False if it isn't
// one.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::SetOwnOption(const char* szOption, CCPPCompileOptions* pcOptions, bool* pbUnoptimised)
{
	const char*	szEquals;
	size		uiLength;
	bool		bValue;

	szEquals = strchr(szOption, '=');
	if ((szEquals == NULL) || ((StringCompare(szEquals + 1, "true") != 0) && (StringCompare(szEquals + 1, "false") != 0)))
	{
		return false;
	}
	bValue = szEquals[1] == 't';
	uiLength = (size)(szEquals - szOption);
	if ((uiLength == 5) && (strncmp(szOption, "Debug", uiLength) == 0))
	{
		pcOptions->mbDebuggable = bValue;
	}
	else if ((uiLength == 11) && (strncmp(szOption, "Unoptimised", uiLength) == 0))
	{
		*pbUnoptimised = bValue;
	}
	else if ((uiLength == 19) && (strncmp(szOption, "WarnMissingOverride", uiLength) == 0))
	{
		pcOptions->mbWarnMissingOverride = bValue;
	}
	else if ((uiLength == 19) && (strncmp(szOption, "WarnStringToPointer", uiLength) == 0))
	{
		pcOptions->mbWarnStringToPointer = bValue;
	}
	else if ((uiLength == 13) && (strncmp(szOption, "WarnNarrowing", uiLength) == 0))
	{
		pcOptions->mbWarnNarrowing = bValue;
	}
	else if ((uiLength == 14) && (strncmp(szOption, "MultiWordCasts", uiLength) == 0))
	{
		pcOptions->mbMultiWordCasts = bValue;
	}
	else if ((uiLength == 12) && (strncmp(szOption, "CConversions", uiLength) == 0))
	{
		pcOptions->mbCConversions = bValue;
	}
	else
	{
		return false;
	}
	return true;
}
