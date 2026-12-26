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
#ifndef __BUILD_CONFIGURATION_H__
#define __BUILD_CONFIGURATION_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayUint32.h"
#include "Assembler65Lib/Asm65Image.h"
#include "Assembler65Lib/Asm65Executable.h"
#include "Assembler65Lib/Asm65Module.h"
#include "Assembler65Lib/Asm65Coprocessor.h"
#include "CppCompilerLib/CPPTarget.h"


class CCPPCompileOptions;
class CVcxProject;
class CVcxConfiguration;
class CVcxSolutionProject;


//The names of a project's HCP65Compile and HCP65Link settings (BuildConfigurationProject.cpp).
#define BUILD_CONFIGURATION_IMAGE		"Image"
#define BUILD_CONFIGURATION_EXECUTABLE	"Executable"
#define BUILD_CONFIGURATION_MODULE		"Module"
#define BUILD_CONFIGURATION_COPROCESSOR	"Coprocessor"
#define BUILD_CONFIGURATION_LINES_DEFAULT_SPACE	"Kernel"
#define BUILD_CONFIGURATION_NO_FLOATS	"NoFloats"
#define BUILD_CONFIGURATION_MATH_TABLES	"MathTables"
#define BUILD_CONFIGURATION_PREFER_SIZE	"PreferSize"
#define BUILD_CONFIGURATION_WARN_MISSING_OVERRIDE	"WarnMissingOverride"
#define BUILD_CONFIGURATION_EXCEPTIONS	"Exceptions"
#define BUILD_CONFIGURATION_KEEP_UNUSED_OBJECTS	"KeepUnusedObjects"
#define BUILD_CONFIGURATION_WARN_STRING_TO_POINTER	"WarnStringToPointer"
#define BUILD_CONFIGURATION_WARN_NARROWING	"WarnNarrowing"
#define BUILD_CONFIGURATION_MULTI_WORD_CASTS	"MultiWordCasts"
#define BUILD_CONFIGURATION_C_CONVERSIONS	"CConversions"
#define BUILD_CONFIGURATION_STUB_MISSING	"StubMissing"
#define BUILD_CONFIGURATION_DEBUG	"Debug"
#define BUILD_CONFIGURATION_UNOPTIMISED	"Unoptimised"
#define BUILD_CONFIGURATION_USE_PROFILE	"UseProfile"


//The defines the compiler gives a program for the machine it runs on (CBuildConfiguration::GetMachineDefine).
#define BUILD_DEFINE_HCP65			"__HCP65__=1"
#define BUILD_DEFINE_SFT65			"__SFT65__=1"


//What a configuration is built with: the HCP65 compiler for one of its processors, or a compiler for this computer.
enum EBuildToolchain
{
	BT_W65C816,
	BT_65C64,
	BT_MSVC,
	BT_GCC,

	BT_NumToolchains
};


//What an HCP65 configuration links what it compiles into, if anything.
enum EBuildProgram
{
	BP_None,
	BP_Image,
	BP_Executable,
	BP_Module,
	BP_Coprocessor,
};


//The flags a configuration is built with, under the names its file gives them; CBuildConfiguration's Set and Is
//functions say what each does.  A plain build's options set the same flags (CBuildPlain).
struct SBuildFlags
{
	bool	bNoFloats;
	bool	bMathTables;
	bool	bPreferSize;
	bool	bWarnMissingOverride;
	bool	bExceptions;
	bool	bKeepUnusedObjects;
	bool	bWarnStringToPointer;
	bool	bWarnNarrowing;
	bool	bMultiWordCasts;
	bool	bCConversions;
	bool	bStubMissing;
	bool	bDebug;
	bool	bUseProfile;

	void	Init(void);
};


