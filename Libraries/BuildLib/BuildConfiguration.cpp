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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "Assembler65Lib/Asm65Attributes.h"
#include "VisualStudioLib/VcxProject.h"
#include "VisualStudioLib/VcxSolutionProject.h"
#include "VisualStudioLib/VcxText.h"
#include "CppCompiler65Lib/CPPTarget65C64.h"
#include "CppCompiler65Lib/CPPTargetW65C816.h"
#include "CppCompilerLib/CPPTargetHost.h"
#include "CppCompilerLib/CPPCompileOptions.h"
#include "BuildConfiguration.h"


//The HCP65 compiler's targets: they have no state, so every build, index and refactoring shares one of each.
static CCPPTarget65C64		gcBuildTarget65C64;
static CCPPTargetW65C816	gcBuildTargetW65C816;


//The toolchains' names, as saved, by EBuildToolchain.
static const char* gaszBuildToolchainNames[BT_NumToolchains] = { "W65C816", "65C64", "MSVC", "GCC" };

//The platform of each toolchain's configurations ("Release|HCP65C816"), by EBuildToolchain; NULL for MSVC, whose
//configurations are the solution's own.  Before the platforms were given these names a toolchain's platform was its
//name ("Release|W65C816", "Release|65C64", "Release|GCC"), and such a name is still read (CurrentName).
static const char* gaszBuildToolchainPlatforms[BT_NumToolchains] = { VCX_PLATFORM_HCP65C816, VCX_PLATFORM_HCP65C64, NULL, VCX_PLATFORM_GCC_X64 };


//Every platform of the toolchains' configurations, each toolchain's own first (gaszBuildToolchainPlatforms), and the
//machine its programs run on, as the compiler's define says (NULL for none): the W65C816 builds for the HCP65 and for
//the SFT board.  Only the define tells the machines apart in the build; what else a machine's programs are built with
//(the SFT board's ROM) is in the property sheets their projects import.
struct SBuildPlatform
{
	const char*		szName;
	EBuildToolchain	eToolchain;
	const char*		szDefine;
};

static const SBuildPlatform gasBuildPlatforms[] =
{
	{ VCX_PLATFORM_HCP65C816,	BT_W65C816,	BUILD_DEFINE_HCP65 },
	{ VCX_PLATFORM_HCP65C64,	BT_65C64,	BUILD_DEFINE_HCP65 },
	{ VCX_PLATFORM_GCC_X64,		BT_GCC,		NULL },
	{ VCX_PLATFORM_SFT65C816,	BT_W65C816,	BUILD_DEFINE_SFT65 },
};


