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
#ifndef __BUILD_PLAIN_H__
#define __BUILD_PLAIN_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BuildConfiguration.h"
#include "HCP65BuildDescription.h"


#define BUILD_PLAIN_CONFIGURATION	"Plain"		//A plain build is configuration Plain|<target>: Output\<target>\Plain.
#define BUILD_PLAIN_UNITS_EXTENSION	".units"	//-show-plain's list of a project's sources.


//Whether szArgument is the option szName: -name, --name or (on Windows) /name, any case.  A path on Linux starts with /
//so isn't an option.
bool	BuildIsOption(const char* szArgument, const char* szName);

//Whether szArgument looks like an option at all.
bool	BuildLooksLikeOption(const char* szArgument);

//A number as hcp65build takes them: decimal, 0x hexadecimal or $ hexadecimal.  False if it isn't one.
bool	BuildParseNumber(const char* szNumber, int64* piValue);
bool	BuildParseUint32(const char* szNumber, uint32* puiValue);


//hcp65build's plain command line: what to compile and link given as options, with no solution.
//
//	-target W65C816|65C64				The toolchain (W65C816 by default).
//	-I <dir>, -I+ <dir>					An include directory, without or with its sub directories.  Before the first
//										-program or -lib it is for every unit; after one, for that project's.
//	-program <name>, -lib <name>		A project, whose sources follow.  A program's units are always linked; a
//										library's only when something uses them.
//	-dir <dir>							The project's directory (the current one by default): its sources are relative
//										to it, and one outside it (..\Other\File.cpp) is a library of its own, Name.Other,
//										as a Visual Studio project's is.
//	-D <name>[=<value>]					A define for the project's units.
//	-nofloats, -no-mathtables			As HCP65Compile's NoFloats true and MathTables false.
//	-prefer-size						As HCP65Compile's PreferSize true: smaller code before faster.
//	-no-override-warning				As HCP65Compile's WarnMissingOverride false.
//	-exceptions							As HCP65Compile's Exceptions true: throw, try and catch are compiled.
//	-keep-unused-objects				As HCP65Compile's KeepUnusedObjects true.
//	-warn-string-to-pointer				As HCP65Compile's WarnStringToPointer true.
//	-warn-narrowing						As HCP65Compile's WarnNarrowing true.
//	-multi-word-casts					As HCP65Compile's MultiWordCasts true: unsigned int(3) is accepted.
//	-c-conversions						As HCP65Compile's CConversions true: the sources are C.
//	-stub-missing						As HCP65Compile's StubMissing true: a missing function is a stub, not an error.
//	-debug								As HCP65Compile's Debug true: built for a debugger.
//	-unoptimised <project>				As HCP65Compile's Unoptimised: the project isn't optimised (again for each).
//	-exe <file> -entry <symbol> [-limit <n>] [-symbol <name>=<value>]...
//										Link an executable, as HCP65Link's Executable.
//	-image <file> -size <n> [-fill <n>] [-limit <n>] [-load <n>] -region <start>,<end>,<offset> [-region ...]
//										Link an image, as HCP65Link's Image.
//	-hex <file>							The image as Intel hex too, as HCP65Link's HexFile.
//	-late <file>,<start>,<end> -late-entry <symbol> [-late-entry ...]
//										The image's late code, as HCP65Link's LateFile, LateRegion and
//										LateEntries (CAsm65Linker::SetLate).
//	-seldom <file> -seldom-entry <symbol> [-seldom-entry ...] [-seldom-forbidden <symbol> ...]
//										The image's seldom code, as HCP65Link's SeldomFile, SeldomEntries and
//										SeldomForbidden (CAsm65Linker::SetSeldom).
//	-module <file> -entry <symbol> [-limit <n>]
//										Link a module (a driver), as HCP65Link's Module.
//	-coprocessor <file> -entry <symbol> [-limit <n>]
//										Link a coprocessor program, as HCP65Link's Coprocessor.
//	-profile <file>						A W65C816 build given this profile (CAsmProfile's), as a solution's build is
//										given its startup project's (CHCP65Build::GetProfileFile).
//	-o <dir>, -listings <dir>			Where the program and listings go: Output\<target>\Plain and
//										Listing\<target>\Plain by default.
//
//Without -exe, -image, -module or -coprocessor the units are only compiled.  A plain build adds exactly what a solution build with the same
//description adds (CHCP65Build), which -show-plain writes for a solution (Write).
class CBuildPlain
{
protected:
	CHCP65BuildDescription	mcDescription;
	EBuildToolchain			meToolchain;
	SBuildFlags				msFlags;			//The options with no value (-nofloats to -debug).
	CChars					mszUnoptimised;		//Comma separated, as a configuration's Unoptimised.
	CChars					mszOutput;
	CChars					mszListings;
	CChars					mszExecutable;
	CChars					mszEntry;
	CArrayChars				maszSymbols;		//"Name=Value", checked.
	CChars					mszImage;
	CChars					mszModule;
	CChars					mszCoprocessor;
	uint32					muiSize;
	uint32					muiFill;
	uint32					muiLoad;
	uint32					muiText;
	uint32					muiLimit;
	bool					mbSize;
	bool					mbFill;
	bool					mbLoad;
	bool					mbText;
	bool					mbLimit;
	CArrayChars				maszRegions;		//"Start,End,Offset", checked.
	CChars					mszLate;			//"File,Start,End", checked.
	CArrayChars				maszLateEntries;
	CChars					mszSeldom;			//-seldom's file, empty if none.
	CChars					mszHex;				//-hex's file, empty if none.
	CArrayChars				maszSeldomEntries;
	CArrayChars				maszSeldomForbidden;
	CChars					mszProfile;			//-profile's file, empty if none.

public:
	void		Init(void);
	void		Kill(void);

