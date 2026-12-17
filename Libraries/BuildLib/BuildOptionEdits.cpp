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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "VisualStudioLib/VcxProjectConfigurations.h"
#include "VisualStudioLib/VcxPropertySetting.h"
#include "VisualStudioLib/VcxSetting.h"
#include "VisualStudioLib/VcxSolutionRows.h"
#include "VisualStudioLib/VcxText.h"
#include "BuildOptionEdits.h"


#define BUILD_OPTION_COMPILE	"HCP65Compile"
#define BUILD_OPTION_LINK		"HCP65Link"
#define BUILD_OPTION_PROPERTY		""					//A property of the project, not a tool's setting (SBuildOption::szTool),
#define BUILD_OPTION_CONFIGURATION	"Configuration"		//or one of its configuration's own, read before its sheets.


//The whole program's compile options, each project's own, then what the program is linked into.
static const SBuildOption gasBuildOptions[] =
{
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_NO_FLOATS, "No floating point", true, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_MATH_TABLES, "Maths tables in memory", true, true, "true", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_PREFER_SIZE, "Prefer size to speed", true, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_EXCEPTIONS, "C++ exceptions", true, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_KEEP_UNUSED_OBJECTS, "Keep unused globals that are made or destroyed", true, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_STUB_MISSING, "A missing function stops the program, not the build", true, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_USE_PROFILE, "Built with the profile beside the project", true, true, "true", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_DEBUG, "Built for the debugger", false, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_UNOPTIMISED, "Compiled without the optimiser", false, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_WARN_MISSING_OVERRIDE, "Warn about overrides not declared override", false, true, "true", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_WARN_STRING_TO_POINTER, "Warn when a string literal becomes a char*", false, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_WARN_NARROWING, "Warn when a value becomes a narrower integer", false, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_MULTI_WORD_CASTS, "Accept casts like unsigned int(3)", false, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_COMPILE, BUILD_CONFIGURATION_C_CONVERSIONS, "C sources: void* and numbers convert as in C", false, true, "false", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, BUILD_CONFIGURATION_EXECUTABLE, "Executable", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, BUILD_CONFIGURATION_MODULE, "Module", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, BUILD_CONFIGURATION_COPROCESSOR, "Coprocessor program", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, BUILD_CONFIGURATION_IMAGE, "Image", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Entry", "Entry", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Limit", "Limit", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Symbols", "Executable's symbols", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Size", "Image's size", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Fill", "Image's fill", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Load", "Image's load address", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Text", "Image's text address", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "Regions", "Image's regions", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "HexFile", "Image's Intel hex file", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "LateFile", "Image's late code file", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "LateRegion", "Image's late code region", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "LateEntries", "Image's late code entries", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "SeldomFile", "Image's seldom code file", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "SeldomEntries", "Image's seldom code entries", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },
	{ BUILD_OPTION_LINK, "SeldomForbidden", "Roots seldom code is forbidden to", true, false, "", BOK_HCP65, false, '\0', NULL, NULL },

	//The defines and include directories an HCP65 build compiles a project with (CHCP65Build: ClCompile's).
	{ "ClCompile", "PreprocessorDefinitions", "Defines", false, false, "", BOK_HCP65, true, ';', NULL, NULL },
	{ "ClCompile", "AdditionalIncludeDirectories", "Additional include directories", false, false, "", BOK_HCP65, true, ';', NULL, NULL },
	{ BUILD_OPTION_PROPERTY, "IncludePath", "Include directories", false, false, "", BOK_HCP65, true, ';', NULL, NULL },

	//g++'s: what CGCCBuild reads of a project's GCC-x64 configuration.
	{ "Link", "AdditionalDependencies", "Libraries linked", true, false, "", BOK_GCC, true, ';', NULL, NULL },
	{ "Link", "AdditionalOptions", "Linker options", true, false, "", BOK_GCC, true, ' ', NULL, NULL },
	{ "ClCompile", "PreprocessorDefinitions", "Defines", false, false, "", BOK_GCC, true, ';', NULL, NULL },
	{ "ClCompile", "AdditionalIncludeDirectories", "Additional include directories", false, false, "", BOK_GCC, true, ';', NULL, NULL },
	{ BUILD_OPTION_PROPERTY, "IncludePath", "Include directories", false, false, "", BOK_GCC, true, ';', NULL, NULL },
	{ "ClCompile", "AdditionalOptions", "Compiler options", false, false, "", BOK_GCC, true, ' ', NULL, NULL },

	//MSVC's (stages 2 and 3): every setting of Visual Studio's property pages, the project's own and each tool's,
	//from its own descriptions of them (MakeMSVCOptions.py writes the file).  One whose tool is "" is a property of
	//the project and one whose tool is "Configuration" a property of a configuration's own (IsBuildProperty).
	#include "BuildOptionsMSVC.inc"
};


//Whether an option is a property of the project, and one of its configuration's own.
static bool IsBuildProperty(const SBuildOption* psOption) { return (psOption->szTool[0] == '\0') || (StringCompare(psOption->szTool, BUILD_OPTION_CONFIGURATION) == 0); }
static bool IsBuildConfigurationProperty(const SBuildOption* psOption) { return StringCompare(psOption->szTool, BUILD_OPTION_CONFIGURATION) == 0; }


//Whether an option has a tool to be named with: the HCP65 compiler's and linker's own, and the properties, haven't.
static bool HasBuildOptionTool(const SBuildOption* psOption)
{
	return !IsBuildProperty(psOption) && (StringCompare(psOption->szTool, BUILD_OPTION_COMPILE) != 0) && (StringCompare(psOption->szTool, BUILD_OPTION_LINK) != 0);
}


//An option's name as a configuration keeps it: "ClCompile.Optimization", and a property's own, "IncludePath".
static void GetBuildOptionProperty(const SBuildOption* psOption, CChars* pszDest)
{
	pszDest->Set("");
	if (!IsBuildProperty(psOption))
	{
		pszDest->Append(psOption->szTool)->Append('.');
	}
	pszDest->Append(psOption->szName);
}


//How a line names the setting itself, to add to what is said before it: %(AdditionalOptions), and $(IncludePath)
//for a property.
static void GetBuildOptionItself(const SBuildOption* psOption, CChars* pszDest)
{
	pszDest->Set(IsBuildProperty(psOption) ? "$(" : "%(");
	pszDest->Append(psOption->szName)->Append(')');
}


//An option's line set in a file in place, or taken away (NULL): a tool's setting or a property.
static bool SetBuildOptionLine(const SBuildOption* psOption, const char* szFile, const char* szCondition, const char* szValue)
{
	if (IsBuildProperty(psOption))
	{
		return SetVcxProperty(szFile, szCondition, psOption->szName, szValue, IsBuildConfigurationProperty(psOption));
	}
	return SetVcxSetting(szFile, szCondition, psOption->szTool, psOption->szName, szValue);
}


size NumBuildOptions(void) { return sizeof(gasBuildOptions) / sizeof(SBuildOption); }
const SBuildOption* GetBuildOption(size uiIndex) { return &gasBuildOptions[uiIndex]; }


