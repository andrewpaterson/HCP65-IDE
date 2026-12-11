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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "BuildWorkspace.h"
#include "BuildPlain.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool BuildIsOption(const char* szArgument, const char* szName)
{
	if ((szArgument[0] == '-') && (szArgument[1] == '-'))
	{
		szArgument += 2;
	}
	else if (szArgument[0] == '-')
	{
		szArgument++;
	}
#ifdef _WIN32
	else if (szArgument[0] == '/')
	{
		szArgument++;
	}
#endif
	else
	{
		return false;
	}
	return StringInsensitiveCompare(szArgument, szName) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool BuildLooksLikeOption(const char* szArgument)
{
#ifdef _WIN32
	return (szArgument[0] == '-') || (szArgument[0] == '/');
#else
	return szArgument[0] == '-';
#endif
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool BuildParseNumber(const char* szNumber, int64* piValue)
{
	char*		szEnd;
	long long	lli;

	if ((szNumber == NULL) || (*szNumber == '\0'))
	{
		return false;
	}
	if (*szNumber == '$')
	{
		if (szNumber[1] == '\0')
		{
			return false;
		}
		lli = strtoll(szNumber + 1, &szEnd, 16);
	}
	else
	{
		lli = strtoll(szNumber, &szEnd, 0);
	}
	if (*szEnd != '\0')
	{
		return false;
	}
	*piValue = (int64)lli;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool BuildParseUint32(const char* szNumber, uint32* puiValue)
{
	int64	iValue;

	if (!BuildParseNumber(szNumber, &iValue) || (iValue < 0) || (iValue > 0xFFFFFFFFLL))
	{
		return false;
	}
	*puiValue = (uint32)iValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::Init(void)
{
	mcDescription.Init();
	meToolchain = BT_W65C816;
	msFlags.Init();
	mszUnoptimised.Init();
	mszOutput.Init();
	mszListings.Init();
	mszExecutable.Init();
	mszEntry.Init();
	maszSymbols.Init();
	mszImage.Init();
	mszModule.Init();
	mszCoprocessor.Init();
	muiSize = 0;
	muiFill = 0xFF;
	muiLoad = 0;
	muiText = 0;
	muiLimit = 0;
	mbSize = false;
	mbFill = false;
	mbLoad = false;
	mbText = false;
	mbLimit = false;
	maszRegions.Init();
	mszLate.Init();
	maszLateEntries.Init();
	mszSeldom.Init();
	maszSeldomEntries.Init();
	maszSeldomForbidden.Init();
	mszProfile.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::Kill(void)
{
	mszProfile.Kill();
	maszSeldomForbidden.Kill();
	maszSeldomEntries.Kill();
	mszSeldom.Kill();
	maszLateEntries.Kill();
	mszLate.Kill();
	maszRegions.Kill();
	mszCoprocessor.Kill();
	mszModule.Kill();
	mszImage.Kill();
	maszSymbols.Kill();
	mszEntry.Kill();
	mszExecutable.Kill();
	mszListings.Kill();
	mszUnoptimised.Kill();
	mszOutput.Kill();
	mcDescription.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The value after the option at *puiIndex, which is moved on to it.
// False, with why in pszError, if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::NeedValue(CArrayChars* paszArguments, size* puiIndex, const char* szOption, CChars* pszError)
{
	if (*puiIndex + 1 >= paszArguments->NumElements())
	{
		pszError->Set("Option ");
		pszError->Append(szOption);
		pszError->Append(" needs a value.");
		return false;
	}
	(*puiIndex)++;
	return true;
}


//The plain options, by kind (CleanupPlan2 V3).  Each table is in the member function that reads it, as its entries
//name CBuildPlain's members.
//
//An option with no value: it sets one of the flags.
struct SBuildPlainFlag
{
	const char*			szName;
	bool SBuildFlags::*	pbFlag;
	bool				bValue;
};

//An option with a value, and the function that takes the value.  bProject: it must follow a -program or -lib.
typedef bool (CBuildPlain::*BuildPlainParse)(const char* szOption, const char* szValue, CChars* pszError);
struct SBuildPlainValue
{
	const char*			szName;
	bool				bProject;
	BuildPlainParse		Parse;
};

//An option whose value is kept as given: set, or added after the others (bAppend: given again for each).
struct SBuildPlainText
{
	const char*				szName;
	CChars CBuildPlain::*	pszValue;
	bool					bAppend;
};

//An option whose value is a number, kept with the bool that says it was given.
struct SBuildPlainNumber
{
	const char*				szName;
	uint32 CBuildPlain::*	puiValue;
	bool CBuildPlain::*		pbGiven;
	uint32					uiLargest;
};


//////////////////////////////////////////////////////////////////////////
//
// The plain option at *puiIndex of paszArguments, with its value (which
// *puiIndex is moved on to).  1 if it was one, 0 if it isn't a plain
// option, and -1, with why in pszError, if it is wrong.
//
//////////////////////////////////////////////////////////////////////////
int CBuildPlain::ParseOption(CArrayChars* paszArguments, size* puiIndex, CChars* pszError)
{
	const char*	szOption;

	szOption = paszArguments->GetText(*puiIndex);
	if (ParseFlagOption(szOption))
	{
		return 1;
	}
	return ParseValueOption(paszArguments, puiIndex, szOption, pszError);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szOption is one of the options with no value, which sets its
// flag.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseFlagOption(const char* szOption)
{
	static const SBuildPlainFlag	asFlags[] =
	{
		{ "nofloats", &SBuildFlags::bNoFloats, true },
		{ "no-mathtables", &SBuildFlags::bMathTables, false },
		{ "prefer-size", &SBuildFlags::bPreferSize, true },
		{ "no-override-warning", &SBuildFlags::bWarnMissingOverride, false },
		{ "exceptions", &SBuildFlags::bExceptions, true },
		{ "keep-unused-objects", &SBuildFlags::bKeepUnusedObjects, true },
		{ "warn-string-to-pointer", &SBuildFlags::bWarnStringToPointer, true },
		{ "warn-narrowing", &SBuildFlags::bWarnNarrowing, true },
		{ "multi-word-casts", &SBuildFlags::bMultiWordCasts, true },
		{ "c-conversions", &SBuildFlags::bCConversions, true },
		{ "stub-missing", &SBuildFlags::bStubMissing, true },
		{ "debug", &SBuildFlags::bDebug, true },
	};
	size	i;

	for (i = 0; i < sizeof(asFlags) / sizeof(asFlags[0]); i++)
	{
		if (BuildIsOption(szOption, asFlags[i].szName))
		{
			msFlags.*asFlags[i].pbFlag = asFlags[i].bValue;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The option at *puiIndex if it is one that takes a value, given it.  As
// ParseOption.
//
//////////////////////////////////////////////////////////////////////////
int CBuildPlain::ParseValueOption(CArrayChars* paszArguments, size* puiIndex, const char* szOption, CChars* pszError)
{
	static const SBuildPlainValue	asOptions[] =
	{
		{ "program", false, &CBuildPlain::ParseProject },
		{ "lib", false, &CBuildPlain::ParseProject },
		{ "dir", true, &CBuildPlain::ParseProject },
		{ "D", true, &CBuildPlain::ParseProject },
		{ "own", true, &CBuildPlain::ParseProject },
		{ "I", false, &CBuildPlain::ParseInclude },
		{ "I+", false, &CBuildPlain::ParseInclude },
		{ "target", false, &CBuildPlain::ParseTarget },
		{ "unoptimised", false, &CBuildPlain::ParseText },
		{ "o", false, &CBuildPlain::ParseText },
		{ "listings", false, &CBuildPlain::ParseText },
		{ "exe", false, &CBuildPlain::ParseText },
		{ "entry", false, &CBuildPlain::ParseText },
		{ "image", false, &CBuildPlain::ParseText },
		{ "module", false, &CBuildPlain::ParseText },
		{ "coprocessor", false, &CBuildPlain::ParseText },
		{ "profile", false, &CBuildPlain::ParseText },
		{ "limit", false, &CBuildPlain::ParseNumber },
		{ "size", false, &CBuildPlain::ParseNumber },
		{ "fill", false, &CBuildPlain::ParseNumber },
		{ "load", false, &CBuildPlain::ParseNumber },
		{ "text", false, &CBuildPlain::ParseNumber },
		{ "symbol", false, &CBuildPlain::ParseSymbol },
		{ "region", false, &CBuildPlain::ParseRegionOption },
		{ "late", false, &CBuildPlain::ParseLateOption },
		{ "late-entry", false, &CBuildPlain::ParseLateOption },
		{ "seldom", false, &CBuildPlain::ParseSeldomOption },
		{ "seldom-entry", false, &CBuildPlain::ParseSeldomOption },
		{ "seldom-forbidden", false, &CBuildPlain::ParseSeldomOption },
	};
	size	i;

	for (i = 0; i < sizeof(asOptions) / sizeof(asOptions[0]); i++)
	{
		if (BuildIsOption(szOption, asOptions[i].szName))
		{
			if (asOptions[i].bProject && !mcDescription.GetLastProject())
			{
				pszError->Set(szOption);
				pszError->Append(" must follow a -program or -lib.");
				return -1;
			}
			if (!NeedValue(paszArguments, puiIndex, szOption, pszError))
			{
				return -1;
			}
			return (this->*asOptions[i].Parse)(szOption, paszArguments->GetText(*puiIndex), pszError) ? 1 : -1;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// -program and -lib add a project; -dir, -D and -own are the last one's.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseProject(const char* szOption, const char* szValue, CChars* pszError)
{
	CHCP65BuildProject*		pcProject;
	CCPPCompileOptions		cOptions;
	bool					bUnoptimised;

	if (BuildIsOption(szOption, "program") || BuildIsOption(szOption, "lib"))
	{
		mcDescription.AddProject(szValue, ".", NULL, BuildIsOption(szOption, "lib"));
		return true;
	}

	pcProject = mcDescription.GetLastProject();
	if (BuildIsOption(szOption, "dir"))
	{
		pcProject->mszDirectory.Set(szValue);
	}
	else if (BuildIsOption(szOption, "own"))
	{
		cOptions.Init();
		if (!CBuildConfiguration::SetOwnOption(szValue, &cOptions, &bUnoptimised))
		{
			pszError->Set("-own takes Debug, Unoptimised, WarnMissingOverride, WarnStringToPointer, WarnNarrowing, MultiWordCasts or CConversions, =true or =false, not ");
			pszError->Append(szValue);
			pszError->Append('.');
			return false;
		}
		pcProject->maszOptions.Add(szValue);
	}
	else
	{
		pcProject->maszDefines.Add(szValue);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// -I and -I+ (with its subdirectories): the last project's, or every
// project's before the first.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseInclude(const char* szOption, const char* szValue, CChars* pszError)
{
	CHCP65BuildProject*		pcProject;
	bool					bSubDirectories;

	bSubDirectories = BuildIsOption(szOption, "I+");
	pcProject = mcDescription.GetLastProject();
	if (pcProject)
	{
		pcProject->mcIncludes.Add(szValue, bSubDirectories);
	}
	else
	{
		mcDescription.mcIncludes.Add(szValue, bSubDirectories);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// -target: an HCP65 toolchain.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseTarget(const char* szOption, const char* szValue, CChars* pszError)
{
	CBuildConfiguration		cConfiguration;
	EBuildToolchain			eToolchain;
	bool					bHCP65;

	bHCP65 = CBuildConfiguration::FindToolchain(szValue, &eToolchain);
	if (bHCP65)
	{
		cConfiguration.Init(BUILD_PLAIN_CONFIGURATION, eToolchain, BUILD_PLAIN_CONFIGURATION);
		bHCP65 = cConfiguration.IsHCP65();
		cConfiguration.Kill();
	}
	if (!bHCP65)
	{
		pszError->Set("Unknown target ");
		pszError->Append(szValue);
		pszError->Append(": W65C816 or 65C64.");
		return false;
	}
	meToolchain = eToolchain;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An option whose value is kept as it is given.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseText(const char* szOption, const char* szValue, CChars* pszError)
{
	static const SBuildPlainText	asTexts[] =
	{
		{ "unoptimised", &CBuildPlain::mszUnoptimised, true },
		{ "o", &CBuildPlain::mszOutput, false },
		{ "listings", &CBuildPlain::mszListings, false },
		{ "exe", &CBuildPlain::mszExecutable, false },
		{ "entry", &CBuildPlain::mszEntry, false },
		{ "image", &CBuildPlain::mszImage, false },
		{ "module", &CBuildPlain::mszModule, false },
		{ "coprocessor", &CBuildPlain::mszCoprocessor, false },
		{ "profile", &CBuildPlain::mszProfile, false },
	};
	CChars*	psz;
	size	i;

	for (i = 0; i < sizeof(asTexts) / sizeof(asTexts[0]); i++)
	{
		if (BuildIsOption(szOption, asTexts[i].szName))
		{
			psz = &(this->*asTexts[i].pszValue);
			if (!asTexts[i].bAppend)
			{
				psz->Set(szValue);
			}
			else
			{
				if (!psz->Empty())
				{
					psz->Append(", ");
				}
				psz->Append(szValue);
			}
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An option whose value is a number: decimal, 0x or $ hexadecimal.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseNumber(const char* szOption, const char* szValue, CChars* pszError)
{
	static const SBuildPlainNumber	asNumbers[] =
	{
		{ "limit", &CBuildPlain::muiLimit, &CBuildPlain::mbLimit, 0xFFFFFFFF },
		{ "size", &CBuildPlain::muiSize, &CBuildPlain::mbSize, 0xFFFFFFFF },
		{ "fill", &CBuildPlain::muiFill, &CBuildPlain::mbFill, 0xFF },
		{ "load", &CBuildPlain::muiLoad, &CBuildPlain::mbLoad, 0xFFFFFFFF },
		{ "text", &CBuildPlain::muiText, &CBuildPlain::mbText, 0xFFFFFFFF },
	};
	int64	iValue;
	size	i;

	for (i = 0; i < sizeof(asNumbers) / sizeof(asNumbers[0]); i++)
	{
		if (BuildIsOption(szOption, asNumbers[i].szName))
		{
			if (!BuildParseNumber(szValue, &iValue) || (iValue < 0) || (iValue > (int64)asNumbers[i].uiLargest))
			{
				pszError->Set(szOption);
				pszError->Append(" isn't given a number");
				pszError->Append((asNumbers[i].uiLargest == 0xFF) ? " from 0 to 255: " : " (decimal, 0x or $ hexadecimal): ");
				pszError->Append(szValue);
				pszError->Append('.');
				return false;
			}
			this->*asNumbers[i].puiValue = (uint32)iValue;
			this->*asNumbers[i].pbGiven = true;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// -symbol <name>=<number>.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseSymbol(const char* szOption, const char* szValue, CChars* pszError)
{
	const char*	szEquals;
	int64		iValue;

	szEquals = strchr(szValue, '=');
	if (!szEquals || (szEquals == szValue) || !BuildParseNumber(szEquals + 1, &iValue))
	{
		pszError->Set("-symbol is given <name>=<number>, not ");
		pszError->Append(szValue);
		pszError->Append('.');
		return false;
	}
	maszSymbols.Add(szValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// -region <start>,<end>,<offset>.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseRegionOption(const char* szOption, const char* szValue, CChars* pszError)
{
	uint32	uiStart;
	uint32	uiEnd;
	uint32	uiOffset;

	if (!ParseRegion(szValue, &uiStart, &uiEnd, &uiOffset))
	{
		pszError->Set("-region is given <start>,<end>,<offset>, not ");
		pszError->Append(szValue);
		pszError->Append('.');
		return false;
	}
	maszRegions.Add(szValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// -late <file>,<start>,<end> and -late-entry <symbol>.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseLateOption(const char* szOption, const char* szValue, CChars* pszError)
{
	CChars	szFile;
	uint32	uiStart;
	uint32	uiEnd;
	bool	bResult;

	if (BuildIsOption(szOption, "late-entry"))
	{
		maszLateEntries.Add(szValue);
		return true;
	}
	bResult = ParseLate(szValue, &szFile, &uiStart, &uiEnd) && (uiEnd > uiStart);
	szFile.Kill();
	if (!bResult)
	{
		pszError->Set("-late is given <file>,<start>,<end> with its start below its end, not ");
		pszError->Append(szValue);
		pszError->Append('.');
		return false;
	}
	mszLate.Set(szValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// -seldom <file>, -seldom-entry <symbol> and -seldom-forbidden <symbol>.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseSeldomOption(const char* szOption, const char* szValue, CChars* pszError)
{
	if (BuildIsOption(szOption, "seldom-entry"))
	{
		maszSeldomEntries.Add(szValue);
	}
	else if (BuildIsOption(szOption, "seldom-forbidden"))
	{
		maszSeldomForbidden.Add(szValue);
	}
	else if (szValue[0] == '\0')
	{
		pszError->Set("-seldom is given the seldom code's file.");
		return false;
	}
	else
	{
		mszSeldom.Set(szValue);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A source of the last -program or -lib, relative to its directory.
// False, with why in pszError, if there is no project yet.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::AddSource(const char* szSource, CChars* pszError)
{
	CHCP65BuildProject*	pcProject;

	pcProject = mcDescription.GetLastProject();
	if (!pcProject)
	{
		pszError->Set("The source ");
		pszError->Append(szSource);
		pszError->Append(" must follow a -program or -lib.");
		return false;
	}
	pcProject->maszSources.Add(szSource);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Checks the options go together once they are all parsed.  False, with
// why in pszError, if they don't.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::Finish(CChars* pszError)
{
	CHCP65BuildProject*	pcProject;
	size				i;
	uint32				uiStart;
	uint32				uiEnd;
	uint32				uiOffset;

	if (mcDescription.NumProjects() == 0)
	{
		pszError->Set("A plain command line needs a -program or -lib.");
		return false;
	}
	for (i = 0; i < mcDescription.NumProjects(); i++)
	{
		pcProject = mcDescription.GetProject(i);
		if (pcProject->maszSources.NumElements() == 0)
		{
			pszError->Set(pcProject->mbLibrary ? "-lib " : "-program ");
			pszError->Append(pcProject->mszName);
			pszError->Append(" has no sources.");
			return false;
		}
	}
	if (NumPrograms() > 1)
	{
		pszError->Set("Link one of an executable (-exe), an image (-image), a module (-module) and a coprocessor program (-coprocessor).");
		return false;
	}
	if (mszExecutable.Empty() && (maszSymbols.NumElements() > 0))
	{
		pszError->Set("-symbol is for an executable: it needs -exe.");
		return false;
	}
	if (mszExecutable.Empty() && mszModule.Empty() && mszCoprocessor.Empty() && !mszEntry.Empty())
	{
		pszError->Set("-entry is for an executable, a module or a coprocessor program: it needs -exe, -module or -coprocessor.");
		return false;
	}
	if (!mszExecutable.Empty() && mszEntry.Empty())
	{
		pszError->Set("-exe needs its entry symbol (-entry).");
		return false;
	}
	if (!mszModule.Empty() && mszEntry.Empty())
	{
		pszError->Set("-module needs its entry symbol (-entry).");
		return false;
	}
	if (!mszCoprocessor.Empty() && mszEntry.Empty())
	{
		pszError->Set("-coprocessor needs its entry symbol (-entry).");
		return false;
	}
	if (mszImage.Empty() && (mbSize || mbFill || mbLoad || mbText || (maszRegions.NumElements() > 0) || !mszLate.Empty() || !mszSeldom.Empty()))
	{
		pszError->Set("-size, -fill, -load, -text, -region, -late and -seldom are for an image: they need -image.");
		return false;
	}
	if (mszLate.Empty() != (maszLateEntries.NumElements() == 0))
	{
		pszError->Set("-late needs a -late-entry, and -late-entry needs -late.");
		return false;
	}
	if ((mszSeldom.Empty() != (maszSeldomEntries.NumElements() == 0)) || (mszSeldom.Empty() && (maszSeldomForbidden.NumElements() > 0)))
	{
		pszError->Set("-seldom needs a -seldom-entry, and -seldom-entry and -seldom-forbidden need -seldom.");
		return false;
	}
	if ((NumPrograms() == 0) && mbLimit)
	{
		pszError->Set("-limit is for a program: it needs -exe, -image, -module or -coprocessor.");
		return false;
	}
	if (!mszImage.Empty())
	{
		if (!mbSize || (muiSize == 0))
		{
			pszError->Set("-image needs its size (-size).");
			return false;
		}
		if (maszRegions.NumElements() == 0)
		{
			pszError->Set("-image needs a -region.");
			return false;
		}
		for (i = 0; i < maszRegions.NumElements(); i++)
		{
			ParseRegion(maszRegions.GetText(i), &uiStart, &uiEnd, &uiOffset);
			if ((uiEnd <= uiStart) || (uiOffset > muiSize) || (uiEnd - uiStart > muiSize - uiOffset))
			{
				pszError->Set("-region ");
				pszError->Append(maszRegions.GetText(i));
				pszError->Append(" doesn't fit in the image's size.");
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of -exe, -image, -module and -coprocessor were given.
//
//////////////////////////////////////////////////////////////////////////
size CBuildPlain::NumPrograms(void) const
{
	return (mszExecutable.Empty() ? 0 : 1) + (mszImage.Empty() ? 0 : 1) + (mszModule.Empty() ? 0 : 1) + (mszCoprocessor.Empty() ? 0 : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration the options describe: Plain|<target>, with the link
// settings and the executable, image, module or coprocessor program.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::MakeConfiguration(CBuildConfiguration* pcConfiguration, CChars* pszError)
{
	CChars				szName;
	CAsm65Executable*	pcExecutable;
	CAsm65Image*		pcImage;
	CChars				szSymbol;
	int64				iValue;
	uint32				uiStart;
	uint32				uiEnd;
	uint32				uiOffset;
	size				i;
	size				uiEquals;

	szName.Init(BUILD_PLAIN_CONFIGURATION "|");
	szName.Append(CBuildConfiguration::GetToolchainPlatform(meToolchain));
	pcConfiguration->Init(szName.Text(), meToolchain, BUILD_PLAIN_CONFIGURATION);
	szName.Kill();
	pcConfiguration->SetFlags(&msFlags);
	pcConfiguration->SetUnoptimised(mszUnoptimised.Text());
	if (!mszExecutable.Empty())
	{
		pcExecutable = pcConfiguration->SetExecutable(mszExecutable.Text(), mszEntry.Text(), muiLimit);
		for (i = 0; i < maszSymbols.NumElements(); i++)
		{
			szSymbol.Init(maszSymbols.GetText(i));
			//-symbol's <name>=<number> was checked when it was read, so this always parses.
			uiEquals = szSymbol.Find(0, '=');
			if (BuildParseNumber(szSymbol.Text(uiEquals + 1), &iValue))
			{
				szSymbol.SetLength(uiEquals);
				pcExecutable->AddSymbol(szSymbol.Text(), iValue);
			}
			szSymbol.Kill();
		}
	}
	else if (!mszModule.Empty())
	{
		pcConfiguration->SetModule(mszModule.Text(), mszEntry.Text(), muiLimit);
	}
	else if (!mszCoprocessor.Empty())
	{
		pcConfiguration->SetCoprocessor(mszCoprocessor.Text(), mszEntry.Text(), muiLimit);
	}
	else if (!mszImage.Empty())
	{
		pcImage = pcConfiguration->SetImage(mszImage.Text(), muiSize, (uint8)muiFill, muiLimit, muiLoad);
		pcImage->SetText(muiText);
		for (i = 0; i < maszRegions.NumElements(); i++)
		{
			ParseRegion(maszRegions.GetText(i), &uiStart, &uiEnd, &uiOffset);
			pcImage->AddRegion(uiStart, uiEnd, uiOffset);
		}
		if (!mszLate.Empty())
		{
			ParseLate(mszLate.Text(), &szName, &uiStart, &uiEnd);
			pcImage->SetLate(szName.Text(), uiStart, uiEnd);
			szName.Kill();
			for (i = 0; i < maszLateEntries.NumElements(); i++)
			{
				pcImage->AddLateEntry(maszLateEntries.GetText(i));
			}
		}
		if (!mszSeldom.Empty())
		{
			pcImage->SetSeldom(mszSeldom.Text());
			for (i = 0; i < maszSeldomEntries.NumElements(); i++)
			{
				pcImage->AddSeldomEntry(maszSeldomEntries.GetText(i));
			}
			for (i = 0; i < maszSeldomForbidden.NumElements(); i++)
			{
				pcImage->AddSeldomForbidden(maszSeldomForbidden.GetText(i));
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What to compile with every path made full (relative ones are to the
// current directory): what a solution build would describe.  The projects
// are labelled with the configuration (Plain|<target>).
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::MakeDescription(CHCP65BuildDescription* pcDest)
{
	CHCP65BuildProject*	pcProject;
	CHCP65BuildProject*	pcCopy;
	CChars				szPath;
	CChars				szLabel;
	size				i;
	size				j;

	szLabel.Init(BUILD_PLAIN_CONFIGURATION "|");
	szLabel.Append(CBuildConfiguration::GetToolchainPlatform(meToolchain));
	pcDest->Clear();
	szPath.Init();
	for (i = 0; i < mcDescription.mcIncludes.NumIncludes(); i++)
	{
		MakeFullPath(mcDescription.mcIncludes.GetDirectory(i), &szPath);
		pcDest->mcIncludes.Add(szPath.Text(), mcDescription.mcIncludes.HasSubDirectories(i));
	}
	for (i = 0; i < mcDescription.NumProjects(); i++)
	{
		pcProject = mcDescription.GetProject(i);
		MakeFullPath(pcProject->mszDirectory.Text(), &szPath);
		pcCopy = pcDest->AddProject(pcProject->mszName.Text(), szPath.Text(), szLabel.Text(), pcProject->mbLibrary);
		for (j = 0; j < pcProject->mcIncludes.NumIncludes(); j++)
		{
			MakeFullPath(pcProject->mcIncludes.GetDirectory(j), &szPath);
			pcCopy->mcIncludes.Add(szPath.Text(), pcProject->mcIncludes.HasSubDirectories(j));
		}
		pcCopy->maszSources.Copy(&pcProject->maszSources);
		pcCopy->maszDefines.Copy(&pcProject->maszDefines);
		pcCopy->maszOptions.Copy(&pcProject->maszOptions);
	}
	szPath.Kill();
	szLabel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The plain command line a solution's build is the same as, an argument
// at a time, added to paszArguments: its options, then each project's with
// its sources in a list of their own in szUnitsDirectory
// (<Project>.units, read with @), which are written.  Paths are relative
// to the current directory, where the command line must be run.  The
// lists written are added to paszWritten.  False if one couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::Describe(CArrayChars* paszArguments, const char* szUnitsDirectory, CHCP65BuildDescription* pcDescription, CBuildConfiguration* pcConfiguration, const char* szLibc65, const char* szProfile, CArrayChars* paszWritten)
{
	CFileUtil				cFileUtil;
	CTextFile				cFile;
	CChars					szUnits;
	CChars					szUnitsText;
	CChars					szPath;
	CChars					szArgument;
	CArrayChars				aszUnoptimised;
	CHCP65BuildProject*		pcProject;
	CAsm65Executable*		pcExecutable;
	CAsm65Image*			pcImage;
	CAsm65Module*			pcModule;
	CAsm65Coprocessor*		pcCoprocessor;
	SAsm65ImageRegion*		psRegion;
	CChars					szLate;
	char					szNumber[64];
	size					i;
	size					j;
	bool					bResult;

	szPath.Init();
	paszArguments->Add("-target");
	paszArguments->Add(CBuildConfiguration::GetToolchainName(pcConfiguration->GetToolchain()));
	MakeWrittenPath(szLibc65, &szPath);
	paszArguments->Add("-libc65");
	paszArguments->Add(szPath.Text());
	if (pcConfiguration->IsNoFloats())
	{
		paszArguments->Add("-nofloats");
	}
	if (!pcConfiguration->IsMathTables())
	{
		paszArguments->Add("-no-mathtables");
	}
	if (pcConfiguration->IsPreferSize())
	{
		paszArguments->Add("-prefer-size");
	}
	if (szProfile)
	{
		MakeWrittenPath(szProfile, &szPath);
		paszArguments->Add("-profile");
		paszArguments->Add(szPath.Text());
	}
	if (!pcConfiguration->IsWarnMissingOverride())
	{
		paszArguments->Add("-no-override-warning");
	}
	if (pcConfiguration->IsExceptions())
	{
		paszArguments->Add("-exceptions");
	}
	if (pcConfiguration->IsKeepUnusedObjects())
	{
		paszArguments->Add("-keep-unused-objects");
	}
	if (pcConfiguration->IsWarnStringToPointer())
	{
		paszArguments->Add("-warn-string-to-pointer");
	}
	if (pcConfiguration->IsWarnNarrowing())
	{
		paszArguments->Add("-warn-narrowing");
	}
	if (pcConfiguration->IsMultiWordCasts())
	{
		paszArguments->Add("-multi-word-casts");
	}
	if (pcConfiguration->IsCConversions())
	{
		paszArguments->Add("-c-conversions");
	}
	if (pcConfiguration->IsStubMissing())
	{
		paszArguments->Add("-stub-missing");
	}
	if (pcConfiguration->IsDebug())
	{
		paszArguments->Add("-debug");
	}
	aszUnoptimised.Init();
	pcConfiguration->GetUnoptimisedProjects(&aszUnoptimised);
	for (i = 0; i < aszUnoptimised.NumElements(); i++)
	{
		paszArguments->Add("-unoptimised");
		paszArguments->Add(aszUnoptimised.GetText(i));
	}
	aszUnoptimised.Kill();
	for (i = 0; i < pcDescription->mcIncludes.NumIncludes(); i++)
	{
		MakeWrittenPath(pcDescription->mcIncludes.GetDirectory(i), &szPath);
		paszArguments->Add(pcDescription->mcIncludes.HasSubDirectories(i) ? "-I+" : "-I");
		paszArguments->Add(szPath.Text());
	}

	bResult = true;
	for (i = 0; i < pcDescription->NumProjects(); i++)
	{
		pcProject = pcDescription->GetProject(i);
		paszArguments->Add(pcProject->mbLibrary ? "-lib" : "-program");
		paszArguments->Add(pcProject->mszName.Text());
		MakeWrittenPath(pcProject->mszDirectory.Text(), &szPath);
		paszArguments->Add("-dir");
		paszArguments->Add(szPath.Text());
		for (j = 0; j < pcProject->mcIncludes.NumIncludes(); j++)
		{
			MakeWrittenPath(pcProject->mcIncludes.GetDirectory(j), &szPath);
			paszArguments->Add(pcProject->mcIncludes.HasSubDirectories(j) ? "-I+" : "-I");
			paszArguments->Add(szPath.Text());
		}
		for (j = 0; j < pcProject->maszDefines.NumElements(); j++)
		{
			paszArguments->Add("-D");
			paszArguments->Add(pcProject->maszDefines.GetText(j));
		}
		for (j = 0; j < pcProject->maszOptions.NumElements(); j++)
		{
			paszArguments->Add("-own");
			paszArguments->Add(pcProject->maszOptions.GetText(j));
		}

		szUnits.Init(szUnitsDirectory);
		cFileUtil.AppendToPath(&szUnits, pcProject->mszName.Text());
		szUnits.Append(BUILD_PLAIN_UNITS_EXTENSION);
		szUnitsText.Init();
		for (j = 0; j < pcProject->maszSources.NumElements(); j++)
		{
			szUnitsText.Append(pcProject->maszSources.GetText(j))->Append('\n');
		}
		cFile.Init(szUnitsText.Text());
		bResult &= cFile.Write(szUnits.Text());
		cFile.Kill();
		paszWritten->Add(szUnits.Text());
		szUnitsText.Kill();
		MakeWrittenPath(szUnits.Text(), &szPath);
		szArgument.Init("@");
		szArgument.Append(szPath);
		paszArguments->Add(szArgument.Text());
		szArgument.Kill();
		szUnits.Kill();
	}

	if (pcConfiguration->HasExecutable())
	{
		pcExecutable = pcConfiguration->GetExecutable();
		paszArguments->Add("-exe");
		paszArguments->Add(pcExecutable->GetFile());
		paszArguments->Add("-entry");
		paszArguments->Add(pcExecutable->GetEntry());
		if (pcExecutable->GetLimit() != 0)
		{
			snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcExecutable->GetLimit());
			paszArguments->Add("-limit");
			paszArguments->Add(szNumber);
		}
		for (i = 0; i < pcExecutable->NumSymbols(); i++)
		{
			snprintf(szNumber, sizeof(szNumber), "=0x%llX", (unsigned long long)pcExecutable->GetSymbolValue(i));
			szArgument.Init(pcExecutable->GetSymbolName(i));
			szArgument.Append(szNumber);
			paszArguments->Add("-symbol");
			paszArguments->Add(szArgument.Text());
			szArgument.Kill();
		}
	}
	else if (pcConfiguration->HasModule())
	{
		pcModule = pcConfiguration->GetModule();
		paszArguments->Add("-module");
		paszArguments->Add(pcModule->GetFile());
		paszArguments->Add("-entry");
		paszArguments->Add(pcModule->GetEntry());
		if (pcModule->GetLimit() != 0)
		{
			snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcModule->GetLimit());
			paszArguments->Add("-limit");
			paszArguments->Add(szNumber);
		}
	}
	else if (pcConfiguration->HasCoprocessor())
	{
		pcCoprocessor = pcConfiguration->GetCoprocessor();
		paszArguments->Add("-coprocessor");
		paszArguments->Add(pcCoprocessor->GetFile());
		paszArguments->Add("-entry");
		paszArguments->Add(pcCoprocessor->GetEntry());
		if (pcCoprocessor->GetLimit() != 0)
		{
			snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcCoprocessor->GetLimit());
			paszArguments->Add("-limit");
			paszArguments->Add(szNumber);
		}
	}
	else if (pcConfiguration->HasImage())
	{
		pcImage = pcConfiguration->GetImage();
		paszArguments->Add("-image");
		paszArguments->Add(pcImage->GetFile());
		snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcImage->GetSize());
		paszArguments->Add("-size");
		paszArguments->Add(szNumber);
		snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcImage->GetFill());
		paszArguments->Add("-fill");
		paszArguments->Add(szNumber);
		if (pcImage->GetLimit() != 0)
		{
			snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcImage->GetLimit());
			paszArguments->Add("-limit");
			paszArguments->Add(szNumber);
		}
		snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcImage->GetLoad());
		paszArguments->Add("-load");
		paszArguments->Add(szNumber);
		if (pcImage->GetText() != 0)
		{
			snprintf(szNumber, sizeof(szNumber), "0x%X", (unsigned int)pcImage->GetText());
			paszArguments->Add("-text");
			paszArguments->Add(szNumber);
		}
		for (i = 0; i < pcImage->NumRegions(); i++)
		{
			psRegion = pcImage->GetRegion(i);
			snprintf(szNumber, sizeof(szNumber), "0x%X,0x%X,0x%X", (unsigned int)psRegion->uiStart, (unsigned int)psRegion->uiEnd, (unsigned int)psRegion->uiOffset);
			paszArguments->Add("-region");
			paszArguments->Add(szNumber);
		}
		if (pcImage->HasLate())
		{
			szLate.Init(pcImage->GetLateFile());
			snprintf(szNumber, sizeof(szNumber), ",0x%X,0x%X", (unsigned int)pcImage->GetLateStart(), (unsigned int)pcImage->GetLateEnd());
			szLate.Append(szNumber);
			paszArguments->Add("-late");
			paszArguments->Add(szLate.Text());
			szLate.Kill();
			for (i = 0; i < pcImage->NumLateEntries(); i++)
			{
				paszArguments->Add("-late-entry");
				paszArguments->Add(pcImage->GetLateEntry(i));
			}
		}
		if (pcImage->HasSeldom())
		{
			paszArguments->Add("-seldom");
			paszArguments->Add(pcImage->GetSeldomFile());
			for (i = 0; i < pcImage->NumSeldomEntries(); i++)
			{
				paszArguments->Add("-seldom-entry");
				paszArguments->Add(pcImage->GetSeldomEntry(i));
			}
			for (i = 0; i < pcImage->NumSeldomForbidden(); i++)
			{
				paszArguments->Add("-seldom-forbidden");
				paszArguments->Add(pcImage->GetSeldomForbidden(i));
			}
		}
	}
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the plain command line a solution's build is the same as
// (Describe) into szFile, an argument a line (hcp65build @szFile reads
// it), with each project's sources in <Project>.units beside it.
// szComment is written first.  The arguments are added to paszArguments
// and the files written to paszWritten.  False if one couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::Write(const char* szFile, CHCP65BuildDescription* pcDescription, CBuildConfiguration* pcConfiguration, const char* szLibc65, const char* szProfile, const char* szComment, CArrayChars* paszArguments, CArrayChars* paszWritten)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szText;
	CChars		szName;
	CChars		szDirectory;
	size		uiFirst;
	size		i;
	bool		bResult;

	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szFile, &szName, &szDirectory);
	szName.Kill();

	uiFirst = paszArguments->NumElements();
	bResult = Describe(paszArguments, szDirectory.Text(), pcDescription, pcConfiguration, szLibc65, szProfile, paszWritten);

	szText.Init();
	if (szComment)
	{
		szText.Append("# ")->Append(szComment)->Append('\n');
	}
	for (i = uiFirst; i < paszArguments->NumElements(); i++)
	{
		szText.Append(paszArguments->GetText(i))->Append('\n');
	}
	cFile.Init(szText.Text());
	bResult &= cFile.Write(szFile);
	cFile.Kill();
	paszWritten->Add(szFile);
	szText.Kill();
	szDirectory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szProgram run with paszArguments as one PowerShell command line:
// & <program> <arguments>, each argument PowerShell would read as
// something else (@BaseLib.units is splatting) in single quotes.
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::MakePowerShellLine(const char* szProgram, CArrayChars* paszArguments, CChars* pszDest)
{
	size	i;

	pszDest->Set("& ");
	AppendPowerShellArgument(szProgram, pszDest);
	for (i = 0; i < paszArguments->NumElements(); i++)
	{
		pszDest->Append(' ');
		AppendPowerShellArgument(paszArguments->GetText(i), pszDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szArgument as PowerShell is given it: as it is if it is only letters,
// digits and characters PowerShell passes on unchanged, else in single
// quotes (with a single quote in it doubled).
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::AppendPowerShellArgument(const char* szArgument, CChars* pszDest)
{
	const char*	sz;
	bool		bPlain;

	bPlain = (*szArgument != '\0');
	for (sz = szArgument; *sz != '\0'; sz++)
	{
		if (!(((*sz >= 'a') && (*sz <= 'z')) || ((*sz >= 'A') && (*sz <= 'Z')) || ((*sz >= '0') && (*sz <= '9')) || (strchr("-+_.\\/:=", *sz) != NULL)))
		{
			bPlain = false;
			break;
		}
	}
	if (bPlain)
	{
		pszDest->Append(szArgument);
		return;
	}
	pszDest->Append('\'');
	for (sz = szArgument; *sz != '\0'; sz++)
	{
		if (*sz == '\'')
		{
			pszDest->Append('\'');
		}
		pszDest->Append(*sz);
	}
	pszDest->Append('\'');
}


//////////////////////////////////////////////////////////////////////////
//
// "Start,End,Offset", each a number.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseRegion(const char* szRegion, uint32* puiStart, uint32* puiEnd, uint32* puiOffset)
{
	CChars		szCopy;
	CArrayChars	aszParts;
	bool		bResult;

	szCopy.Init(szRegion);
	aszParts.Init();
	szCopy.Split(&aszParts, ',');
	bResult = (aszParts.NumElements() == 3) && BuildParseUint32(aszParts.GetText(0), puiStart) && BuildParseUint32(aszParts.GetText(1), puiEnd) && BuildParseUint32(aszParts.GetText(2), puiOffset);
	aszParts.Kill();
	szCopy.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// "<file>,<start>,<end>" (-late): pszFile is Init'ed.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildPlain::ParseLate(const char* szLate, CChars* pszFile, uint32* puiStart, uint32* puiEnd)
{
	CChars		szCopy;
	CArrayChars	aszParts;
	bool		bResult;

	szCopy.Init(szLate);
	aszParts.Init();
	szCopy.Split(&aszParts, ',');
	bResult = (aszParts.NumElements() == 3) && (aszParts.GetText(0)[0] != '\0') && BuildParseUint32(aszParts.GetText(1), puiStart) && BuildParseUint32(aszParts.GetText(2), puiEnd);
	pszFile->Init(bResult ? aszParts.GetText(0) : "");
	aszParts.Kill();
	szCopy.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// szPath made full: relative to the current directory unless absolute.
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::MakeFullPath(const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Set(szPath);
	cFileUtil.FullPath(pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// szPath (full) as it is written in a plain command line: relative to the
// current directory, "." for it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildPlain::MakeWrittenPath(const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szCurrent;
	CChars		szFull;

	szCurrent.Init();
	cFileUtil.CurrentDirectory(&szCurrent);
	szFull.Init(szPath);
	cFileUtil.FullPath(&szFull);
	MakeRelativePath(szCurrent.Text(), szFull.Text(), pszDest);
	if (pszDest->Empty())
	{
		pszDest->Set(".");
	}
	szFull.Kill();
	szCurrent.Kill();
}


char* CBuildPlain::GetOutput(void) { return mszOutput.Text(); }
char* CBuildPlain::GetListings(void) { return mszListings.Text(); }
char* CBuildPlain::GetProfile(void) { return mszProfile.Text(); }
CHCP65BuildDescription* CBuildPlain::GetDescription(void) { return &mcDescription; }