//A way the solution is built: a name to choose it by, its toolchain, and the solution configuration ("Debug|Win32")
//whose projects' files, include directories and defines it builds with.  MSVC builds that configuration as Visual
//Studio does.  The name is chosen as its configuration and platform, either side of a | ("Debug|HCP65C816").
//
//What it is run in isn't here: that is a run configuration's (CRunConfiguration).  An emulator that debugs what an
//HCP65 configuration builds must be the configuration's processor (GetProcessorName).
//
//What it compiles and links with is the startup project's HCP65Compile and HCP65Link settings
//(BuildConfigurationProject.cpp), each named here as the project writes it.  An HCP65 configuration with an Image
//(CAsm65Image), an Executable (CAsm65Executable, a program a kernal loads), a Module (CAsm65Module, a relocatable
//driver a kernal loads) or a Coprocessor (CAsm65Coprocessor, a program for a Coprocessor Board's processor, which a host
//program loads) links what it builds into that file, in the build's Output folder; one without only
//compiles.  NoFloats="true" makes floating
//point an error (the kernal has none: CCPP65Builder::SetNoFloats).  MathTables="false" builds it to run without the
//maths tables in memory (CCPP65Builder::SetMathTables: the kernal, its drivers and the operating system, which loads
//them).  PreferSize="true" has the compiler prefer smaller code to faster where it has the choice
//(CCPPCompileOptions::mePrefer: a ROM's kernal).  WarnMissingOverride="false" stops the warning about a function
//that overrides a base class's virtual function and isn't declared override (CCPPCompileOptions::mbWarnMissingOverride,
//on unless so).  Exceptions="true" compiles the program with C++ exceptions (CCPPCompileOptions::mbExceptions: throw,
//try and catch are errors without it).  KeepUnusedObjects="true" links a global whose making or destroying runs code (a constructor, a
//destructor, an initialiser that isn't a constant) though nothing refers to it ([basic.stc.static] 2;
//CCPPCompileOptions::mbKeepUnusedObjects); without it such a global goes with the rest of what is unused.
//WarnStringToPointer="true" warns about a string literal, which is const, that becomes a char*
//(CCPPCompileOptions::mbWarnStringToPointer).  WarnNarrowing="true" warns about a value that isn't a constant
//converted to a narrower integer without a cast (CCPPCompileOptions::mbWarnNarrowing).  MultiWordCasts="true" accepts unsigned int(3), a cast written as a
//type of more than one word and brackets, which is an error without it (CCPPCompileOptions::mbMultiWordCasts).
//CConversions="true" says the sources are C: a void* becomes any object's pointer and a number an enum's value with
//no cast (CCPPCompileOptions::mbCConversions).  A function the program calls and no unit defines is an error;
//StubMissing="true" links a stub for it that stops the program, and the build succeeds.  Debug="true" builds it for a debugger: each variable is kept where a
//debugger reads it, nothing is inlined and every frame keeps its shape, the rest still optimised
//(CCPPCompileOptions::mbDebuggable).  UseProfile="false" builds it without its profile: with it (on unless so) a W65C816
//build is given the profile beside the startup project, <project>.<configuration>.profile, if it is there
//(CHCP65Build::FindProfile, CCPP65Builder::SetFrameProfile).  Unoptimised="Init, Shell" names projects compiled for a debugger without the
//optimiser at all, whose every line steps as written (CCPP65Builder::SetUnoptimised).  Its BreakpointSpace is the emulator's space ("Kernel", "User") that debugging puts breakpoints in; without
//one they stop in every space.
//
//Debugging loads each load (a file and its address) into the waiting emulator first (a kernal for a program to run on),
//and its own image.  Each line table (a file, its space and card path) is a program whose line table debugging reads without loading it, its
//source breakpoints in the breakpoint space Space (default "Kernel"): the kernal the boot loader loads from the card,
//OS.SYS, which runs where it is linked.  CardPath, if given, is the file on the card that should be it ("\OS\OS.SYS"):
//debugging says if it isn't.  A program is written onto the emulator's SD card image, Card, as CardPath ("\boot.exe") on its FAT
//volume, for the kernal to run.  Before a run the card can be made a copy of CardBase, have host folders put on it
//(CardFolder: a source folder and its path on the card) and files (CardFile) and its \OS\STARTUP.TXT written (StartUp, a line each), and the
//card the run made can be kept (KeepCard, the emulator's --keep-card).  These are a run configuration's and its card
//file's, its paths made full (CBuildWorkspace::ApplyRunConfiguration; PrepareBuildCard does the card's).
class CBuildConfiguration
{
protected:
	CChars			mszName;
	EBuildToolchain	meToolchain;
	CChars			mszSolutionConfiguration;
	CChars			mszBreakpointSpace;
	SBuildFlags		msFlags;
	CChars			mszUnoptimised;		//The projects compiled without the optimiser, separated by commas.
	EBuildProgram	meProgram;
	CAsm65Image		mcImage;
	CAsm65Executable	mcExecutable;
	CAsm65Module	mcModule;
	CAsm65Coprocessor	mcCoprocessor;
	CArrayChars		maszLoadFiles;
	CArrayUint32	mauiLoadAddresses;
	CArrayChars		maszLinesFiles;
	CArrayChars		maszLinesSpaces;
	CArrayChars		maszLinesCardPaths;
	CChars			mszCard;
	CChars			mszCardPath;
	CChars			mszCardBase;
	CArrayChars		maszCardFolderSources;
	CArrayChars		maszCardFolderPaths;
	CArrayChars		maszCardFileSources;
	CArrayChars		maszCardFilePaths;
	CArrayChars		maszStartUp;
	CChars			mszKeepCard;

public:
	void			Init(const char* szName, EBuildToolchain eToolchain, const char* szSolutionConfiguration);
	void			Init(void);
	void			Kill(void);