//////////////////////////////////////////////////////////////////////////
//
// The option called szName ("NoFloats", or with its tool,
// "ClCompile.Optimization": GetBuildOptionKey), of a kind's if one is
// given: the toolchains each have a ClCompile.PreprocessorDefinitions.
// Without a kind the first of that name.  MAX_SIZE if none is.
//
//////////////////////////////////////////////////////////////////////////
size FindBuildOption(const char* szName, EBuildOptionKind eKind)
{
	const char*	szDot;
	size		i;

	szDot = strchr(szName, '.');
	for (i = 0; i < NumBuildOptions(); i++)
	{
		if ((eKind != BOK_NumKinds) && (gasBuildOptions[i].eKind != eKind))
		{
			continue;
		}
		if (szDot)
		{
			if ((strlen(gasBuildOptions[i].szTool) == (size)(szDot - szName)) && (strncmp(gasBuildOptions[i].szTool, szName, szDot - szName) == 0) && (StringCompare(gasBuildOptions[i].szName, szDot + 1) == 0))
			{
				return i;
			}
		}
		else if (!HasBuildOptionTool(&gasBuildOptions[i]) && (StringCompare(gasBuildOptions[i].szName, szName) == 0))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// What an option is called where one name must say which of its kind it
// is: an HCP65 compiler's or linker's own by its name, which no other has
// ("NoFloats"), and any other by its tool and name
// ("ClCompile.AdditionalOptions": Link has one too).  FindBuildOption
// finds either.
//
//////////////////////////////////////////////////////////////////////////
void GetBuildOptionKey(size uiIndex, CChars* pszDest)
{
	pszDest->Set("");
	if (HasBuildOptionTool(&gasBuildOptions[uiIndex]))
	{
		pszDest->Append(gasBuildOptions[uiIndex].szTool)->Append('.');
	}
	pszDest->Append(gasBuildOptions[uiIndex].szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of options a platform's configurations have ("HCP65C816",
// "GCC-x64"; any other, "x64", is MSVC's); false with no platform.
//
//////////////////////////////////////////////////////////////////////////
bool GetBuildOptionKind(const char* szPlatform, EBuildOptionKind* peKind)
{
	EBuildToolchain	eToolchain;

	if (szPlatform[0] == '\0')
	{
		return false;
	}
	if (!CBuildConfiguration::FindToolchainOfPlatform(szPlatform, &eToolchain))
	{
		//Any other platform is Visual Studio's own (Win32, x64).
		eToolchain = BT_MSVC;
	}
	if ((eToolchain == BT_W65C816) || (eToolchain == BT_65C64))
	{
		*peKind = BOK_HCP65;
		return true;
	}
	if (eToolchain == BT_GCC)
	{
		*peKind = BOK_GCC;
		return true;
	}
	if (eToolchain == BT_MSVC)
	{
		*peKind = BOK_MSVC;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdit::Init(void)
{
	int	i;

	for (i = 0; i < BOP_NumPlaces; i++)
	{
		mabSet[i] = false;
		mabEdited[i] = false;
		maszValues[i].Init();
		maszFiles[i].Init();
		maszConditions[i].Init();
	}
	muiSheetProjects = 0;
	mbConfigurationRead = false;
	mePlace = BOP_Default;
	mszValue.Init();
	mbEdited = false;
}


void CBuildOptionEdit::Kill(void)
{
	int	i;

	mszValue.Kill();
	for (i = 0; i < BOP_NumPlaces; i++)
	{
		maszConditions[i].Kill();
		maszFiles[i].Kill();
		maszValues[i].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildProjectOptionEdits::Init(void)
{
	mszName.Init();
	mszFile.Init();
	mszGuid.Init();
	mszRow.Init();
	mszConfiguration.Init();
	mszPlatform.Init();
	mbStartup = false;
	masOptions.Init();
}


void CBuildProjectOptionEdits::Kill(void)
{
	size	i;

	for (i = 0; i < masOptions.NumElements(); i++)
	{
		masOptions.Get(i)->Kill();
	}
	masOptions.Kill();
	mszPlatform.Kill();
	mszConfiguration.Kill();
	mszRow.Kill();
	mszGuid.Kill();
	mszFile.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildConfigurationOptionEdits::Init(void)
{
	mszName.Init();
	mszSource.Init();
	mszPlatform.Init();
	masProjects.Init();
	muiStartup = MAX_SIZE;
}


void CBuildConfigurationOptionEdits::Kill(void)
{
	size	i;

	for (i = 0; i < masProjects.NumElements(); i++)
	{
		masProjects.Get(i)->Kill();
	}
	masProjects.Kill();
	mszPlatform.Kill();
	mszSource.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The solution isn't held.  szStartupProject is the name of the project
// whose options are the whole program's; NULL or empty if there is none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::Init(CVcxSolution* pcSolution, const char* szStartupProject)
{
	mpcSolution = pcSolution;
	mszStartupProject.Init(szStartupProject ? szStartupProject : "");
	mapcConfigurations.Init();
}


void CBuildOptionEdits::Kill(void)
{
	while (mapcConfigurations.NumElements() > 0)
	{
		Remove(mapcConfigurations.NumElements() - 1);
	}
	mapcConfigurations.Kill();
	mszStartupProject.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is before a configuration's |, or all of it if it has none.
//
//////////////////////////////////////////////////////////////////////////
static void GetConfigurationPart(const char* szName, CChars* pszDest)
{

	pszDest->Set("");
	AppendVcxConfiguration(szName, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The solution configuration szName, its projects read as szSource's rows
// build them (szName itself, or the one a new configuration copies).
// The options are its toolchain's (GetBuildOptionKind).  Returns its
// index.
//
//////////////////////////////////////////////////////////////////////////
size CBuildOptionEdits::Add(const char* szName, const char* szSource)
{
	CBuildConfigurationOptionEdits*		pcConfiguration;
	CVcxSolutionProject*				pcSolutionProject;
	CVcxSolutionProjectConfiguration*	pcRow;
	EBuildToolchain						eToolchain;
	EBuildOptionKind					eKind;
	size								i;
	const char*							szPlatform;

	pcConfiguration = NewMalloc<CBuildConfigurationOptionEdits>();
	new(pcConfiguration) CBuildConfigurationOptionEdits();
	pcConfiguration->Init();
	pcConfiguration->mszName.Set(szName);
	pcConfiguration->mszSource.Set(szSource);
	szPlatform = FindVcxPlatform(szSource);
	pcConfiguration->mszPlatform.Set(szPlatform ? szPlatform : "");
	mapcConfigurations.Add(pcConfiguration);

	if (szPlatform && GetBuildOptionKind(szPlatform, &eKind))
	{
		eToolchain = BT_MSVC;
		CBuildConfiguration::FindToolchainOfPlatform(szPlatform, &eToolchain);
		for (i = 0; i < mpcSolution->NumProjects(); i++)
		{
			pcSolutionProject = mpcSolution->GetProject(i);
			if (pcSolutionProject->IsVcxProject() && pcSolutionProject->IsLoaded())
			{
				pcRow = pcSolutionProject->FindConfiguration(szSource);
				if ((pcRow == NULL) || pcRow->IsBuild())
				{
					ReadProject(pcConfiguration, pcSolutionProject, pcRow, eToolchain);
				}
			}
		}
		//A project that says nothing of its own has the program's: known once every project is read.
		for (i = 0; i < pcConfiguration->masProjects.NumElements(); i++)
		{
			SetWhereSet(pcConfiguration, pcConfiguration->masProjects.Get(i), NULL, MAX_SIZE);
		}
		ShareEdits(mapcConfigurations.NumElements() - 1);
	}
	return mapcConfigurations.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The configurations' edits not written yet, of lines the one at
// uiConfiguration (just read from the disk) reads too, made its as well,
// as an edit is made the others' (Changed): a copy shows what the one it
// copies shows (CleanupPlan3 P3: it showed the disk's).
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::ShareEdits(size uiConfiguration)
{
	CBuildProjectOptionEdits*	pcProject;
	CBuildOptionEdit*			pcEdit;
	size						i;
	size						j;
	size						k;
	int							iPlace;

	for (i = 0; i < mapcConfigurations.NumElements(); i++)
	{
		for (j = 0; (i != uiConfiguration) && (j < mapcConfigurations.GetPtr(i)->masProjects.NumElements()); j++)
		{
			pcProject = mapcConfigurations.GetPtr(i)->masProjects.Get(j);
			for (k = 0; k < pcProject->masOptions.NumElements(); k++)
			{
				pcEdit = pcProject->masOptions.Get(k);
				if (!pcEdit->mbEdited)
				{
					continue;
				}
				for (iPlace = BOP_Configuration; iPlace < BOP_Program; iPlace++)
				{
					//Each place an edit changed: the place of one that is a value, each edited place's of one that adds up.
					if ((GetBuildOption(k)->bAdds ? pcEdit->mabEdited[iPlace] : (pcEdit->mePlace == iPlace)) && ((iPlace != BOP_Configuration) || !NeedsOwnConfiguration(i, j)))
					{
						Changed(pcEdit, k, (EBuildOptionPlace)iPlace, pcEdit->mabSet[iPlace], pcEdit->maszValues[iPlace].Text());
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::Remove(size uiConfiguration)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;

	pcConfiguration = mapcConfigurations.GetPtr(uiConfiguration);
	pcConfiguration->Kill();
	free(pcConfiguration);
	mapcConfigurations.RemoveAt(uiConfiguration);
}


void CBuildOptionEdits::SetName(size uiConfiguration, const char* szName) { mapcConfigurations.GetPtr(uiConfiguration)->mszName.Set(szName); }
size CBuildOptionEdits::NumConfigurations(void) const { return mapcConfigurations.NumElements(); }
CBuildConfigurationOptionEdits* CBuildOptionEdits::GetConfiguration(size uiConfiguration) { return mapcConfigurations.GetPtr(uiConfiguration); }
size CBuildOptionEdits::NumProjects(size uiConfiguration) { return mapcConfigurations.GetPtr(uiConfiguration)->masProjects.NumElements(); }
CBuildProjectOptionEdits* CBuildOptionEdits::GetProject(size uiConfiguration, size uiProject) { return mapcConfigurations.GetPtr(uiConfiguration)->masProjects.Get(uiProject); }
size CBuildOptionEdits::GetStartupProject(size uiConfiguration) { return mapcConfigurations.GetPtr(uiConfiguration)->muiStartup; }
CBuildOptionEdit* CBuildOptionEdits::GetEdit(size uiConfiguration, size uiProject, size uiOption) { return GetProject(uiConfiguration, uiProject)->masOptions.Get(uiOption); }


//////////////////////////////////////////////////////////////////////////
//
// A project as the configuration builds it: the project configuration its
// row names, or the one of the configuration's own name without a row,
// read on the toolchain's platform as a build reads it
// (CBuildConfiguration::FindProjectConfiguration).
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::ReadProject(CBuildConfigurationOptionEdits* pcConfiguration, CVcxSolutionProject* pcSolutionProject, CVcxSolutionProjectConfiguration* pcRow, EBuildToolchain eToolchain)
{
	CBuildProjectOptionEdits*	pcProject;
	CBuildConfiguration			cBuilt;
	CVcxConfiguration*			pcProjectConfiguration;
	EBuildOptionKind			eKind;
	const char*					szRow;
	size						i;

	szRow = pcRow ? pcRow->GetProjectConfiguration() : pcConfiguration->mszSource.Text();
	cBuilt.Init(pcConfiguration->mszSource.Text(), eToolchain, pcConfiguration->mszSource.Text());
	pcProjectConfiguration = cBuilt.FindProjectConfiguration(pcSolutionProject->GetProject(), szRow);
	cBuilt.Kill();

	pcProject = pcConfiguration->masProjects.Add();
	pcProject->Init();
	pcProject->mszName.Set(pcSolutionProject->GetName());
	pcProject->mszFile.Set(pcSolutionProject->GetProject()->GetFileName());
	pcProject->mszGuid.Set(pcSolutionProject->GetGuid());
	pcProject->mszRow.Set(pcRow ? szRow : "");
	if (pcProjectConfiguration)
	{
		pcProject->mszConfiguration.Set(pcProjectConfiguration->GetConfiguration());
		pcProject->mszPlatform.Set(pcProjectConfiguration->GetPlatform());
	}
	else
	{
		GetConfigurationPart(szRow, &pcProject->mszConfiguration);
		pcProject->mszPlatform.Set(pcConfiguration->mszPlatform);
	}
	pcProject->mbStartup = mszStartupProject.Equals(pcSolutionProject->GetName());
	if (pcProject->mbStartup)
	{
		pcConfiguration->muiStartup = pcConfiguration->masProjects.NumElements() - 1;
	}
	//Every option has an edit, at its index; those of another toolchain are left as nothing says them.
	GetBuildOptionKind(pcConfiguration->mszPlatform.Text(), &eKind);
	for (i = 0; i < NumBuildOptions(); i++)
	{
		pcProject->masOptions.Add()->Init();
		if (GetBuildOption(i)->eKind == eKind)
		{
			ReadOption(pcConfiguration, pcProject, pcProjectConfiguration, i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What each place says of an option, from where the project's
// configuration was given it (CVcxConfiguration's sources): a line of the
// project's own is its one configuration's, its platform's or another's by
// its condition, and anything else's is a sheet's.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::ReadOption(CBuildConfigurationOptionEdits* pcConfiguration, CBuildProjectOptionEdits* pcProject, CVcxConfiguration* pcProjectConfiguration, size uiOption)
{
	CArrayTemplatePtr<CVcxSettingSource>	apcSources;
	CVcxSettingSource*						pcSource;
	CBuildOptionEdit*						pcEdit;
	const SBuildOption*						psOption;
	CChars									szName;
	CChars									szValue;
	CChars									szOwn;
	EVcxCondition							eCondition;
	EBuildOptionPlace						ePlace;
	const char*								szPlatform;
	size									i;
	int										j;

	psOption = GetBuildOption(uiOption);
	pcEdit = pcProject->masOptions.Get(uiOption);

	//A toolchain's configuration has the include directories of the one it is read beside (CVcxConfiguration::
	//GetProperty), Release|Win32's for Release|HCP65C816: those lines are the ones to show and to write.
	szPlatform = pcProject->mszPlatform.Text();
	if (((StringCompare(psOption->szName, "IncludePath") == 0) || (StringCompare(psOption->szName, "AdditionalIncludeDirectories") == 0)) && GetVcxToolchainBasePlatform(szPlatform))
	{
		szPlatform = GetVcxToolchainBasePlatform(szPlatform);
	}
	szOwn.Init(pcProject->mszConfiguration);
	szOwn.Append('|')->Append(szPlatform);

	pcEdit->mabSet[BOP_Default] = true;
	pcEdit->maszValues[BOP_Default].Set(psOption->szDefault);
	pcEdit->maszFiles[BOP_Configuration].Set(pcProject->mszFile);
	pcEdit->maszConditions[BOP_Configuration].Set("'$(Configuration)|$(Platform)'=='");
	pcEdit->maszConditions[BOP_Configuration].Append(szOwn)->Append('\'');
	pcEdit->maszFiles[BOP_Platform].Set(pcProject->mszFile);
	pcEdit->maszConditions[BOP_Platform].Set("'$(Platform)'=='");
	pcEdit->maszConditions[BOP_Platform].Append(szPlatform)->Append('\'');

	szName.Init();
	GetBuildOptionProperty(psOption, &szName);
	apcSources.Init();
	if (pcProjectConfiguration)
	{
		pcProjectConfiguration->GetSources(szName.Text(), &apcSources);
	}
	for (i = 0; i < apcSources.NumElements(); i++)
	{
		pcSource = apcSources.GetPtr(i);
		ePlace = BOP_Sheet;
		if (pcSource->mszFile.Equals(pcProject->mszFile))
		{
			szValue.Init();
			eCondition = pcSource->mszCondition.Empty() ? VCC_Other : ParseVcxCondition(pcSource->mszCondition.Text(), &szValue);
			if ((eCondition == VCC_Both) && szValue.Equals(szOwn))
			{
				ePlace = BOP_Configuration;
			}
			else if ((eCondition == VCC_Platform) && szValue.Equals(szPlatform))
			{
				ePlace = BOP_Platform;
			}
			else
			{
				ePlace = BOP_Project;
			}
			szValue.Kill();
		}
		if ((ePlace == BOP_Sheet) && psOption->bAdds && pcEdit->mabSet[BOP_Sheet])
		{
			//Another line of the sheets': the ones read before it move down a place, the first forgotten after three.
			for (j = BOP_Sheet3; j > BOP_Sheet; j--)
			{
				pcEdit->mabSet[j] = pcEdit->mabSet[j - 1];
				pcEdit->maszValues[j].Set(pcEdit->maszValues[j - 1]);
				pcEdit->maszFiles[j].Set(pcEdit->maszFiles[j - 1]);
				pcEdit->maszConditions[j].Set(pcEdit->maszConditions[j - 1]);
			}
		}
		pcEdit->mabSet[ePlace] = true;
		pcEdit->maszValues[ePlace].Set(pcSource->mszValue);
		pcEdit->maszFiles[ePlace].Set(pcSource->mszFile);
		pcEdit->maszConditions[ePlace].Set(pcSource->mszCondition);
		pcEdit->mePlace = ePlace;
	}
	if (pcEdit->mabSet[BOP_Sheet])
	{
		pcEdit->muiSheetProjects = CountSheetProjects(pcEdit->maszFiles[BOP_Sheet].Text());
	}
	pcEdit->mbConfigurationRead = pcEdit->mabSet[BOP_Configuration];
	if (psOption->bAdds)
	{
		//The line shown first is the project's own, the most particular it has, or its line for the platform though
		//it has none yet: what is typed is then the project's, and a sheet's line is changed only by choosing it.
		pcEdit->mePlace = BOP_Platform;
		for (j = BOP_Project; j >= BOP_Configuration; j--)
		{
			if (pcEdit->mabSet[j])
			{
				pcEdit->mePlace = (EBuildOptionPlace)j;
			}
		}
		pcEdit->mszValue.Set(pcEdit->mabSet[pcEdit->mePlace] ? pcEdit->maszValues[pcEdit->mePlace].Text() : "");
	}
	else if (apcSources.NumElements() > 0)
	{
		pcEdit->mszValue.Set(pcEdit->maszValues[pcEdit->mePlace]);
	}
	else
	{
		pcEdit->mePlace = BOP_Default;
		pcEdit->mszValue.Set(psOption->szDefault);
	}
	apcSources.Kill();
	szName.Kill();
	szOwn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the solution's projects import a sheet.
//
//////////////////////////////////////////////////////////////////////////
size CBuildOptionEdits::CountSheetProjects(const char* szSheet)
{
	CVcxProject*	pcProject;
	size			uiCount;
	size			i;
	size			j;

	uiCount = 0;
	for (i = 0; i < mpcSolution->NumProjects(); i++)
	{
		pcProject = mpcSolution->GetProject(i)->IsLoaded() ? mpcSolution->GetProject(i)->GetProject() : NULL;
		for (j = 0; pcProject && (j < pcProject->NumSheets()); j++)
		{
			if (StringCompare(pcProject->GetSheet(j), szSheet) == 0)
			{
				uiCount++;
				break;
			}
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Where an option's value is from when nothing of the project's own says
// it: a sheet that does; else, for an option of a project's own code in a
// project that isn't the startup project, the program; else its default.
//
//////////////////////////////////////////////////////////////////////////
EBuildOptionPlace CBuildOptionEdits::GetBasePlace(CBuildConfigurationOptionEdits* pcConfiguration, CBuildProjectOptionEdits* pcProject, CBuildOptionEdit* pcEdit, size uiOption)
{
	if (pcEdit->mabSet[BOP_Sheet])
	{
		return BOP_Sheet;
	}
	//Only the HCP65 compiler gives a project that says nothing of its own code what the program has.
	return ((pcConfiguration->muiStartup != MAX_SIZE) && !pcProject->mbStartup && !GetBuildOption(uiOption)->bProgram && (GetBuildOption(uiOption)->eKind == BOK_HCP65)) ? BOP_Program : BOP_Default;
}


//////////////////////////////////////////////////////////////////////////
//
// An edit's place and value from what the places say: the most particular
// that is set, else its base.  With no edit, every option of the project
// that hasn't been edited (uiOption is then ignored).
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::SetWhereSet(CBuildConfigurationOptionEdits* pcConfiguration, CBuildProjectOptionEdits* pcProject, CBuildOptionEdit* pcEdit, size uiOption)
{
	static const EBuildOptionPlace	aePlaces[] = { BOP_Configuration, BOP_Platform, BOP_Project };
	size							i;
	int								j;

	if (pcEdit == NULL)
	{
		for (i = 0; i < pcProject->masOptions.NumElements(); i++)
		{
			pcEdit = pcProject->masOptions.Get(i);
			if (!GetBuildOption(i)->bAdds && !pcEdit->mbEdited && !pcEdit->mabSet[BOP_Configuration] && !pcEdit->mabSet[BOP_Platform] && !pcEdit->mabSet[BOP_Project])
			{
				SetWhereSet(pcConfiguration, pcProject, pcEdit, i);
			}
		}
		return;
	}
	for (j = 0; j < 3; j++)
	{
		if (pcEdit->mabSet[aePlaces[j]])
		{
			pcEdit->mePlace = aePlaces[j];
			pcEdit->mszValue.Set(pcEdit->maszValues[aePlaces[j]]);
			return;
		}
	}
	pcEdit->mePlace = GetBasePlace(pcConfiguration, pcProject, pcEdit, uiOption);
	pcEdit->mszValue.Set((pcEdit->mePlace == BOP_Program) ? "" : pcEdit->maszValues[pcEdit->mePlace].Text());
}


//////////////////////////////////////////////////////////////////////////
//
// An option's value.  One that is the program's is the startup project's,
// as it is now.
//
//////////////////////////////////////////////////////////////////////////
const char* CBuildOptionEdits::GetValue(size uiConfiguration, size uiProject, size uiOption)
{
	CBuildOptionEdit*	pcEdit;
	size				uiStartup;

	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	uiStartup = GetStartupProject(uiConfiguration);
	if ((pcEdit->mePlace == BOP_Program) && (uiStartup != MAX_SIZE) && (uiStartup != uiProject))
	{
		return GetValue(uiConfiguration, uiStartup, uiOption);
	}
	return pcEdit->mszValue.Text();
}


EBuildOptionPlace CBuildOptionEdits::GetPlace(size uiConfiguration, size uiProject, size uiOption) { return GetEdit(uiConfiguration, uiProject, uiOption)->mePlace; }


//////////////////////////////////////////////////////////////////////////
//
// The places an option's value can be from, the most particular first:
// the project's own for the one configuration and for the platform, a
// line of the project's with another condition if it has one, and its
// base (GetBasePlace); then, of an option that adds up, the sheets' other
// lines.  paePlaces has room for BOP_NumPlaces.
//
//////////////////////////////////////////////////////////////////////////
size CBuildOptionEdits::GetPlaces(size uiConfiguration, size uiProject, size uiOption, EBuildOptionPlace* paePlaces)
{
	CBuildOptionEdit*	pcEdit;
	size				uiCount;

	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	uiCount = 0;
	paePlaces[uiCount++] = BOP_Configuration;
	if (!IsBuildConfigurationProperty(GetBuildOption(uiOption)))
	{
		paePlaces[uiCount++] = BOP_Platform;  //A configuration's own property is in its own group alone.
	}
	if (pcEdit->mabSet[BOP_Project])
	{
		paePlaces[uiCount++] = BOP_Project;
	}
	paePlaces[uiCount++] = GetBasePlace(mapcConfigurations.GetPtr(uiConfiguration), GetProject(uiConfiguration, uiProject), pcEdit, uiOption);
	if (pcEdit->mabSet[BOP_Sheet2])
	{
		paePlaces[uiCount++] = BOP_Sheet2;
	}
	if (pcEdit->mabSet[BOP_Sheet3])
	{
		paePlaces[uiCount++] = BOP_Sheet3;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A line for another platform than the configuration's is one it reads
// (a toolchain's include directories are its Win32 pair's): said so,
// " (HCP65C816 reads it)".
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::AppendReadsText(CBuildProjectOptionEdits* pcProject, CChars* pszPlatform, CChars* pszDest)
{
	if (!pszPlatform->Equals(pcProject->mszPlatform))
	{
		pszDest->Append(" (")->Append(pcProject->mszPlatform)->Append(" reads it)");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A place as the dialog says it: "This project, Release only",
// "HCP65Compile.props, 14 projects".
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::GetPlaceText(size uiConfiguration, size uiProject, size uiOption, EBuildOptionPlace ePlace, CChars* pszDest)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;
	CBuildProjectOptionEdits*		pcProject;
	CBuildOptionEdit*				pcEdit;
	const char*						szSeparator;
	CChars							szValue;
	EVcxCondition					eCondition;
	size							uiProjects;

	pcConfiguration = mapcConfigurations.GetPtr(uiConfiguration);
	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	szValue.Init();
	pszDest->Set("");
	if (ePlace == BOP_Configuration)
	{
		//A line the project has for the configuration it is built as, which is called something else and not yet
		//edited, is that one's: said so, as an edit of it gives the project a configuration of this name first.
		GetConfigurationPart(pcConfiguration->mszName.Text(), &szValue);
		pcProject = GetProject(uiConfiguration, uiProject);
		if (pcEdit->mabSet[BOP_Configuration] && !pcEdit->mbEdited && !szValue.Equals(pcProject->mszConfiguration))
		{
			pszDest->Append("This project, ")->Append(pcProject->mszConfiguration)->Append(" only, which ")->Append(szValue)->Append(" is built as");
		}
		else
		{
			pszDest->Append("This project, ")->Append(szValue)->Append(" only");
		}
	}
	else if (ePlace == BOP_Platform)
	{
		//The platform its line is for: the configuration's, or for include directories the one it is read beside.
		ParseVcxCondition(pcEdit->maszConditions[BOP_Platform].Text(), &szValue);
		if (szValue.Empty())
		{
			szValue.Set(GetProject(uiConfiguration, uiProject)->mszPlatform);
		}
		pszDest->Append("This project, every ")->Append(szValue);
		AppendReadsText(GetProject(uiConfiguration, uiProject), &szValue, pszDest);
	}
	else if ((ePlace == BOP_Project) || ((ePlace >= BOP_Sheet) && (ePlace <= BOP_Sheet3)))
	{
		eCondition = pcEdit->maszConditions[ePlace].Empty() ? VCC_Other : ParseVcxCondition(pcEdit->maszConditions[ePlace].Text(), &szValue);
		if (ePlace == BOP_Project)
		{
			pszDest->Append("This project");
		}
		else
		{
			szSeparator = strrchr(pcEdit->maszFiles[ePlace].Text(), FILE_SEPARATOR[0]);
			pszDest->Append(szSeparator ? szSeparator + 1 : pcEdit->maszFiles[ePlace].Text());
			uiProjects = (ePlace == BOP_Sheet) ? pcEdit->muiSheetProjects : CountSheetProjects(pcEdit->maszFiles[ePlace].Text());
			pszDest->Append(", ")->Append((uint32)uiProjects)->Append((uiProjects == 1) ? " project" : " projects");
		}
		if (pcEdit->maszConditions[ePlace].Empty())
		{
			pszDest->Append(", every configuration");
		}
		else if ((eCondition == VCC_Both) || (eCondition == VCC_Configuration))
		{
			//A whole configuration's is said by its name: the platform is the one being looked at.
			if (FindVcxPlatform(szValue.Text()))
			{
				szValue.RemoveEnd(szValue.Find('|'));
			}
			pszDest->Append(", ")->Append(szValue)->Append(" only");
		}
		else if (eCondition == VCC_NotConfiguration)
		{
			pszDest->Append(", every configuration but ")->Append(szValue);
		}
		else if (eCondition == VCC_Platform)
		{
			pszDest->Append(", every ")->Append(szValue);
			AppendReadsText(GetProject(uiConfiguration, uiProject), &szValue, pszDest);
		}
	}
	else if (ePlace == BOP_Program)
	{
		pszDest->Append("The program's (")->Append(mszStartupProject)->Append(")");
	}
	else
	{
		pszDest->Append("Default");
	}
	szValue.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line that an edit sets or takes away is every other edit's that has
// it too: another configuration of the project (its platform's line),
// another project (a sheet's).  Each has what it says now, and one that
// hasn't been edited has its value from wherever that leaves it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::Changed(CBuildOptionEdit* pcOrigin, size uiOption, EBuildOptionPlace ePlace, bool bSet, const char* szValue)
{
	static const EBuildOptionPlace	aePlaces[] = { BOP_Configuration, BOP_Platform, BOP_Project, BOP_Sheet, BOP_Sheet2, BOP_Sheet3 };
	CBuildProjectOptionEdits*		pcProject;
	CBuildOptionEdit*				pcEdit;
	size							i;
	size							j;
	int								k;
	bool							bSame;

	for (i = 0; i < mapcConfigurations.NumElements(); i++)
	{
		for (j = 0; j < mapcConfigurations.GetPtr(i)->masProjects.NumElements(); j++)
		{
			pcProject = mapcConfigurations.GetPtr(i)->masProjects.Get(j);
			pcEdit = pcProject->masOptions.Get(uiOption);
			bSame = false;
			for (k = 0; (pcEdit != pcOrigin) && (k < 6); k++)
			{
				if ((aePlaces[k] == BOP_Configuration) && IsCopiedLineEdited(i, j, uiOption))
				{
					//Its own line to be, edited for it: no longer the line it is a copy of (CleanupPlan3 P3).
					continue;
				}
				if (pcEdit->maszFiles[aePlaces[k]].Equals(pcOrigin->maszFiles[ePlace]) && pcEdit->maszConditions[aePlaces[k]].Equals(pcOrigin->maszConditions[ePlace]) && !pcEdit->maszFiles[aePlaces[k]].Empty())
				{
					bSame = true;
					pcEdit->mabSet[aePlaces[k]] = bSet;
					if (bSet)
					{
						pcEdit->maszValues[aePlaces[k]].Set(szValue);
						if (pcEdit->mePlace == aePlaces[k])
						{
							pcEdit->mszValue.Set(szValue);
						}
					}
					else if (GetBuildOption(uiOption)->bAdds)
					{
						pcEdit->maszValues[aePlaces[k]].Set("");
						if (pcEdit->mePlace == aePlaces[k])
						{
							pcEdit->mszValue.Set("");
						}
					}
				}
			}
			if (bSame && !pcEdit->mbEdited && !GetBuildOption(uiOption)->bAdds)
			{
				SetWhereSet(mapcConfigurations.GetPtr(i), pcProject, pcEdit, uiOption);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new value, where the option's value is from.  The program's and the
// default are no line to change, so the value becomes the project's own
// for the platform.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::SetValue(size uiConfiguration, size uiProject, size uiOption, const char* szValue)
{
	CBuildOptionEdit*	pcEdit;

	if (StringCompare(GetValue(uiConfiguration, uiProject, uiOption), szValue) == 0)
	{
		return;
	}
	if (GetBuildOption(uiOption)->bAdds)
	{
		SetAddedValue(uiConfiguration, uiProject, uiOption, szValue);
		return;
	}
	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	if ((pcEdit->mePlace == BOP_Program) || (pcEdit->mePlace == BOP_Default))
	{
		pcEdit->mePlace = IsBuildConfigurationProperty(GetBuildOption(uiOption)) ? BOP_Configuration : BOP_Platform;
	}
	pcEdit->mszValue.Set(szValue);
	pcEdit->mabSet[pcEdit->mePlace] = true;
	pcEdit->maszValues[pcEdit->mePlace].Set(szValue);
	pcEdit->mbEdited = true;
	if ((pcEdit->mePlace != BOP_Configuration) || !NeedsOwnConfiguration(uiConfiguration, uiProject))
	{
		Changed(pcEdit, uiOption, pcEdit->mePlace, true, szValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A place's line of an option that adds up, as it is written.  One of the
// project's own that doesn't name the setting itself is given the name, so
// it adds to what the sheets say and takes nothing of theirs away: before
// it for options ("-g" is written "%(AdditionalOptions) -g": the project's
// come after the sheets', where one can undo one of theirs), after it for
// a list ("EXTRA;%(PreprocessorDefinitions)").  A sheet's is written as
// it is typed.
//
//////////////////////////////////////////////////////////////////////////
static void GetAddedLine(const SBuildOption* psOption, EBuildOptionPlace ePlace, const char* szValue, CChars* pszDest)
{
	CChars	szItself;

	pszDest->Set(szValue);
	pszDest->StripWhitespace();
	szItself.Init();
	GetBuildOptionItself(psOption, &szItself);
	if ((ePlace <= BOP_Project) && !pszDest->Empty() && !pszDest->Contains(szItself.Text()))
	{
		if (psOption->cSeparator == ' ')
		{
			pszDest->Insert(0, ' ');
			pszDest->Insert(0, szItself.Text());
		}
		else
		{
			pszDest->Append(psOption->cSeparator)->Append(szItself);
		}
	}
	szItself.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A new line for the place looked at, of an option that adds up; with
// nothing in it the place's line is taken away.  It is kept as typed, and
// written as GetAddedLine has it.  With no line anywhere the place is the
// project's own for the platform.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::SetAddedValue(size uiConfiguration, size uiProject, size uiOption, const char* szValue)
{
	CBuildOptionEdit*	pcEdit;
	CChars				szLine;

	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	if (pcEdit->mePlace >= BOP_Program)
	{
		pcEdit->mePlace = BOP_Platform;
	}
	szLine.Init(szValue);
	szLine.StripWhitespace();
	pcEdit->mszValue.Set(szValue);
	pcEdit->mabSet[pcEdit->mePlace] = !szLine.Empty();
	pcEdit->maszValues[pcEdit->mePlace].Set(szValue);
	pcEdit->mabEdited[pcEdit->mePlace] = true;
	pcEdit->mbEdited = true;
	if ((pcEdit->mePlace != BOP_Configuration) || !NeedsOwnConfiguration(uiConfiguration, uiProject))
	{
		Changed(pcEdit, uiOption, pcEdit->mePlace, !szLine.Empty(), szValue);
	}
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All an option that adds up comes to: each place's line from the least
// particular to the most, one that names the setting itself having what
// the ones before it came to where it names it, and one that doesn't
// taking their place.  A macro is left as it is written ($(GccOptimised)).
// Of any other option, its value.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::GetEffective(size uiConfiguration, size uiProject, size uiOption, CChars* pszDest)
{
	static const EBuildOptionPlace	aePlaces[] = { BOP_Sheet3, BOP_Sheet2, BOP_Sheet, BOP_Project, BOP_Platform, BOP_Configuration };
	const SBuildOption*				psOption;
	CBuildOptionEdit*				pcEdit;
	CChars							szItself;
	CChars							szLine;
	CArrayChars						aszParts;
	char							szSeparator[2];
	int								i;
	size							j;

	psOption = GetBuildOption(uiOption);
	if (!psOption->bAdds)
	{
		pszDest->Set(GetValue(uiConfiguration, uiProject, uiOption));
		return;
	}
	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	szItself.Init();
	GetBuildOptionItself(psOption, &szItself);
	pszDest->Set("");
	for (i = 0; i < 6; i++)
	{
		if (pcEdit->mabSet[aePlaces[i]])
		{
			szLine.Init();
			GetAddedLine(psOption, aePlaces[i], pcEdit->maszValues[aePlaces[i]].Text(), &szLine);
			szLine.Replace(szItself.Text(), pszDest->Text());
			pszDest->Set(szLine);
			szLine.Kill();
		}
	}
	szItself.Kill();

	//Its parts, with nothing between two separators.
	szSeparator[0] = psOption->cSeparator;
	szSeparator[1] = '\0';
	aszParts.Init();
	pszDest->Split(&aszParts, psOption->cSeparator);
	pszDest->Set("");
	for (j = 0; j < aszParts.NumElements(); j++)
	{
		aszParts.Get(j)->StripWhitespace();
		if (!aszParts.Get(j)->Empty())
		{
			if (!pszDest->Empty())
			{
				pszDest->Append(szSeparator);
			}
			pszDest->Append(aszParts.Get(j));
		}
	}
	aszParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anything says an option for the project: a line of its own or a
// sheet's.  One that only has the program's or its default isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::IsSet(size uiConfiguration, size uiProject, size uiOption)
{
	CBuildOptionEdit*	pcEdit;
	int					i;

	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	if (!GetBuildOption(uiOption)->bAdds)
	{
		//One value, from one place: a line emptied says nothing.
		return (pcEdit->mePlace < BOP_Program) && !pcEdit->mszValue.Empty();
	}
	for (i = BOP_Configuration; i < BOP_Program; i++)
	{
		if (pcEdit->mabSet[i])
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where an option's value is to be from.  Each line of the project's own
// that is more particular is taken away.  One of the project's own places
// keeps the line it has, or is given the value as it is now; a sheet's,
// the program's or the default is then the value.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::SetPlace(size uiConfiguration, size uiProject, size uiOption, EBuildOptionPlace ePlace)
{
	CBuildOptionEdit*	pcEdit;
	CChars				szValue;
	int					i;
	bool				bOwn;

	pcEdit = GetEdit(uiConfiguration, uiProject, uiOption);
	if (pcEdit->mePlace == ePlace)
	{
		return;
	}
	if (GetBuildOption(uiOption)->bAdds)
	{
		//The place whose line is looked at: nothing moves.
		pcEdit->mePlace = ePlace;
		pcEdit->mszValue.Set(pcEdit->mabSet[ePlace] ? pcEdit->maszValues[ePlace].Text() : "");
		return;
	}
	szValue.Init(GetValue(uiConfiguration, uiProject, uiOption));
	pcEdit->mbEdited = true;
	pcEdit->mePlace = ePlace;
	bOwn = NeedsOwnConfiguration(uiConfiguration, uiProject);
	for (i = BOP_Configuration; (i < (int)ePlace) && (i <= BOP_Project); i++)
	{
		if (pcEdit->mabSet[i])
		{
			pcEdit->mabSet[i] = false;
			if ((i != BOP_Configuration) || !bOwn)
			{
				Changed(pcEdit, uiOption, (EBuildOptionPlace)i, false, NULL);
			}
		}
	}
	if (ePlace <= BOP_Project)
	{
		if (pcEdit->mabSet[ePlace])
		{
			szValue.Set(pcEdit->maszValues[ePlace]);
		}
		pcEdit->mabSet[ePlace] = true;
		pcEdit->maszValues[ePlace].Set(szValue);
		pcEdit->mszValue.Set(szValue);
		if ((ePlace != BOP_Configuration) || !bOwn)
		{
			Changed(pcEdit, uiOption, ePlace, true, szValue.Text());
		}
	}
	else
	{
		pcEdit->mszValue.Set((ePlace == BOP_Program) ? "" : pcEdit->maszValues[ePlace].Text());
	}
	szValue.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::IsEdited(void)
{
	size	i;
	size	j;
	size	k;

	for (i = 0; i < mapcConfigurations.NumElements(); i++)
	{
		for (j = 0; j < NumProjects(i); j++)
		{
			for (k = 0; k < NumBuildOptions(); k++)
			{
				if (GetEdit(i, j, k)->mbEdited)
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an edit of the project's is one configuration's (or takes such
// a line away) while the solution configuration builds the project as a
// configuration called something else, whose line that would be.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::NeedsOwnConfiguration(size uiConfiguration, size uiProject)
{
	CBuildProjectOptionEdits*	pcProject;
	CBuildOptionEdit*			pcEdit;
	CChars						szOwn;
	size						i;
	bool						bResult;

	pcProject = GetProject(uiConfiguration, uiProject);
	szOwn.Init();
	GetConfigurationPart(mapcConfigurations.GetPtr(uiConfiguration)->mszName.Text(), &szOwn);
	bResult = false;
	if (!szOwn.Equals(pcProject->mszConfiguration) && !pcProject->mszRow.Empty())
	{
		for (i = 0; i < pcProject->masOptions.NumElements(); i++)
		{
			pcEdit = pcProject->masOptions.Get(i);
			if (GetBuildOption(i)->bAdds)
			{
				//One that adds up is edited a place at a time.
				bResult |= pcEdit->mabEdited[BOP_Configuration];
			}
			else
			{
				bResult |= pcEdit->mbEdited && ((pcEdit->mePlace == BOP_Configuration) || pcEdit->mbConfigurationRead);
			}
		}
	}
	szOwn.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the option's one configuration line was edited for a solution
// configuration that builds the project as a configuration of another
// name: that line becomes the project's own configuration's when it is
// written (NeedsOwnConfiguration), so it is no longer the other's, and
// an edit of the other's doesn't change it.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::IsCopiedLineEdited(size uiConfiguration, size uiProject, size uiOption)
{
	CBuildProjectOptionEdits*	pcProject;
	CBuildOptionEdit*			pcEdit;
	CChars						szOwn;
	bool						bResult;

	pcProject = GetProject(uiConfiguration, uiProject);
	pcEdit = pcProject->masOptions.Get(uiOption);
	if (GetBuildOption(uiOption)->bAdds)
	{
		bResult = pcEdit->mabEdited[BOP_Configuration];
	}
	else
	{
		bResult = pcEdit->mbEdited && (pcEdit->mePlace == BOP_Configuration);
	}
	if (bResult)
	{
		szOwn.Init();
		GetConfigurationPart(mapcConfigurations.GetPtr(uiConfiguration)->mszName.Text(), &szOwn);
		bResult = !szOwn.Equals(pcProject->mszConfiguration) && !pcProject->mszRow.Empty();
		szOwn.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What OK will do that wasn't asked for in so many words: each project
// that is given a configuration of its own.  Empty if there is none.
//
//////////////////////////////////////////////////////////////////////////
void CBuildOptionEdits::GetNote(size uiConfiguration, CChars* pszDest)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;
	CBuildProjectOptionEdits*		pcProject;
	CChars							szOwn;
	size							i;

	pcConfiguration = mapcConfigurations.GetPtr(uiConfiguration);
	szOwn.Init();
	GetConfigurationPart(pcConfiguration->mszName.Text(), &szOwn);
	pszDest->Set("");
	for (i = 0; i < pcConfiguration->masProjects.NumElements(); i++)
	{
		if (NeedsOwnConfiguration(uiConfiguration, i))
		{
			pcProject = pcConfiguration->masProjects.Get(i);
			if (!pszDest->Empty())
			{
				pszDest->Append("  ");
			}
			pszDest->Append("OK gives ")->Append(pcProject->mszName)->Append(" a ")->Append(szOwn)->Append(" configuration of its own, a copy of its ")->Append(pcProject->mszConfiguration);
			pszDest->Append(", and the solution's ")->Append(pcConfiguration->mszName)->Append(" builds it as that.");
		}
	}
	szOwn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the startup project's linking, as edited, can be read: false
// with why not in pszError (CBuildConfiguration::ReadProject's words).
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::Check(size uiConfiguration, CChars* pszError)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;
	CVcxConfiguration				cSettings;
	CBuildConfiguration				cBuilt;
	EBuildToolchain					eToolchain;
	CChars							szName;
	const char*						szValue;
	size							i;
	bool							bResult;

	pcConfiguration = mapcConfigurations.GetPtr(uiConfiguration);
	if ((pcConfiguration->muiStartup == MAX_SIZE) || !CBuildConfiguration::FindToolchainOfPlatform(pcConfiguration->mszPlatform.Text(), &eToolchain) || ((eToolchain != BT_W65C816) && (eToolchain != BT_65C64)))
	{
		return true;
	}
	cSettings.Init(pcConfiguration->mszSource.Text());
	for (i = 0; i < NumBuildOptions(); i++)
	{
		szValue = GetValue(uiConfiguration, pcConfiguration->muiStartup, i);
		if ((GetBuildOption(i)->eKind == BOK_HCP65) && (StringCompare(GetBuildOption(i)->szTool, BUILD_OPTION_LINK) == 0) && (szValue[0] != '\0'))
		{
			szName.Init(BUILD_OPTION_LINK ".");
			szName.Append(GetBuildOption(i)->szName);
			cSettings.SetProperty(szName.Text(), szValue);
			szName.Kill();
		}
	}
	cBuilt.Init(pcConfiguration->mszSource.Text(), eToolchain, pcConfiguration->mszSource.Text());
	bResult = cBuilt.ReadProject(&cSettings, pszError);
	cBuilt.Kill();
	cSettings.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What a place's line is to say: the edit's value, or no line at all
// (NULL) for an empty one with nothing less particular under it to
// replace, which says the same.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetWritten(CBuildOptionEdit* pcEdit, EBuildOptionPlace ePlace)
{
	int		i;
	bool	bUnder;

	bUnder = false;
	for (i = ePlace + 1; i < BOP_Program; i++)
	{
		bUnder |= pcEdit->mabSet[i];
	}
	return (pcEdit->mszValue.Empty() && !bUnder) ? NULL : pcEdit->mszValue.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A project's edits written: first its own configuration if an edit needs
// one (a copy of the one it is built as, which the solution's row then
// names), then each edited option's line set where its value is to be
// from, and the lines more particular than that taken away.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::ApplyProject(const char* szSolutionFile, size uiConfiguration, size uiProject, CChars* pszNote)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;
	CBuildProjectOptionEdits*		pcProject;
	CBuildOptionEdit*	pcEdit;
	const SBuildOption*	psOption;
	CArrayChars			aszNames;
	CChars				szOwn;
	CChars				szRow;
	CChars				szCondition;
	CChars				szLine;
	CChars				szOld;
	CChars				szNew;
	const char*			szFile;
	size				i;
	int					j;
	bool				bResult;
	const char*			szPlatform;

	bResult = true;
	pcConfiguration = mapcConfigurations.GetPtr(uiConfiguration);
	pcProject = pcConfiguration->masProjects.Get(uiProject);
	szFile = pcProject->mszFile.Text();
	szOwn.Init();
	szCondition.Init();
	szOld.Init();
	szNew.Init();
	if (NeedsOwnConfiguration(uiConfiguration, uiProject))
	{
		GetConfigurationPart(pcConfiguration->mszName.Text(), &szOwn);
		aszNames.Init();
		bResult = GetVcxProjectConfigurationNames(szFile, &aszNames) && (aszNames.Contains(szOwn.Text()) || AddVcxProjectConfiguration(szFile, szOwn.Text(), pcProject->mszConfiguration.Text()));
		aszNames.Kill();
		szPlatform = FindVcxPlatform(pcProject->mszRow.Text());
		szRow.Init(szOwn);
		if (szPlatform)
		{
			szRow.Append('|')->Append(szPlatform);
		}
		bResult = bResult && SetVcxSolutionProjectConfiguration(szSolutionFile, pcProject->mszGuid.Text(), pcConfiguration->mszName.Text(), szRow.Text());
		szRow.Kill();
		if (bResult)
		{
			if (!pszNote->Empty())
			{
				pszNote->Append("  ");
			}
			pszNote->Append(pcProject->mszName)->Append(" has a ")->Append(szOwn)->Append(" configuration of its own now, a copy of its ")->Append(pcProject->mszConfiguration);
			pszNote->Append(", which ")->Append(pcConfiguration->mszName)->Append(" builds it as.");
		}
		szOld.Append("=='")->Append(pcProject->mszConfiguration)->Append('|');
		szNew.Append("=='")->Append(szOwn)->Append('|');
	}

	for (i = 0; bResult && (i < pcProject->masOptions.NumElements()); i++)
	{
		pcEdit = pcProject->masOptions.Get(i);
		if (!pcEdit->mbEdited)
		{
			continue;
		}
		psOption = GetBuildOption(i);
		szCondition.Set(pcEdit->maszConditions[BOP_Configuration]);
		if (!szOwn.Empty())
		{
			//The project's new configuration's line, on the platform this option's lines are for.
			szCondition.Replace(szOld.Text(), szNew.Text());
		}
		if (psOption->bAdds)
		{
			//Each place's line that was set or taken away, in the project's file or the sheet's.
			for (j = BOP_Configuration; bResult && (j < BOP_Program); j++)
			{
				if (pcEdit->mabEdited[j])
				{
					szLine.Init();
					GetAddedLine(psOption, (EBuildOptionPlace)j, pcEdit->maszValues[j].Text(), &szLine);
					bResult = SetBuildOptionLine(psOption, (j <= BOP_Project) ? szFile : pcEdit->maszFiles[j].Text(), (j == BOP_Configuration) ? szCondition.Text() : pcEdit->maszConditions[j].Text(),
												 pcEdit->mabSet[j] ? szLine.Text() : NULL);
					szLine.Kill();
				}
			}
			continue;
		}
		if (pcEdit->mePlace == BOP_Configuration)
		{
			bResult = SetBuildOptionLine(psOption, szFile, szCondition.Text(), GetWritten(pcEdit, BOP_Configuration));
			continue;
		}
		bResult = SetBuildOptionLine(psOption, szFile, szCondition.Text(), NULL);
		if (bResult && (pcEdit->mePlace == BOP_Platform))
		{
			bResult = SetBuildOptionLine(psOption, szFile, pcEdit->maszConditions[BOP_Platform].Text(), GetWritten(pcEdit, BOP_Platform));
			continue;
		}
		bResult = bResult && SetBuildOptionLine(psOption, szFile, pcEdit->maszConditions[BOP_Platform].Text(), NULL);
		if (bResult && (pcEdit->mePlace == BOP_Project))
		{
			bResult = SetBuildOptionLine(psOption, szFile, pcEdit->maszConditions[BOP_Project].Text(), GetWritten(pcEdit, BOP_Project));
			continue;
		}
		if (bResult && !pcEdit->maszFiles[BOP_Project].Empty())
		{
			bResult = SetBuildOptionLine(psOption, szFile, pcEdit->maszConditions[BOP_Project].Text(), NULL);
		}
		if (bResult && (pcEdit->mePlace == BOP_Sheet))
		{
			bResult = SetBuildOptionLine(psOption, pcEdit->maszFiles[BOP_Sheet].Text(), pcEdit->maszConditions[BOP_Sheet].Text(), GetWritten(pcEdit, BOP_Sheet));
		}
	}
	szNew.Kill();
	szOld.Kill();
	szCondition.Kill();
	szOwn.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The solution's configurations made what the edits' are (question 35),
// in its rows alone: one that no edit keeps under its own name is taken
// away, and an edit under another name than its source's (a new one, or
// one renamed) is given its source's rows.  The new ones are first added
// under names nothing has, so two that swap names, or one that takes the
// name of one removed, each get the rows they were read from.  Nothing is
// written if they are as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::ApplyConfigurations(const char* szSolutionFile)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;
	CChars							szTemporary;
	size							i;
	size							j;
	bool							bKept;
	bool							bResult;

	bResult = true;
	szTemporary.Init();
	for (i = 0; bResult && (i < mapcConfigurations.NumElements()); i++)
	{
		pcConfiguration = mapcConfigurations.GetPtr(i);
		if (!pcConfiguration->mszName.Equals(pcConfiguration->mszSource))
		{
			szTemporary.Set("~");
			szTemporary.Append((uint32)i)->Append('|')->Append(pcConfiguration->mszPlatform);
			bResult = AddVcxSolutionConfiguration(szSolutionFile, szTemporary.Text(), pcConfiguration->mszSource.Text());
		}
	}
	for (i = 0; bResult && (i < mpcSolution->NumConfigurations()); i++)
	{
		bKept = false;
		for (j = 0; j < mapcConfigurations.NumElements(); j++)
		{
			pcConfiguration = mapcConfigurations.GetPtr(j);
			bKept |= pcConfiguration->mszName.Equals(pcConfiguration->mszSource) && pcConfiguration->mszName.Equals(mpcSolution->GetConfiguration(i));
		}
		if (!bKept)
		{
			bResult = RemoveVcxSolutionConfiguration(szSolutionFile, mpcSolution->GetConfiguration(i));
		}
	}
	for (i = 0; bResult && (i < mapcConfigurations.NumElements()); i++)
	{
		pcConfiguration = mapcConfigurations.GetPtr(i);
		if (!pcConfiguration->mszName.Equals(pcConfiguration->mszSource))
		{
			szTemporary.Set("~");
			szTemporary.Append((uint32)i)->Append('|')->Append(pcConfiguration->mszPlatform);
			bResult = RenameVcxSolutionConfiguration(szSolutionFile, szTemporary.Text(), pcConfiguration->mszName.Text());
		}
	}
	szTemporary.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything written: the solution's configurations (ApplyConfigurations:
// the edits here are all of them, one for each the solution is to have),
// then every edited option in its file.  pszNote says what was done that
// wasn't asked for in so many words (GetNote).  False if a file couldn't
// be written; what was written before it stays.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildOptionEdits::Apply(const char* szSolutionFile, CChars* pszNote)
{
	CBuildConfigurationOptionEdits*	pcConfiguration;
	size							i;
	size							j;
	int								iPass;
	bool							bResult;

	bResult = ApplyConfigurations(szSolutionFile);

	//A project that is given a configuration of its own is given a copy of the one it was built as only once that one's
	//edits are written, whichever comes first in the list (CleanupPlan3 P3: Fast, before Release, had its old lines).
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (i = 0; bResult && (i < mapcConfigurations.NumElements()); i++)
		{
			pcConfiguration = mapcConfigurations.GetPtr(i);
			for (j = 0; bResult && (j < pcConfiguration->masProjects.NumElements()); j++)
			{
				if (NeedsOwnConfiguration(i, j) == (iPass == 1))
				{
					bResult = ApplyProject(szSolutionFile, i, j, pszNote);
				}
			}
		}
	}
	return bResult;
}