static const SBuildPlatform* FindBuildPlatform(const char* szPlatform);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::Init(const char* szName, EBuildToolchain eToolchain, const char* szSolutionConfiguration)
{
	mszName.Init();
	CurrentName(szName, &mszName);
	meToolchain = eToolchain;
	mszSolutionConfiguration.Init(szSolutionConfiguration);
	mszBreakpointSpace.Init();
	msFlags.Init();
	mszUnoptimised.Init();
	meProgram = BP_None;
	mcImage.Init();
	mcExecutable.Init();
	mcModule.Init();
	mcCoprocessor.Init();
	maszLoadFiles.Init();
	mauiLoadAddresses.Init();
	maszLinesFiles.Init();
	maszLinesSpaces.Init();
	maszLinesCardPaths.Init();
	mszCard.Init();
	mszCardPath.Init();
	mszCardBase.Init();
	maszCardFolderSources.Init();
	maszCardFolderPaths.Init();
	maszCardFileSources.Init();
	maszCardFilePaths.Init();
	maszStartUp.Init();
	mszKeepCard.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// An empty configuration, to be loaded.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::Init(void)
{
	Init("", BT_MSVC, "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::Kill(void)
{
	mszKeepCard.Kill();
	maszStartUp.Kill();
	maszCardFilePaths.Kill();
	maszCardFileSources.Kill();
	maszCardFolderPaths.Kill();
	maszCardFolderSources.Kill();
	mszCardBase.Kill();
	mszCardPath.Kill();
	mszCard.Kill();
	maszLinesCardPaths.Kill();
	maszLinesSpaces.Kill();
	maszLinesFiles.Kill();
	mauiLoadAddresses.Kill();
	maszLoadFiles.Kill();
	mcCoprocessor.Kill();
	mcModule.Kill();
	mcExecutable.Kill();
	mcImage.Kill();
	mszUnoptimised.Kill();
	mszBreakpointSpace.Kill();
	mszSolutionConfiguration.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is built by the HCP65 compiler, which writes listings.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsHCP65(void) const
{
	return (meToolchain == BT_W65C816) || (meToolchain == BT_65C64);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is built by GCC, for Linux.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsGCC(void) const
{
	return meToolchain == BT_GCC;
}


//////////////////////////////////////////////////////////////////////////
//
// The processor what it builds runs on, as an emulator names it ("W65C816",
// "65C64"); NULL for this computer's (MSVC, GCC).
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetProcessorName(void) const
{
	return IsHCP65() ? GetToolchainName(meToolchain) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the HCP65 compiler compiles an HCP65 configuration for; the host
// for any other, which it only checks.
//
//////////////////////////////////////////////////////////////////////////
CCPPTarget* CBuildConfiguration::GetTarget(void) const
{
	if (!IsHCP65())
	{
		return GetCPPHostTarget();
	}
	return GetToolchainTarget((meToolchain == BT_W65C816) ? BT_W65C816 : BT_65C64);
}


//////////////////////////////////////////////////////////////////////////
//
// What the HCP65 compiler compiles for with eToolchain, one of its
// processors; the host for a compiler for this computer, which it only
// checks.
//
//////////////////////////////////////////////////////////////////////////
CCPPTarget* CBuildConfiguration::GetToolchainTarget(EBuildToolchain eToolchain)
{
	switch (eToolchain)
	{
	case BT_W65C816:
		return &gcBuildTargetW65C816;
	case BT_65C64:
		return &gcBuildTarget65C64;
	default:
		return GetCPPHostTarget();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The name's configuration: Debug of Debug|HCP65C816, all of a name without
// a |.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::GetConfigurationName(CChars* pszDest)
{

	AppendVcxConfiguration(mszName.Text(), pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The name's platform: HCP65C816 of Debug|HCP65C816, and for a name
// without a | its toolchain's platform (MSVC has none: its name).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::GetPlatformName(CChars* pszDest)
{
	const char*	szPlatform;

	szPlatform = FindVcxPlatform(mszName.Text());
	if (szPlatform)
	{
		pszDest->Append(szPlatform);
	}
	else
	{
		pszDest->Append(GetToolchainPlatform(meToolchain) ? GetToolchainPlatform(meToolchain) : GetToolchainName(meToolchain));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether its configuration is szConfiguration and its platform
// szPlatform.  NULL matches any.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::Is(const char* szConfiguration, const char* szPlatform)
{
	CChars	szConfigurationName;
	CChars	szPlatformName;
	bool	bResult;

	szConfigurationName.Init();
	szPlatformName.Init();
	GetConfigurationName(&szConfigurationName);
	GetPlatformName(&szPlatformName);
	bResult = ((szConfiguration == NULL) || szConfigurationName.Equals(szConfiguration)) && ((szPlatform == NULL) || szPlatformName.Equals(szPlatform));
	szPlatformName.Kill();
	szConfigurationName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetToolchainName(EBuildToolchain eToolchain)
{
	return ((eToolchain >= 0) && (eToolchain < BT_NumToolchains)) ? gaszBuildToolchainNames[eToolchain] : "";
}


//////////////////////////////////////////////////////////////////////////
//
// The platform of the toolchain's configurations, NULL for MSVC.
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetToolchainPlatform(EBuildToolchain eToolchain)
{
	return ((eToolchain >= 0) && (eToolchain < BT_NumToolchains)) ? gaszBuildToolchainPlatforms[eToolchain] : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The toolchain whose configurations' platform is szPlatform ("GCC-x64",
// "SFT65C816").
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::FindToolchainOfPlatform(const char* szPlatform, EBuildToolchain* peToolchain)
{
	const SBuildPlatform*	psPlatform;

	psPlatform = FindBuildPlatform(szPlatform);
	if (psPlatform == NULL)
	{
		return false;
	}
	*peToolchain = psPlatform->eToolchain;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The toolchains' platform called szPlatform; NULL if it is none of them
// (MSVC's "x64").
//
//////////////////////////////////////////////////////////////////////////
static const SBuildPlatform* FindBuildPlatform(const char* szPlatform)
{
	size	i;

	for (i = 0; szPlatform && (i < sizeof(gasBuildPlatforms) / sizeof(SBuildPlatform)); i++)
	{
		if (StringCompare(gasBuildPlatforms[i].szName, szPlatform) == 0)
		{
			return &gasBuildPlatforms[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The toolchain's platform it is built for: its name's (SFT65C816 of
// Debug|SFT65C816) if that is one, else its toolchain's own; NULL for an
// MSVC configuration.
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetPlatform(void) const
{
	const SBuildPlatform*	psPlatform;

	psPlatform = FindBuildPlatform(FindVcxPlatform(mszName.Text()));
	if ((psPlatform != NULL) && (psPlatform->eToolchain == meToolchain))
	{
		return psPlatform->szName;
	}
	return GetToolchainPlatform(meToolchain);
}


//////////////////////////////////////////////////////////////////////////
//
// The define the compiler gives the code it builds for the machine its
// platform's programs run on ("__SFT65__=1"); NULL for none (GCC, MSVC).
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetMachineDefine(void) const
{
	const SBuildPlatform*	psPlatform;

	psPlatform = FindBuildPlatform(GetPlatform());
	return psPlatform ? psPlatform->szDefine : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// szName as a configuration is called now, appended to pszDest: a name
// whose platform is a toolchain's old one (Debug|W65C816, Release|GCC)
// has the toolchain's platform (Debug|HCP65C816, Release|GCC-x64), and any
// other name is itself.  So files written before the names changed are
// read, and written with the new.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::CurrentName(const char* szName, CChars* pszDest)
{
	size		i;
	const char*	szPlatform;

	szPlatform = szName ? FindVcxPlatform(szName) : NULL;
	if (szPlatform)
	{
		i = FindStringInListIgnoreCase(szPlatform, gaszBuildToolchainNames, BT_NumToolchains);
		if ((i != ARRAY_ELEMENT_NOT_FOUND) && gaszBuildToolchainPlatforms[i])
		{
			pszDest->Append(szName, (size)(szPlatform - szName));
			pszDest->Append(gaszBuildToolchainPlatforms[i]);
			return;
		}
	}
	pszDest->Append(szName ? szName : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The toolchain called szName, whatever its case.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::FindToolchain(const char* szName, EBuildToolchain* peToolchain)
{
	size	i;

	i = FindStringInListIgnoreCase(szName, gaszBuildToolchainNames, BT_NumToolchains);
	if (i == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	*peToolchain = (EBuildToolchain)i;
	return true;
}


const char* CBuildConfiguration::GetName(void) const { return mszName.Text(); }
EBuildToolchain CBuildConfiguration::GetToolchain(void) const { return meToolchain; }
const char* CBuildConfiguration::GetSolutionConfiguration(void) const { return mszSolutionConfiguration.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a build links what it compiles into an image (GetImage).
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::HasImage(void) const
{
	return meProgram == BP_Image;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsm65Image* CBuildConfiguration::GetImage(void)
{
	return &mcImage;
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's breakpoint space ("Kernel", "User") debugging puts the
// breakpoints in, in place of the one worked out; NULL or "" to work it
// out.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetBreakpointSpace(const char* szSpace)
{
	mszBreakpointSpace.Set(szSpace ? szSpace : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The breakpoint space: the one set, or else worked out from what is
// debugged.  On the W65C816 an
// executable's is "User" and a module's or an image's "Kernel"; "" is
// every space, as on the 65C64, which has none.
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetBreakpointSpace(void) const
{
	if (!mszBreakpointSpace.Empty() || (meToolchain != BT_W65C816))
	{
		return mszBreakpointSpace.Text();
	}
	if (meProgram == BP_Executable)
	{
		return (char*)"User";
	}
	return ((meProgram == BP_Module) || (meProgram == BP_Image)) ? (char*)"Kernel" : mszBreakpointSpace.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of how it is debugged: no card (nor its base, folders, files,
// start up or kept copy), nothing loaded first, no other programs' line
// tables and no breakpoint space set.  A run configuration then says each
// (CBuildWorkspace::ApplyRunConfiguration).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::ClearDebugging(void)
{
	mszBreakpointSpace.Set("");
	mszCard.Set("");
	mszCardPath.Set("");
	mszCardBase.Set("");
	maszCardFolderSources.ReInit();
	maszCardFolderPaths.ReInit();
	maszCardFileSources.ReInit();
	maszCardFilePaths.ReInit();
	maszStartUp.ReInit();
	mszKeepCard.Set("");
	maszLoadFiles.ReInit();
	mauiLoadAddresses.ReInit();
	maszLinesFiles.ReInit();
	maszLinesSpaces.ReInit();
	maszLinesCardPaths.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The defaults: the maths tables in memory, the missing override warned
// of and the profile used; the rest off.
//
//////////////////////////////////////////////////////////////////////////
void SBuildFlags::Init(void)
{
	bNoFloats = false;
	bMathTables = true;
	bPreferSize = false;
	bWarnMissingOverride = true;
	bExceptions = false;
	bKeepUnusedObjects = false;
	bWarnStringToPointer = false;
	bWarnNarrowing = false;
	bMultiWordCasts = false;
	bCConversions = false;
	bStubMissing = false;
	bDebug = false;
	bUseProfile = true;
}


//////////////////////////////////////////////////////////////////////////
//
// All the flags at once, as a plain build's options set them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetFlags(SBuildFlags* psFlags)
{
	msFlags = *psFlags;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SBuildFlags* CBuildConfiguration::GetFlags(void)
{
	return &msFlags;
}


//////////////////////////////////////////////////////////////////////////
//
// Floating point is an error (CCPP65Builder::SetNoFloats): the kernal has
// none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetNoFloats(bool bNoFloats)
{
	msFlags.bNoFloats = bNoFloats;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsNoFloats(void) const
{
	return msFlags.bNoFloats;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the program runs with the maths tables in memory (true unless
// set; CCPP65Builder::SetMathTables): the kernal and the operating system,
// which loads them, run without.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetMathTables(bool bMathTables)
{
	msFlags.bMathTables = bMathTables;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsMathTables(void) const
{
	return msFlags.bMathTables;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the compiler prefers smaller code to faster where it has the
// choice (false unless set; CCPPCompileOptions::mePrefer): for what must fit,
// a ROM's kernal.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetPreferSize(bool bPreferSize)
{
	msFlags.bPreferSize = bPreferSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsPreferSize(void) const
{
	return msFlags.bPreferSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the compiler warns about a function that overrides a base
// class's virtual function and isn't declared override or final (true
// unless set; CCPPCompileOptions::mbWarnMissingOverride).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetWarnMissingOverride(bool bWarnMissingOverride)
{
	msFlags.bWarnMissingOverride = bWarnMissingOverride;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsWarnMissingOverride(void) const
{
	return msFlags.bWarnMissingOverride;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the program is compiled with C++ exceptions: throw, try and
// catch (false unless set; CCPPCompileOptions::mbExceptions).  Without
// them they are errors and no code pays for them.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetExceptions(bool bExceptions)
{
	msFlags.bExceptions = bExceptions;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a global whose making or destroying runs code is linked though
// nothing refers to it (false unless set; CCPPCompileOptions::
// mbKeepUnusedObjects).  [basic.stc.static] 2
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetKeepUnusedObjects(bool bKeepUnusedObjects)
{
	msFlags.bKeepUnusedObjects = bKeepUnusedObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsExceptions(void) const
{
	return msFlags.bExceptions;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsKeepUnusedObjects(void) const
{
	return msFlags.bKeepUnusedObjects;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the compiler warns about a string literal, which is const, that
// becomes a char* (false unless set; CCPPCompileOptions::
// mbWarnStringToPointer).  C++14 has no such conversion; it is still made.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetWarnStringToPointer(bool bWarnStringToPointer)
{
	msFlags.bWarnStringToPointer = bWarnStringToPointer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsWarnStringToPointer(void) const
{
	return msFlags.bWarnStringToPointer;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the compiler warns about a value that isn't a constant converted
// to a narrower integer without a cast (false unless set; CCPPCompile
// Options::mbWarnNarrowing).  Code written for a 32 bit int has many such
// conversions that are right, so it is off.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetWarnNarrowing(bool bWarnNarrowing)
{
	msFlags.bWarnNarrowing = bWarnNarrowing;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsWarnNarrowing(void) const
{
	return msFlags.bWarnNarrowing;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether unsigned int(3), a cast written as a type of more than one word
// and brackets, is accepted as the Microsoft compiler accepts it (false
// unless set: it is an error; CCPPCompileOptions::mbMultiWordCasts).
// [expr.type.conv] 1
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetMultiWordCasts(bool bMultiWordCasts)
{
	msFlags.bMultiWordCasts = bMultiWordCasts;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsMultiWordCasts(void) const
{
	return msFlags.bMultiWordCasts;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the sources are C: a void* becomes any object's pointer and a
// number an enum's value with no cast (false unless set; CCPPCompileOptions
// ::mbCConversions).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetCConversions(bool bCConversions)
{
	msFlags.bCConversions = bCConversions;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsCConversions(void) const
{
	return msFlags.bCConversions;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function the program calls and no unit defines is a stub that
// stops it (the build succeeds) rather than an error (false unless set;
// CHCP65Build::CheckMissing).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetStubMissing(bool bStubMissing)
{
	msFlags.bStubMissing = bStubMissing;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsStubMissing(void) const
{
	return msFlags.bStubMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is built for a debugger (false unless set; CCPPCompileOptions
// ::mbDebuggable): a Debug build.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetDebug(bool bDebug)
{
	msFlags.bDebug = bDebug;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsDebug(void) const
{
	return msFlags.bDebug;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a W65C816 build is given the startup project's profile when it
// is there (true unless set).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetUseProfile(bool bUseProfile)
{
	msFlags.bUseProfile = bUseProfile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsUseProfile(void) const
{
	return msFlags.bUseProfile;
}


//////////////////////////////////////////////////////////////////////////
//
// The projects compiled without the optimiser, for a debugger, separated
// by commas ("Init, Shell"); NULL or "" for none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetUnoptimised(const char* szProjects)
{
	mszUnoptimised.Set(szProjects ? szProjects : "");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetUnoptimised(void) const
{
	return mszUnoptimised.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The projects SetUnoptimised names, each added to paszDest without the
// spaces round it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::GetUnoptimisedProjects(CArrayChars* paszDest)
{
	CArrayChars	aszSplit;
	size		ui;
	CChars*		psz;

	aszSplit.Init();
	mszUnoptimised.Split(&aszSplit, ',');
	for (ui = 0; ui < aszSplit.NumElements(); ui++)
	{
		psz = aszSplit.Get(ui);
		psz->StripWhitespace();
		if (!psz->Empty())
		{
			paszDest->Add(psz->Text());
		}
	}
	aszSplit.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler's options for what this configuration chooses, set into
// pcDest (what it doesn't choose is left as it was).  The build and the
// IDE's code model both take them from here, so the code model reads a
// program as it is built.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetCompileOptions(CCPPCompileOptions* pcDest) const
{
	pcDest->mePrefer = msFlags.bPreferSize ? CPPP_Size : CPPP_Speed;
	pcDest->mbWarnMissingOverride = msFlags.bWarnMissingOverride;
	pcDest->mbExceptions = msFlags.bExceptions;
	pcDest->mbKeepUnusedObjects = msFlags.bKeepUnusedObjects;
	pcDest->mbWarnStringToPointer = msFlags.bWarnStringToPointer;
	pcDest->mbWarnNarrowing = msFlags.bWarnNarrowing;
	pcDest->mbMultiWordCasts = msFlags.bMultiWordCasts;
	pcDest->mbCConversions = msFlags.bCConversions;
	pcDest->mbDebuggable = msFlags.bDebug;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a build links what it compiles into an executable, a program a
// kernal loads (GetExecutable).
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::HasExecutable(void) const
{
	return meProgram == BP_Executable;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsm65Executable* CBuildConfiguration::GetExecutable(void)
{
	return &mcExecutable;
}


//////////////////////////////////////////////////////////////////////////
//
// The build links an executable (in place of what it linked before), as
// the startup project's HCP65Link Executable says: its symbols are added
// to what is returned.  A configuration made other than from a project
// (hcp65build's plain command line) is given one this way.
//
//////////////////////////////////////////////////////////////////////////
CAsm65Executable* CBuildConfiguration::SetExecutable(const char* szFile, const char* szEntry, uint32 uiLimit)
{
	ClearProgram();
	mcExecutable.Kill();
	mcExecutable.Init(szFile, szEntry, uiLimit);
	meProgram = BP_Executable;
	return &mcExecutable;
}


//////////////////////////////////////////////////////////////////////////
//
// The build links an image (in place of what it linked before), as an
// <Image> says: its regions are added to what is returned.
//
//////////////////////////////////////////////////////////////////////////
CAsm65Image* CBuildConfiguration::SetImage(const char* szFile, uint32 uiSize, uint8 uiFill, uint32 uiLimit, uint32 uiLoad)
{
	ClearProgram();
	mcImage.Kill();
	mcImage.Init(szFile, uiSize, uiFill, uiLimit, uiLoad);
	meProgram = BP_Image;
	return &mcImage;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a build links what it compiles into a module, a relocatable
// driver a kernal loads (GetModule).
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::HasModule(void) const
{
	return meProgram == BP_Module;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsm65Module* CBuildConfiguration::GetModule(void)
{
	return &mcModule;
}


//////////////////////////////////////////////////////////////////////////
//
// The build links a module (in place of what it linked before), as a
// <Module> says.
//
//////////////////////////////////////////////////////////////////////////
CAsm65Module* CBuildConfiguration::SetModule(const char* szFile, const char* szEntry, uint32 uiLimit)
{
	ClearProgram();
	mcModule.Kill();
	mcModule.Init(szFile, szEntry, uiLimit);
	meProgram = BP_Module;
	return &mcModule;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a build links what it compiles into a coprocessor program, an
// absolute link into a Coprocessor Board processor's own memory, which a
// host program loads (GetCoprocessor).
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::HasCoprocessor(void) const
{
	return meProgram == BP_Coprocessor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CAsm65Coprocessor* CBuildConfiguration::GetCoprocessor(void)
{
	return &mcCoprocessor;
}


//////////////////////////////////////////////////////////////////////////
//
// The build links a coprocessor program (in place of what it linked
// before), as a <Coprocessor> says.
//
//////////////////////////////////////////////////////////////////////////
CAsm65Coprocessor* CBuildConfiguration::SetCoprocessor(const char* szFile, const char* szEntry, uint32 uiLimit)
{
	ClearProgram();
	mcCoprocessor.Kill();
	mcCoprocessor.Init(szFile, szEntry, uiLimit);
	meProgram = BP_Coprocessor;
	return &mcCoprocessor;
}


//////////////////////////////////////////////////////////////////////////
//
// The image, executable, module and coprocessor program emptied: the
// build links nothing until one is set.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::ClearProgram(void)
{
	mcCoprocessor.Kill();
	mcCoprocessor.Init();
	mcModule.Kill();
	mcModule.Init();
	mcExecutable.Kill();
	mcExecutable.Init();
	mcImage.Kill();
	mcImage.Init();
	meProgram = BP_None;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a build links (an image, an executable, a module or a
// coprocessor program) or only compiles.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsLinked(void) const
{
	return meProgram != BP_None;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EBuildProgram CBuildConfiguration::GetProgram(void) const
{
	return meProgram;
}


//////////////////////////////////////////////////////////////////////////
//
// The file the build links into (its image's, executable's, module's or
// coprocessor program's), "" if it doesn't link.
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildConfiguration::GetProgramFile(void)
{
	switch (meProgram)
	{
	case BP_Image:
		return mcImage.GetFile();
	case BP_Executable:
		return mcExecutable.GetFile();
	case BP_Module:
		return mcModule.GetFile();
	case BP_Coprocessor:
		return mcCoprocessor.GetFile();
	default:
		return (char*)"";
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The highest address the build's link may place anything at, zero for
// none (or if it doesn't link).
//
//////////////////////////////////////////////////////////////////////////
uint32 CBuildConfiguration::GetProgramLimit(void)
{
	switch (meProgram)
	{
	case BP_Image:
		return mcImage.GetLimit();
	case BP_Executable:
		return mcExecutable.GetLimit();
	case BP_Module:
		return mcModule.GetLimit();
	case BP_Coprocessor:
		return mcCoprocessor.GetLimit();
	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A file debugging loads into the waiting emulator at uiAddress before
// anything runs (a kernal ROM for a program).  A full path: a run
// configuration's, made full (CBuildWorkspace::ApplyRunConfiguration).
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::AddLoad(const char* szFile, uint32 uiAddress)
{
	maszLoadFiles.Add(szFile);
	mauiLoadAddresses.Add(uiAddress);
}


//////////////////////////////////////////////////////////////////////////
//
// A program whose line table debugging reads without loading it (the
// kernal, OS.SYS, that the boot loader loads from the card), its source
// breakpoints in the space szSpace ("Kernel" if NULL or empty), and the
// file on the card that should be it (szCardPath, NULL or empty for none
// to check).  A full path, as a load's.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::AddLines(const char* szFile, const char* szSpace, const char* szCardPath)
{
	maszLinesFiles.Add(szFile);
	maszLinesSpaces.Add((szSpace && szSpace[0]) ? szSpace : BUILD_CONFIGURATION_LINES_DEFAULT_SPACE);
	maszLinesCardPaths.Add(szCardPath ? szCardPath : "");
}


size CBuildConfiguration::NumLines(void) const						{ return maszLinesFiles.NumElements(); }
char* CBuildConfiguration::GetLinesFile(size uiIndex)			{ return maszLinesFiles.GetText(uiIndex); }
char* CBuildConfiguration::GetLinesSpace(size uiIndex)			{ return maszLinesSpaces.GetText(uiIndex); }
char* CBuildConfiguration::GetLinesCardPath(size uiIndex)		{ return maszLinesCardPaths.GetText(uiIndex); }
size CBuildConfiguration::NumLoads(void) const						{ return maszLoadFiles.NumElements(); }
char* CBuildConfiguration::GetLoadFile(size uiIndex)			{ return maszLoadFiles.GetText(uiIndex); }
uint32 CBuildConfiguration::GetLoadAddress(size uiIndex)		{ return *mauiLoadAddresses.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The SD card image (a full path, as a load's) debugging
// writes the executable onto, as szPath on its FAT volume; NULL or "" for
// none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetCard(const char* szCard, const char* szPath)
{
	mszCard.Set(szCard ? szCard : "");
	mszCardPath.Set(szPath ? szPath : "");
}


bool CBuildConfiguration::HasCard(void) const		{ return !mszCard.Empty() && !mszCardPath.Empty(); }
const char* CBuildConfiguration::GetCard(void) const	{ return mszCard.Text(); }
const char* CBuildConfiguration::GetCardPath(void) const	{ return mszCardPath.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// What a run does to the card first, and where the card it made is kept:
// full paths, from the run configuration and its card file.
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfiguration::SetCardBase(const char* szBase)						{ mszCardBase.Set(szBase ? szBase : ""); }
const char* CBuildConfiguration::GetCardBase(void) const						{ return mszCardBase.Text(); }
void CBuildConfiguration::AddCardFolder(const char* szSource, const char* szPath)	{ maszCardFolderSources.Add(szSource); maszCardFolderPaths.Add(szPath); }
size CBuildConfiguration::NumCardFolders(void) const							{ return maszCardFolderSources.NumElements(); }
char* CBuildConfiguration::GetCardFolderSource(size uiIndex)					{ return maszCardFolderSources.GetText(uiIndex); }
char* CBuildConfiguration::GetCardFolderPath(size uiIndex)						{ return maszCardFolderPaths.GetText(uiIndex); }
void CBuildConfiguration::AddCardFile(const char* szSource, const char* szPath)	{ maszCardFileSources.Add(szSource); maszCardFilePaths.Add(szPath); }
size CBuildConfiguration::NumCardFiles(void) const								{ return maszCardFileSources.NumElements(); }
char* CBuildConfiguration::GetCardFileSource(size uiIndex)						{ return maszCardFileSources.GetText(uiIndex); }
char* CBuildConfiguration::GetCardFilePath(size uiIndex)						{ return maszCardFilePaths.GetText(uiIndex); }
void CBuildConfiguration::AddStartUpLine(const char* szLine)					{ maszStartUp.Add(szLine); }
size CBuildConfiguration::NumStartUpLines(void) const							{ return maszStartUp.NumElements(); }
char* CBuildConfiguration::GetStartUpLine(size uiIndex)							{ return maszStartUp.GetText(uiIndex); }
void CBuildConfiguration::SetKeepCard(const char* szKeepCard)					{ mszKeepCard.Set(szKeepCard ? szKeepCard : ""); }
const char* CBuildConfiguration::GetKeepCard(void) const						{ return mszKeepCard.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// Whether what it builds is put on its card for the HCP65 to load: an
// executable (a program), a module (a driver), a coprocessor program
// (which a program loads) or an image (the kernal, \OS\OS.SYS, which the
// boot loader loads), with a Card.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildConfiguration::IsOnCard(void) const
{
	return ((meProgram == BP_Executable) || (meProgram == BP_Module) || (meProgram == BP_Coprocessor) || (meProgram == BP_Image)) && HasCard();
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration of a project that this one builds, given the one its
// solution configuration asks for (szName, "Release|x64").  A toolchain
// with a platform of its own builds the project's configuration of that
// name on its own platform (Release|GCC-x64, Release|SFT65C816:
// GetPlatform) if the project has one, whichever
// was asked for; else the one asked for; else, asked for its own that the
// project hasn't, the one it would be built like.  NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
CVcxConfiguration* CBuildConfiguration::FindProjectConfiguration(CVcxProject* pcProject, const char* szName) const
{
	CVcxConfiguration*	pcConfiguration;
	const char*			szPlatform;
	const char*			szBar;
	CChars				szOther;

	pcConfiguration = pcProject->FindConfiguration(szName);
	szPlatform = GetPlatform();
	szBar = strchr(szName, '|');
	if (!szPlatform || !szBar || (pcConfiguration && pcConfiguration->IsToolchain()))
	{
		return pcConfiguration;
	}

	szOther.Init();
	szOther.Append(szName, (size)(szBar + 1 - szName));
	szOther.Append(szPlatform);
	if (pcProject->FindConfiguration(szOther.Text()))
	{
		pcConfiguration = pcProject->FindConfiguration(szOther.Text());
	}
	else if (!pcConfiguration && GetVcxToolchainBasePlatform(szBar + 1))
	{
		szOther.Clear();
		szOther.Append(szName, (size)(szBar + 1 - szName));
		szOther.Append(GetVcxToolchainBasePlatform(szBar + 1));
		pcConfiguration = pcProject->FindConfiguration(szOther.Text());
	}
	szOther.Kill();
	return pcConfiguration;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, of a solution's project: the one asked for is its row's for
// this one's solution configuration, or without a row that name itself.
//
//////////////////////////////////////////////////////////////////////////
CVcxConfiguration* CBuildConfiguration::FindProjectConfiguration(CVcxSolutionProject* pcSolutionProject) const
{
	CVcxSolutionProjectConfiguration*	pcRow;

	pcRow = pcSolutionProject->FindConfiguration(GetSolutionConfiguration());
	return FindProjectConfiguration(pcSolutionProject->GetProject(), (pcRow != NULL) ? pcRow->GetProjectConfiguration() : GetSolutionConfiguration());
}

