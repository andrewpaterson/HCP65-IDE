/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "BuildLib/ProjectTemplate.h"
#include "GitLib/GitRepository.h"
#include "IDEContent.h"
#include "IDEScript.h"
#include "IDENewProject.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	maszTemplatesDirectories.Init();
	mszTemplate.Init();
	mszLocation.Init();
	mszDrawnEdits.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	U_Unknown(CArrayChars, maszTemplatesDirectories);
	U_Unknown(CChars, mszTemplate);
	U_Unknown(CChars, mszLocation);
	U_Unknown(CChars, mszDrawnEdits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::Free(void)
{
	maszTemplatesDirectories.Kill();
	mszTemplate.Kill();
	mszLocation.Kill();
	mszDrawnEdits.Kill();
	CIDEFeature::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// File, New, Project..., the first item of File's New.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("File.NewProject", "Project...", "", Ptr<CImageCel>(), this, &CIDENewProject::ShowDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// A folder of the templates the IDE comes with (HCP65/Templates,
// SFT65/Templates), kept as a full path; their templates are listed in
// the order the folders were added.  One that isn't there (a repository
// not checked out) has none.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::AddTemplatesDirectory(const char* szDirectory)
{
	CFileUtil	cFileUtil;
	CChars*		pszDirectory;

	pszDirectory = maszTemplatesDirectories.Add(szDirectory);
	cFileUtil.FullPath(pszDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The location until one is chosen (Q8: the folder holding the
// checkouts), kept as a full path.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::SetDefaultLocation(const char* szLocation)
{
	CFileUtil	cFileUtil;

	if (mszLocation.Empty())
	{
		mszLocation.Set(szLocation);
		cFileUtil.FullPath(&mszLocation);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The template and location chosen last, from how the user left the IDE.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;

	pcTag = pcSettings->GetTag(IDE_NEW_PROJECT_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	szValue = pcTag->GetStringAttribute(IDE_NEW_PROJECT_TEMPLATE_ATTRIBUTE);
	if (szValue != NULL)
	{
		mszTemplate.Set(szValue);
	}
	szValue = pcTag->GetStringAttribute(IDE_NEW_PROJECT_LOCATION_ATTRIBUTE);
	if ((szValue != NULL) && (szValue[0] != '\0'))
	{
		mszLocation.Set(szValue);
	}
}


void CIDENewProject::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_NEW_PROJECT_SETTINGS_TAG);
	pcWriter->Attribute(IDE_NEW_PROJECT_TEMPLATE_ATTRIBUTE, mszTemplate.Text());
	pcWriter->Attribute(IDE_NEW_PROJECT_LOCATION_ATTRIBUTE, mszLocation.Text());
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// The templates' folders: those the IDE comes with (HCP65's, SFT65's) in
// paszHCP65, and the user's (the projectTemplates folder beside their
// settings file) in paszYours.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::FindTemplates(CArrayChars* paszHCP65, CArrayChars* paszYours)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szYours;
	const char*	szSettings;
	size		i;

	for (i = 0; i < maszTemplatesDirectories.NumElements(); i++)
	{
		if (cFileUtil.IsDirectory(maszTemplatesDirectories.GetText(i)))
		{
			FindProjectTemplates(maszTemplatesDirectories.GetText(i), paszHCP65);
		}
	}
	szSettings = mpcContent->GetSettings()->GetSettingsFile();
	if (szSettings && (szSettings[0] != '\0'))
	{
		szName.Init();
		szYours.Init();
		cFileUtil.SplitPath(szSettings, &szName, &szYours);
		cFileUtil.AppendToPath(&szYours, IDE_NEW_PROJECT_USER_TEMPLATES);
		if (cFileUtil.IsDirectory(szYours.Text()))
		{
			FindProjectTemplates(szYours.Text(), paszYours);
		}
		szYours.Kill();
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The command, at the next tick.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::RequestDialog(void)
{
	mpcContent->GetWindow()->Post(this, &CIDENewProject::ShowDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// For checking, the dialog's edits (CIDENewProjectDialog::ApplyEdits) up
// to a size:<width>x<height>, which waits until the dialog is drawn and
// then resizes it, the edits after it waiting until it is drawn again
// (DialogDrawn): the description is wrapped to the dialog's width only
// once it is laid out.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::ApplyEdits(const char* szEdits)
{
	const char*	szSize;
	CChars		szBefore;

	szSize = (strncmp(szEdits, "size:", 5) == 0) ? szEdits : strstr(szEdits, ";size:");
	if (szSize == NULL)
	{
		mpDialog->ApplyEdits(szEdits);
		return;
	}
	if (szSize != szEdits)
	{
		szBefore.Init(szEdits, 0, (size)(szSize - szEdits));
		mpDialog->ApplyEdits(szBefore.Text());
		szBefore.Kill();
		szSize++;
	}
	mszDrawnEdits.Set(szSize);
	mpcContent->GetScript()->SetDialogDrawnCall(this, &CIDENewProject::DialogDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog drawn with edits waiting: a size: first resizes it and waits
// for it to be drawn again, else the edits are run.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::DialogDrawn(void)
{
	CChars		szEdits;
	const char*	szRest;
	int32		iWidth;
	int32		iHeight;

	szEdits.Init(mszDrawnEdits);
	mszDrawnEdits.Clear();
	if (mpDialog.IsNotNull())
	{
		if (sscanf(szEdits.Text(), "size:%dx%d", &iWidth, &iHeight) == 2)
		{
			//Painted now, laid out at its new size as a person's resize lays it out, before the edits after it run.
			mpDialog->GetDialog()->GetWindow()->ResizeDialog(iWidth, iHeight);
			mpDialog->GetDialog()->GetWindow()->PaintNow();
			szRest = strchr(szEdits.Text(), ';');
			if (szRest != NULL)
			{
				mszDrawnEdits.Set(szRest + 1);
				mpcContent->GetScript()->SetDialogDrawnCall(this, &CIDENewProject::DialogDrawn);
			}
		}
		else
		{
			ApplyEdits(szEdits.Text());
		}
	}
	szEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog; Create makes the project and opens it, or says why not.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProject::ShowDialog(void)
{
	CArrayChars	aszHCP65;
	CArrayChars	aszYours;
	CChars		szOpen;
	CChars		szWhyNot;
	CChars		szTemplate;
	CChars		szName;
	CChars		szLocation;
	bool		bGit;
	bool		bCreate;

	aszHCP65.Init();
	aszYours.Init();
	FindTemplates(&aszHCP65, &aszYours);
	OTMallocHeld<CIDENewProjectDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), &aszHCP65, &aszYours, mszTemplate.Text(), mszLocation.Text(), mpcContent->GetFolderIcon(), mpcContent->GetFileIcon());
	aszYours.Kill();
	aszHCP65.Kill();
	if (mpcContent->GetScript()->GetVariables()->szNewProjectEdits != NULL)
	{
		ApplyEdits(mpcContent->GetScript()->GetVariables()->szNewProjectEdits);
	}
	bCreate = mpDialog->Show();
	szTemplate.Init(mpDialog->GetTemplateDirectory());
	szName.Init(mpDialog->GetName());
	szLocation.Init(mpDialog->GetLocation());
	bGit = mpDialog->IsGit();
	mpDialog = NULL;
	if (bCreate)
	{
		szOpen.Init();
		szWhyNot.Init();
		if (Create(szTemplate.Text(), szName.Text(), szLocation.Text(), bGit, &szOpen, &szWhyNot))
		{
			if (!szWhyNot.Empty())
			{
				//Made, but git wouldn't: said, and the project opened anyway.
				mpcContent->ShowStatus(szWhyNot.Text());
			}
			mpcContent->GetSolutions()->OpenSolution(szOpen.Text());
		}
		else
		{
			mpcContent->ShowStatus(szWhyNot.Text());
		}
		szWhyNot.Kill();
		szOpen.Kill();
	}
	szLocation.Kill();
	szName.Kill();
	szTemplate.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The project szName made in szLocation from the template in
// szTemplateDirectory, the file to open in pszOpen; the template and
// location kept for next time.  Then git (AddToGit): if that fails, why is
// in pszWhyNot but the project is made.  False, with why in pszWhyNot, if
// it couldn't be made (nothing is left).
//
//////////////////////////////////////////////////////////////////////////
bool CIDENewProject::Create(const char* szTemplateDirectory, const char* szName, const char* szLocation, bool bGit, CChars* pszOpen, CChars* pszWhyNot)
{
	CProjectTemplate	cTemplate;
	CFileUtil			cFileUtil;
	CChars				szFolder;
	bool				bResult;

	cTemplate.Init();
	bResult = cTemplate.Read(szTemplateDirectory, pszWhyNot) && cTemplate.Make(szName, szLocation, pszOpen, pszWhyNot);
	cTemplate.Kill();
	if (!bResult)
	{
		return false;
	}
	mszTemplate.Set(szTemplateDirectory);
	mszLocation.Set(szLocation);
	cFileUtil.FullPath(&mszLocation);
	mpcContent->GetSettings()->WriteSettings();

	szFolder.Init(mszLocation);
	cFileUtil.AppendToPath(&szFolder, szName);
	pszWhyNot->Set("");
	AddToGit(szFolder.Text(), bGit, pszWhyNot);
	szFolder.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Q7, as IntelliJ IDEA does: the made folder szFolder staged in the
// working tree it is in; outside one, if bGit, made a repository with a
// .gitignore and every file staged.  Nothing is committed.  False, with
// why in pszWhyNot, if git couldn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENewProject::AddToGit(const char* szFolder, bool bGit, CChars* pszWhyNot)
{
	CGitRepository	cRepository;
	CTextFile		cFile;
	CFileUtil		cFileUtil;
	CChars			szRoot;
	CChars			szIgnore;
	CChars			szErrors;
	bool			bResult;

	if (!bGit)
	{
		return true;
	}
	szRoot.Init();
	szErrors.Init();
	if (FindGitRoot(szFolder, &szRoot))
	{
		cRepository.Init(szRoot.Text());
		bResult = cRepository.Add(szFolder);
	}
	else
	{
		szIgnore.Init(szFolder);
		cFileUtil.AppendToPath(&szIgnore, ".gitignore");
		cFile.Init(IDE_NEW_PROJECT_GITIGNORE);
		bResult = cFile.Write(szIgnore.Text()) && InitGitRepository(szFolder, &szErrors);
		cFile.Kill();
		szIgnore.Kill();
		cRepository.Init(szFolder);
		bResult = bResult && cRepository.AddAll();
	}
	if (!bResult)
	{
		pszWhyNot->Set("The project was made, but git couldn't add it: ");
		pszWhyNot->Append(szErrors.Empty() ? cRepository.GetErrors() : szErrors.Text());
	}
	cRepository.Kill();
	szErrors.Kill();
	szRoot.Kill();
	return bResult;
}