	const char*		GetName(void) const;
	EBuildToolchain	GetToolchain(void) const;
	const char*		GetSolutionConfiguration(void) const;
	bool			IsHCP65(void) const;
	const char*		GetProcessorName(void) const;
	CCPPTarget*		GetTarget(void) const;
	bool			IsGCC(void) const;
	CVcxConfiguration*	FindProjectConfiguration(CVcxProject* pcProject, const char* szName) const;
	CVcxConfiguration*	FindProjectConfiguration(CVcxSolutionProject* pcSolutionProject) const;
	bool			ReadProject(CVcxConfiguration* pcConfiguration, CChars* pszError);
	static void		ReadOwnOptions(CVcxConfiguration* pcConfiguration, CArrayChars* paszOptions);
	static bool		SetOwnOption(const char* szOption, CCPPCompileOptions* pcOptions, bool* pbUnoptimised);

	void			SetBreakpointSpace(const char* szSpace);
	const char*		GetBreakpointSpace(void) const;
	void			ClearDebugging(void);
	void			SetFlags(SBuildFlags* psFlags);
	SBuildFlags*	GetFlags(void);
	void			SetNoFloats(bool bNoFloats);
	bool			IsNoFloats(void) const;
	void			SetMathTables(bool bMathTables);
	bool			IsMathTables(void) const;
	void			SetPreferSize(bool bPreferSize);
	bool			IsPreferSize(void) const;
	void			SetWarnMissingOverride(bool bWarnMissingOverride);
	bool			IsWarnMissingOverride(void) const;
	void			SetExceptions(bool bExceptions);
	bool			IsExceptions(void) const;
	void			SetKeepUnusedObjects(bool bKeepUnusedObjects);
	void			SetWarnStringToPointer(bool bWarnStringToPointer);
	void			SetWarnNarrowing(bool bWarnNarrowing);
	void			SetMultiWordCasts(bool bMultiWordCasts);
	void			SetCConversions(bool bCConversions);
	void			SetStubMissing(bool bStubMissing);
	bool			IsKeepUnusedObjects(void) const;
	bool			IsWarnStringToPointer(void) const;
	bool			IsWarnNarrowing(void) const;
	bool			IsMultiWordCasts(void) const;
	bool			IsCConversions(void) const;
	bool			IsStubMissing(void) const;
	void			SetDebug(bool bDebug);
	bool			IsDebug(void) const;
	void			SetUseProfile(bool bUseProfile);
	bool			IsUseProfile(void) const;
	void			SetUnoptimised(const char* szProjects);
	const char*		GetUnoptimised(void) const;
	void			GetUnoptimisedProjects(CArrayChars* paszDest);
	void			SetCompileOptions(CCPPCompileOptions* pcDest) const;

