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
#include "BaseLib/FileUtil.h"
#include "BaseLib/FatImageFile.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "VisualStudioLib/VcxProject.h"
#include "VisualStudioLib/VcxText.h"
#include "BuildWorkspace.h"
#include "BuildCard.h"


#define BUILD_CARD_TAG				"Card"
#define BUILD_CARD_IMAGE			"Image"
#define BUILD_CARD_PROGRAM			"Program"
#define BUILD_CARD_PROGRAM_FILE		"File"
#define BUILD_CARD_PROGRAM_PATH		"Path"
#define BUILD_CARD_PROGRAM_LINES	"Lines"
#define BUILD_CARD_BASE				"Base"
#define BUILD_CARD_FOLDER			"Folder"
#define BUILD_CARD_FOLDER_SOURCE	"Source"
#define BUILD_CARD_FOLDER_PATH		"Path"
#define BUILD_CARD_FILE				"File"		//A host file copied: its Source and Path, as a Folder's.
#define BUILD_CARD_STARTUP			"\\OS\\STARTUP.TXT"	//The kernal's (Kernal.h's KERNAL_STARTUP_FILE).


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::Init(void)
{
	mszFile.Init();
	mszImage.Init();
	mszBase.Init();
	maszFiles.Init();
	maszPaths.Init();
	maszLines.Init();
	maszFolderSources.Init();
	maszFolderPaths.Init();
	maszFileSources.Init();
	maszFilePaths.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::Kill(void)
{
	maszFilePaths.Kill();
	maszFileSources.Kill();
	maszFolderPaths.Kill();
	maszFolderSources.Kill();
	maszLines.Kill();
	maszPaths.Kill();
	maszFiles.Kill();
	mszBase.Kill();
	mszImage.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the card with szFile's.  False, and no programs, folders or
// files, if it can't be read, has no image, or a program, a folder or a
// file has no file or no path.
//
//////////////////////////////////////////////////////////////////////////
bool CBuildCard::Read(const char* szFile)
{
	CXMLFile		cFile;
	CFileUtil		cFileUtil;
	CMarkupTag*		pcRoot;
	CMarkupTag*		pcTag;
	STagIterator	sIterator;
	char*			szProgram;
	char*			szPath;
	char*			szBase;
	bool			bResult;

	Kill();
	Init();
	mszFile.Set(szFile);
	cFileUtil.FullPath(&mszFile);
	cFile.Init();
	pcRoot = ReadVcxXMLFileIfThere(&cFile, mszFile.Text()) ? cFile.mcMarkup.mpcDoc->GetRootTag() : NULL;
	bResult = (pcRoot != NULL) && pcRoot->Is(BUILD_CARD_TAG) && pcRoot->GetStringAttribute(BUILD_CARD_IMAGE) && (pcRoot->GetStringAttribute(BUILD_CARD_IMAGE)[0] != '\0');
	if (bResult)
	{
		mszImage.Set(pcRoot->GetStringAttribute(BUILD_CARD_IMAGE));
		szBase = pcRoot->GetStringAttribute(BUILD_CARD_BASE);
		mszBase.Set(szBase ? szBase : "");
		for (pcTag = pcRoot->GetTag(BUILD_CARD_PROGRAM, &sIterator); pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
		{
			szProgram = pcTag->GetStringAttribute(BUILD_CARD_PROGRAM_FILE);
			szPath = pcTag->GetStringAttribute(BUILD_CARD_PROGRAM_PATH);
			if (!szProgram || (szProgram[0] == '\0') || !szPath || (szPath[0] == '\0'))
			{
				bResult = false;
				break;
			}
			AddProgram(szProgram, szPath, pcTag->GetStringAttribute(BUILD_CARD_PROGRAM_LINES));
		}
	}
	if (bResult)
	{
		for (pcTag = pcRoot->GetTag(BUILD_CARD_FOLDER, &sIterator); pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
		{
			szProgram = pcTag->GetStringAttribute(BUILD_CARD_FOLDER_SOURCE);
			szPath = pcTag->GetStringAttribute(BUILD_CARD_FOLDER_PATH);
			if (!szProgram || (szProgram[0] == '\0') || !szPath || (szPath[0] == '\0'))
			{
				bResult = false;
				break;
			}
			AddFolder(szProgram, szPath);
		}
	}
	if (bResult)
	{
		for (pcTag = pcRoot->GetTag(BUILD_CARD_FILE, &sIterator); pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
		{
			szProgram = pcTag->GetStringAttribute(BUILD_CARD_FOLDER_SOURCE);
			szPath = pcTag->GetStringAttribute(BUILD_CARD_FOLDER_PATH);
			if (!szProgram || (szProgram[0] == '\0') || !szPath || (szPath[0] == '\0'))
			{
				bResult = false;
				break;
			}
			AddFile(szProgram, szPath);
		}
	}
	if (!bResult)
	{
		maszFiles.ReInit();
		maszPaths.ReInit();
		maszLines.ReInit();
		maszFolderSources.ReInit();
		maszFolderPaths.ReInit();
		maszFileSources.ReInit();
		maszFilePaths.ReInit();
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBuildCard::Write(const char* szFile)
{
	CXMLWriter	cWriter;
	size		i;
	bool		bResult;

	cWriter.Init();
	cWriter.Begin(BUILD_CARD_TAG);
	cWriter.Attribute(BUILD_CARD_IMAGE, mszImage.Text());
	if (!mszBase.Empty())
	{
		cWriter.Attribute(BUILD_CARD_BASE, mszBase.Text());
	}
	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		cWriter.Begin(BUILD_CARD_PROGRAM);
		cWriter.Attribute(BUILD_CARD_PROGRAM_FILE, maszFiles.GetText(i));
		cWriter.Attribute(BUILD_CARD_PROGRAM_PATH, maszPaths.GetText(i));
		if (maszLines.GetText(i)[0] != '\0')
		{
			cWriter.Attribute(BUILD_CARD_PROGRAM_LINES, maszLines.GetText(i));
		}
		cWriter.End();
	}
	for (i = 0; i < maszFolderSources.NumElements(); i++)
	{
		cWriter.Begin(BUILD_CARD_FOLDER);
		cWriter.Attribute(BUILD_CARD_FOLDER_SOURCE, maszFolderSources.GetText(i));
		cWriter.Attribute(BUILD_CARD_FOLDER_PATH, maszFolderPaths.GetText(i));
		cWriter.End();
	}
	for (i = 0; i < maszFileSources.NumElements(); i++)
	{
		cWriter.Begin(BUILD_CARD_FILE);
		cWriter.Attribute(BUILD_CARD_FOLDER_SOURCE, maszFileSources.GetText(i));
		cWriter.Attribute(BUILD_CARD_FOLDER_PATH, maszFilePaths.GetText(i));
		cWriter.End();
	}
	cWriter.End();
	bResult = cWriter.Write(szFile);
	cWriter.Kill();
	if (bResult)
	{
		mszFile.Set(szFile);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::SetImage(const char* szImage)
{
	mszImage.Set(szImage);
}


//////////////////////////////////////////////////////////////////////////
//
// The image (relative to the card file) the card's image is made a copy
// of before each run, "" for none: the card then keeps what the runs
// before wrote to it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::SetBase(const char* szBase)
{
	mszBase.Set(szBase ? szBase : "");
}


//////////////////////////////////////////////////////////////////////////
//
// A host folder (relative to the card file) copied onto the card as
// szPath ("\TESTBASE\Input"), with everything in it.
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::AddFolder(const char* szSource, const char* szPath)
{
	maszFolderSources.Add(szSource);
	maszFolderPaths.Add(szPath);
}


//////////////////////////////////////////////////////////////////////////
//
// A host file (relative to the card file) copied onto the card as
// szPath ("\TESTBASE\First.xml").
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::AddFile(const char* szSource, const char* szPath)
{
	maszFileSources.Add(szSource);
	maszFilePaths.Add(szPath);
}


//////////////////////////////////////////////////////////////////////////
//
// A program on the card: the file a build makes (relative to the card
// file; $(Configuration) and $(Platform) allowed), its path on the card,
// and the breakpoint space its line table is read in as it is linked
// (NULL or "" if it isn't).
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::AddProgram(const char* szFile, const char* szPath, const char* szLines)
{
	maszFiles.Add(szFile);
	maszPaths.Add(szPath);
	maszLines.Add(szLines ? szLines : "");
}


//////////////////////////////////////////////////////////////////////////
//
// szPath, relative to the card file, as a full path.
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::FullPath(const char* szPath, CChars* pszDest)
{
	ResolveBuildPath(mszFile.Text(), szPath, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The card's image, a full path.
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::GetImage(CChars* pszDest)
{
	FullPath(mszImage.Text(), pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A program's file as the build configuration szConfiguration
// ("Release|HCP65C816") makes it, a full path: $(Configuration) is the
// name's first part and $(Platform) its second.
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::GetProgramFile(size uiIndex, const char* szConfiguration, CChars* pszDest)
{
	CChars		szFile;
	CChars		szPart;
	const char*	szPlatform;

	szFile.Init(maszFiles.GetText(uiIndex));
	szPlatform = FindVcxPlatform(szConfiguration);
	szPart.Init();
	AppendVcxConfiguration(szConfiguration, &szPart);
	szFile.Replace("$(Configuration)", szPart.Text());
	szFile.Replace("$(Platform)", szPlatform ? szPlatform : "");
	szPart.Kill();
	FullPath(szFile.Text(), pszDest);
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The program whose file, as szConfiguration makes it, is szFile (a full
// path); ARRAY_ELEMENT_NOT_FOUND if the card has none.
//
//////////////////////////////////////////////////////////////////////////
size CBuildCard::FindProgram(const char* szFile, const char* szConfiguration)
{
	CChars	szProgram;
	size	i;

	szProgram.Init();
	for (i = 0; i < maszFiles.NumElements(); i++)
	{
		GetProgramFile(i, szConfiguration, &szProgram);
		if (szProgram.Equals(szFile))
		{
			szProgram.Kill();
			return i;
		}
	}
	szProgram.Kill();
	return ARRAY_ELEMENT_NOT_FOUND;
}


char* CBuildCard::GetFile(void)						{ return mszFile.Text(); }
size CBuildCard::NumPrograms(void) const			{ return maszFiles.NumElements(); }
char* CBuildCard::GetProgramPath(size uiIndex)		{ return maszPaths.GetText(uiIndex); }
char* CBuildCard::GetProgramFileText(size uiIndex)	{ return maszFiles.GetText(uiIndex); }  //As written: relative, its macros in it.
char* CBuildCard::GetImageText(void)				{ return mszImage.Text(); }
char* CBuildCard::GetProgramLines(size uiIndex)		{ return maszLines.GetText(uiIndex); }
bool CBuildCard::HasBase(void) const				{ return !mszBase.Empty(); }
char* CBuildCard::GetBaseText(void)					{ return mszBase.Text(); }
size CBuildCard::NumFolders(void) const				{ return maszFolderSources.NumElements(); }
char* CBuildCard::GetFolderSourceText(size uiIndex)	{ return maszFolderSources.GetText(uiIndex); }
char* CBuildCard::GetFolderPath(size uiIndex)		{ return maszFolderPaths.GetText(uiIndex); }
size CBuildCard::NumFiles(void) const				{ return maszFileSources.NumElements(); }
char* CBuildCard::GetFileSourceText(size uiIndex)	{ return maszFileSources.GetText(uiIndex); }
char* CBuildCard::GetFilePath(size uiIndex)			{ return maszFilePaths.GetText(uiIndex); }
void CBuildCard::GetFileSource(size uiIndex, CChars* pszDest)	{ FullPath(maszFileSources.GetText(uiIndex), pszDest); }


//////////////////////////////////////////////////////////////////////////
//
// The base image, a full path ("" if there is none).
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::GetBase(CChars* pszDest)
{
	if (mszBase.Empty())
	{
		pszDest->Set("");
		return;
	}
	FullPath(mszBase.Text(), pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A folder's source, a full path.
//
//////////////////////////////////////////////////////////////////////////
void CBuildCard::GetFolderSource(size uiIndex, CChars* pszDest)
{
	FullPath(maszFolderSources.GetText(uiIndex), pszDest);
}



//////////////////////////////////////////////////////////////////////////
//
// szPath as a full path in pszDest: as it is if it is one, else relative
// to the folder of the file szFrom (a solution, a card file), with this
// computer's separators (FullPathFrom: the paths committed are Windows',
// ..\Boot\Boot.rom).
//
//////////////////////////////////////////////////////////////////////////
void ResolveBuildPath(const char* szFrom, const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szDirectory;

	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(szFrom, &szName, &szDirectory);
	FullPathFrom(szDirectory.Text(), szPath, pszDest);
	szDirectory.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The built program szProgram written onto the SD card image szCard (a
// full path) as szCardPath ("\boot.exe") on its FAT volume, as debugging
// does before it starts the emulator and hcp65build's -card does after a
// build.  pszLine says what was done: "Wrote <program> onto <card> as
// <path>." or "Could not write <program> onto <card> as <path> (an SD card
// image with a FAT volume).".
//
//////////////////////////////////////////////////////////////////////////
bool PutBuildProgramOnCard(const char* szCard, const char* szCardPath, const char* szProgram, CChars* pszLine)
{
	bool	bResult;

	bResult = FatPutDiskFileOnImage(szCard, szCardPath, szProgram);
	pszLine->Set(bResult ? "Wrote " : "Could not write ");
	pszLine->Append(szProgram)->Append(" onto ")->Append(szCard)->Append(" as ")->Append(szCardPath);
	pszLine->Append(bResult ? "." : " (an SD card image with a FAT volume).");
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The solution that builds szFile, a file in a project's Output folder
// (Kernal/Output/HCP65C816/Release/OS.SYS): the .sln beside the folder
// (Kernal/HCP65Kernal.sln).  False for a file in no Output folder, or
// one with no solution there (NewProjectPlan.txt Q12).
//
//////////////////////////////////////////////////////////////////////////
bool FindBuildingSolution(const char* szFile, CChars* pszSolution)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszSolutions;
	CChars		szFolder;
	const char*	szOutput;
	const char*	pc;

	szOutput = NULL;
	for (pc = szFile; *pc != '\0'; pc++)
	{
		if (((*pc == '/') || (*pc == '\\')) && (strncmp(pc + 1, "Output", 6) == 0) && ((pc[7] == '/') || (pc[7] == '\\')))
		{
			szOutput = pc;
		}
	}
	if (szOutput == NULL)
	{
		return false;
	}
	szFolder.Init(szFile, 0, (size)(szOutput - szFile));
	aszSolutions.Init();
	cFileUtil.FindFilesWithExtension(szFolder.Text(), "sln", &aszSolutions);
	if (aszSolutions.NumElements() > 0)
	{
		aszSolutions.QuickSort();
		pszSolution->Set(aszSolutions.GetText(0));
	}
	aszSolutions.Kill();
	szFolder.Kill();
	return !pszSolution->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Why szFile, which a run needs, isn't there, appended to pszDest: "<file>
// isn't there: build <solution> first." for one a solution builds
// (FindBuildingSolution), else "<file> isn't there.".
//
//////////////////////////////////////////////////////////////////////////
void AppendMissingBuildFile(CChars* pszDest, const char* szFile)
{
	CChars	szSolution;

	szSolution.Init();
	pszDest->Append(szFile)->Append(" isn't there");
	if (FindBuildingSolution(szFile, &szSolution))
	{
		pszDest->Append(": build ")->Append(szSolution)->Append(" first");
	}
	pszDest->Append('.');
	szSolution.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The card pcConfiguration runs on (GetCard) made ready for a run, in one
// read and one write of the image: made a copy of its base, if it has
// one; its built program szProgram put on it as its card path, if it is
// on the card (IsOnCard); its folders and files put on it; and its \OS\STARTUP.TXT
// written, if it has start up lines.  Nothing is done without a card.
// What was done goes in paszLines, a line each; false, with why in
// pszMessage, if the base or the card isn't a FAT image, or a file or
// folder couldn't be put on it.
//
//////////////////////////////////////////////////////////////////////////
bool PrepareBuildCard(CBuildConfiguration* pcConfiguration, const char* szProgram, CArrayChars* paszLines, CChars* pszMessage)
{
	CFatImage	cImage;
	CFileUtil	cFileUtil;
	CChars		szLine;
	CChars		szStartUp;
	const char*	szCard;
	const char*	szBase;
	bool		bOnCard;
	bool		bResult;
	size		i;

	szCard = pcConfiguration->GetCard();
	szBase = pcConfiguration->GetCardBase();
	bOnCard = pcConfiguration->IsOnCard();
	if ((szCard[0] == '\0') || (!bOnCard && (szBase[0] == '\0') && (pcConfiguration->NumCardFolders() == 0) && (pcConfiguration->NumCardFiles() == 0) && (pcConfiguration->NumStartUpLines() == 0)))
	{
		return true;
	}

	szLine.Init();
	cImage.Init();
	if (!cImage.Open((szBase[0] != '\0') ? szBase : szCard))
	{
		pszMessage->Set("Could not read ");
		pszMessage->Append((szBase[0] != '\0') ? szBase : szCard)->Append(" (an SD card image with a FAT volume).");
		cImage.Kill();
		szLine.Kill();
		return false;
	}
	if (szBase[0] != '\0')
	{
		szLine.Set("Copied ");
		szLine.Append(szBase)->Append(" to ")->Append(szCard)->Append('.');
		paszLines->Add(szLine.Text());
	}

	bResult = true;
	if (bOnCard)
	{
		bResult = cImage.PutDiskFile(pcConfiguration->GetCardPath(), szProgram);
		szLine.Set(bResult ? "Wrote " : "Could not write ");
		szLine.Append(szProgram)->Append(" onto ")->Append(szCard)->Append(" as ")->Append(pcConfiguration->GetCardPath());
		szLine.Append(bResult ? "." : " (an SD card image with a FAT volume).");
	}
	for (i = 0; bResult && (i < pcConfiguration->NumCardFolders()); i++)
	{
		if (!szLine.Empty())
		{
			paszLines->Add(szLine.Text());
		}
		bResult = cImage.PutDiskFolder(pcConfiguration->GetCardFolderPath(i), pcConfiguration->GetCardFolderSource(i));
		szLine.Set(bResult ? "Copied the folder " : "Could not copy the folder ");
		szLine.Append(pcConfiguration->GetCardFolderSource(i))->Append(" onto ")->Append(szCard)->Append(" as ")->Append(pcConfiguration->GetCardFolderPath(i));
		szLine.Append(bResult ? "." : " (is it there?).");
	}
	for (i = 0; bResult && (i < pcConfiguration->NumCardFiles()); i++)
	{
		if (!szLine.Empty())
		{
			paszLines->Add(szLine.Text());
		}
		if (!cFileUtil.Exists(pcConfiguration->GetCardFileSource(i)))
		{
			//Most often HCP65's kernal, a driver or a program another solution builds, not built yet (Q12).
			szLine.Set("Could not put a file on ");
			szLine.Append(szCard)->Append(": ");
			AppendMissingBuildFile(&szLine, pcConfiguration->GetCardFileSource(i));
			bResult = false;
			break;
		}
		bResult = cImage.PutDiskFile(pcConfiguration->GetCardFilePath(i), pcConfiguration->GetCardFileSource(i));
		szLine.Set(bResult ? "Copied " : "Could not copy ");
		szLine.Append(pcConfiguration->GetCardFileSource(i))->Append(" onto ")->Append(szCard)->Append(" as ")->Append(pcConfiguration->GetCardFilePath(i));
		szLine.Append(bResult ? "." : " (an SD card image with a FAT volume).");
	}
	if (bResult && (pcConfiguration->NumStartUpLines() > 0))
	{
		if (!szLine.Empty())
		{
			paszLines->Add(szLine.Text());
		}
		szStartUp.Init();
		for (i = 0; i < pcConfiguration->NumStartUpLines(); i++)
		{
			szStartUp.Append(pcConfiguration->GetStartUpLine(i))->Append("\r\n");
		}
		bResult = cImage.PutFile(BUILD_CARD_STARTUP, szStartUp.Text(), szStartUp.Length());
		szLine.Set(bResult ? "Wrote " : "Could not write ");
		szLine.Append(BUILD_CARD_STARTUP " onto ")->Append(szCard)->Append(bResult ? ": " : ".");
		for (i = 0; bResult && (i < pcConfiguration->NumStartUpLines()); i++)
		{
			szLine.Append((i == 0) ? "" : ", ")->Append(pcConfiguration->GetStartUpLine(i));
		}
		szStartUp.Kill();
	}
	if (bResult)
	{
		cFileUtil.TouchDir(szCard, true);		//Its folder: a project's Output isn't there until something writes to it.
		bResult = cImage.Save(szCard);
		if (!bResult)
		{
			szLine.Set("Could not write ");
			szLine.Append(szCard)->Append('.');
		}
	}
	if (bResult)
	{
		if (!szLine.Empty())
		{
			paszLines->Add(szLine.Text());
		}
	}
	else
	{
		pszMessage->Set(szLine.Text());
	}
	cImage.Kill();
	szLine.Kill();
	return bResult;
}
