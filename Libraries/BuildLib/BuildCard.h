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
#ifndef __BUILD_CARD_H__
#define __BUILD_CARD_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"


class CBuildConfiguration;


#define BUILD_CARD_EXTENSION	".hcp65card"


//A card: an SD card's image and the programs on it, each a file a build makes and its path on the card's FAT volume.
//It is a file of its own (BootCard.hcp65card), committed, which the run configurations that debug on the card name
//(CRunConfiguration::GetCard), so a card many programs share is said once (ConfigurationsPlan.txt question 27):
//
//	<Card Image="..\HCP65-Emulator\TestHCP65Lib\TestHCP65Lib\Output\BootCard.img">
//		<Program File="..\Kernal\Output\$(Platform)\$(Configuration)\OS.SYS" Path="\OS\OS.SYS" Lines="Kernel"/>
//		<Program File="..\Init\Output\$(Platform)\$(Configuration)\INIT.EXE" Path="\OS\INIT.EXE"/>
//	</Card>
//
//Paths are relative to the card file.  $(Configuration) and $(Platform) in a program's file are those of the build
//configuration being debugged (Release and HCP65C816 of "Release|HCP65C816").  Lines says the program runs where it is
//linked, as the kernal the boot loader loads does: debugging reads its line table as it is, its breakpoints in that
//breakpoint space, when the workspace hasn't the solution that builds it.  On a module (Asm65IsModuleFile: the kernal's
//seldom code, OS3.SYS, or a driver) it says the kernal loads it from its path: its line table is moved to where it put
//it.
//
//A card a test suite runs on (HCP65-IDE's TestBaseLibOnHCP65Plan.txt T6) starts each run as a copy of another, Base
//(the system card, with the kernal, INIT and the maths tables), and has host folders and files copied onto it, each a
//Folder or a File:
//
//	<Card Image="TestBaseLibHCP65\Output\HCP65Card.img" Base="..\..\HCP65-Emulator\...\Output\SDCard.img">
//		<Program File="Output\$(Platform)\$(Configuration)\TESTBASE.EXE" Path="\TESTBASE\TESTBASE.EXE"/>
//		<Folder Source="..\..\..\CommonLibraries\Tests\TestBaseLib\TestBaseLib\Input" Path="\TESTBASE\Input"/>
//		<File Source="..\..\..\CommonLibraries\Tests\TestBaseLib\TestBaseLib\First.xml" Path="\TESTBASE\First.xml"/>
//	</Card>
class CBuildCard
{
protected:
	CChars		mszFile;
	CChars		mszImage;
	CChars		mszBase;
	CArrayChars	maszFiles;
	CArrayChars	maszPaths;
	CArrayChars	maszLines;
	CArrayChars	maszFolderSources;
	CArrayChars	maszFolderPaths;
	CArrayChars	maszFileSources;
	CArrayChars	maszFilePaths;

public:
	void	Init(void);
	void	Kill(void);

	bool	Read(const char* szFile);
	bool	Write(const char* szFile);

	void	SetImage(const char* szImage);
	void	SetBase(const char* szBase);
	void	AddProgram(const char* szFile, const char* szPath, const char* szLines);
	void	AddFolder(const char* szSource, const char* szPath);
	void	AddFile(const char* szSource, const char* szPath);

	char*	GetFile(void);
	void	GetImage(CChars* pszDest);
	size	NumPrograms(void) const;
	void	GetProgramFile(size uiIndex, const char* szConfiguration, CChars* pszDest);
	char*	GetProgramPath(size uiIndex);
	char*	GetProgramFileText(size uiIndex);
	char*	GetImageText(void);
	char*	GetProgramLines(size uiIndex);
	size	FindProgram(const char* szFile, const char* szConfiguration);
	bool	HasBase(void) const;
	void	GetBase(CChars* pszDest);
	char*	GetBaseText(void);
	size	NumFolders(void) const;
	void	GetFolderSource(size uiIndex, CChars* pszDest);
	char*	GetFolderSourceText(size uiIndex);
	char*	GetFolderPath(size uiIndex);
	size	NumFiles(void) const;
	void	GetFileSource(size uiIndex, CChars* pszDest);
	char*	GetFileSourceText(size uiIndex);
	char*	GetFilePath(size uiIndex);

protected:
	void	FullPath(const char* szPath, CChars* pszDest);
};


void	ResolveBuildPath(const char* szFrom, const char* szPath, CChars* pszDest);
bool	PutBuildProgramOnCard(const char* szCard, const char* szCardPath, const char* szProgram, CChars* pszLine);
bool	PrepareBuildCard(CBuildConfiguration* pcConfiguration, const char* szProgram, CArrayChars* paszLines, CChars* pszMessage);
bool	FindBuildingSolution(const char* szFile, CChars* pszSolution);
void	AppendMissingBuildFile(CChars* pszDest, const char* szFile);


#endif // __BUILD_CARD_H__