	bool			HasImage(void) const;
	CAsm65Image*	GetImage(void);
	CAsm65Image*	SetImage(const char* szFile, uint32 uiSize, uint8 uiFill, uint32 uiLimit, uint32 uiLoad);
	bool			HasExecutable(void) const;
	CAsm65Executable*	GetExecutable(void);
	CAsm65Executable*	SetExecutable(const char* szFile, const char* szEntry, uint32 uiLimit);
	bool			HasModule(void) const;
	CAsm65Module*	GetModule(void);
	CAsm65Module*	SetModule(const char* szFile, const char* szEntry, uint32 uiLimit);
	bool			HasCoprocessor(void) const;
	CAsm65Coprocessor*	GetCoprocessor(void);
	CAsm65Coprocessor*	SetCoprocessor(const char* szFile, const char* szEntry, uint32 uiLimit);
	EBuildProgram	GetProgram(void) const;
	bool			IsLinked(void) const;
	const char*		GetProgramFile(void);
	uint32			GetProgramLimit(void);

	void			AddLoad(const char* szFile, uint32 uiAddress);
	size			NumLoads(void) const;
	char*			GetLoadFile(size uiIndex);
	uint32			GetLoadAddress(size uiIndex);
	void			AddLines(const char* szFile, const char* szSpace, const char* szCardPath);
	size			NumLines(void) const;
	char*			GetLinesFile(size uiIndex);
	char*			GetLinesSpace(size uiIndex);
	char*			GetLinesCardPath(size uiIndex);
	void			SetCard(const char* szCard, const char* szPath);
	bool			HasCard(void) const;
	const char*		GetCard(void) const;
	const char*		GetCardPath(void) const;
	bool			IsOnCard(void) const;
	void			SetCardBase(const char* szBase);
	const char*		GetCardBase(void) const;
	void			AddCardFolder(const char* szSource, const char* szPath);
	size			NumCardFolders(void) const;
	char*			GetCardFolderSource(size uiIndex);
	char*			GetCardFolderPath(size uiIndex);
	void			AddCardFile(const char* szSource, const char* szPath);
	size			NumCardFiles(void) const;
	char*			GetCardFileSource(size uiIndex);
	char*			GetCardFilePath(size uiIndex);
	void			AddStartUpLine(const char* szLine);
	size			NumStartUpLines(void) const;
	char*			GetStartUpLine(size uiIndex);
	void			SetKeepCard(const char* szKeepCard);
	const char*		GetKeepCard(void) const;
	void			GetConfigurationName(CChars* pszDest);
	void			GetPlatformName(CChars* pszDest);
	const char*		GetPlatform(void) const;
	const char*		GetMachineDefine(void) const;
	bool			Is(const char* szConfiguration, const char* szPlatform);

	static const char*	GetToolchainName(EBuildToolchain eToolchain);
	static bool			FindToolchain(const char* szName, EBuildToolchain* peToolchain);
	static const char*	GetToolchainPlatform(EBuildToolchain eToolchain);
	static CCPPTarget*	GetToolchainTarget(EBuildToolchain eToolchain);
	static bool			FindToolchainOfPlatform(const char* szPlatform, EBuildToolchain* peToolchain);
	static void			CurrentName(const char* szName, CChars* pszDest);

protected:
	void			ClearProgram(void);
	bool			ReadProjectLink(CVcxConfiguration* pcConfiguration, CChars* pszError);
};


#endif // __BUILD_CONFIGURATION_H__