	int			ParseOption(CArrayChars* paszArguments, size* puiIndex, CChars* pszError);
	bool		AddSource(const char* szSource, CChars* pszError);
	bool		Finish(CChars* pszError);
	size		NumPrograms(void) const;

	bool		MakeConfiguration(CBuildConfiguration* pcConfiguration, CChars* pszError);
	void		MakeDescription(CHCP65BuildDescription* pcDest);
	const char*	GetOutput(void) const;
	const char*	GetListings(void) const;
	const char*	GetProfile(void) const;
	CHCP65BuildDescription*	GetDescription(void);

	static bool	Describe(CArrayChars* paszArguments, const char* szUnitsDirectory, CHCP65BuildDescription* pcDescription, CBuildConfiguration* pcConfiguration, const char* szLibc65, const char* szProfile, CArrayChars* paszWritten);
	static bool	Write(const char* szFile, CHCP65BuildDescription* pcDescription, CBuildConfiguration* pcConfiguration, const char* szLibc65, const char* szProfile, const char* szComment, CArrayChars* paszArguments, CArrayChars* paszWritten);
	static void	MakePowerShellLine(const char* szProgram, CArrayChars* paszArguments, CChars* pszDest);

protected:
	bool		NeedValue(CArrayChars* paszArguments, size* puiIndex, const char* szOption, CChars* pszError);
	bool		ParseFlagOption(const char* szOption);
	int			ParseValueOption(CArrayChars* paszArguments, size* puiIndex, const char* szOption, CChars* pszError);
	bool		ParseProject(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseInclude(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseTarget(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseText(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseNumber(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseSymbol(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseRegionOption(const char* szOption, const char* szValue, CChars* pszError);
	static bool	ParseRegion(const char* szRegion, uint32* puiStart, uint32* puiEnd, uint32* puiOffset);
	bool		ParseLateOption(const char* szOption, const char* szValue, CChars* pszError);
	bool		ParseSeldomOption(const char* szOption, const char* szValue, CChars* pszError);
	static bool	ParseLate(const char* szLate, CChars* pszFile, uint32* puiStart, uint32* puiEnd);
	static void	MakeFullPath(const char* szPath, CChars* pszDest);
	static void	MakeWrittenPath(const char* szPath, CChars* pszDest);
	static void	AppendPowerShellArgument(const char* szArgument, CChars* pszDest);
};


#endif // __BUILD_PLAIN_H__

