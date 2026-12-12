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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/RoundedBoxCanvasDraw.h"
#include "BuildLib/ProjectTemplate.h"
#include "GitLib/GitRepository.h"
#include "IDENewProjectDialog.h"
#include "IDEText.h"


#define IDE_NEW_PROJECT_WIDTH		760
#define IDE_NEW_PROJECT_HEIGHT		400
#define IDE_NEW_PROJECT_LIST_WIDTH	220
#define IDE_NEW_PROJECT_GAP			12


//////////////////////////////////////////////////////////////////////////
//
// The templates in paszHCP65's folders and then paszYours's (each a
// template's folder; one whose Template.xml can't be read isn't listed),
// szTemplate's chosen if it is there, and szLocation as the location.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::Init(Ptr<CWindow> pOwner, SDialogLook* psLook, CArrayChars* paszHCP65, CArrayChars* paszYours, const char* szTemplate, const char* szLocation, Ptr<CImageCel> pFolderIcon, Ptr<CImageCel> pFileIcon)
{
	Ptr<CComponent>	pBody;
	size			i;

	PreInit();

	maszDirectories.Init();
	maszNames.Init();
	maszDescriptions.Init();
	maiRows.Init();
	miTemplate = -1;
	mbInRepository = false;
	mbUpdating = false;
	mpFolderIcon = pFolderIcon;
	mpFileIcon = pFileIcon;

	OMallocHeld<CDialog>(mpDialog, pOwner, psLook, "New Project");
	mpDialog->SetResizable(IDE_NEW_PROJECT_WIDTH / 2, IDE_NEW_PROJECT_HEIGHT / 2);
	mpDialog->SetOKCaption(IDE_NEW_PROJECT_CREATE);
	pBody = CreateBody();
	mpDialog->SetBody(pBody, mpName);
	mpDialog->SetApprover(this, &CIDENewProjectDialog::Approve);

	mbUpdating = true;
	AddTemplates(paszHCP65, NULL);
	AddTemplates(paszYours, IDE_NEW_PROJECT_YOURS);
	mpLocation->SetText(szLocation);
	mbUpdating = false;
	for (i = 0; i < maszDirectories.NumElements(); i++)
	{
		if ((miTemplate == -1) || (StringCompare(maszDirectories.GetText(i), szTemplate) == 0))
		{
			miTemplate = (int32)i;
		}
	}
	SelectTemplate(miTemplate);
	DefaultName();

	mpList->GetSelectionEvent()->Add(this, &CIDENewProjectDialog::SelectionChanged);
	mpName->GetChangeEvent()->Add(this, &CIDENewProjectDialog::FieldChanged);
	mpLocation->GetChangeEvent()->Add(this, &CIDENewProjectDialog::FieldChanged);
	mpChoose->GetClickEvent()->Add(this, &CIDENewProjectDialog::ChooseClicked);
	ShowFolder();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::Class(void)
{
	M_Pointer(mpDialog);
	M_Pointer(mpList);
	M_Pointer(mpScrollPane);
	M_Pointer(mpDescription);
	M_Pointer(mpName);
	M_Pointer(mpLocation);
	M_Pointer(mpChoose);
	M_Pointer(mpFolder);
	M_Pointer(mpGit);
	M_Pointer(mpError);
	M_Pointer(mpChooser);
	M_Pointer(mpFolderIcon);
	M_Pointer(mpFileIcon);
	U_Unknown(CArrayChars, maszDirectories);
	U_Unknown(CArrayChars, maszNames);
	U_Unknown(CArrayChars, maszDescriptions);
	U_Unknown(CArrayInt, maiRows);
	U_Int32(miTemplate);
	U_Bool(mbInRepository);
	U_Bool(mbUpdating);
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog takes itself off the widgets still here.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::Free(void)
{
	if (mpDialog.IsNotNull())
	{
		mpDialog->ClearApprover();
	}
	if (mpList.IsNotNull())
	{
		mpList->GetSelectionEvent()->Remove(this);
	}
	if (mpName.IsNotNull())
	{
		mpName->GetChangeEvent()->Remove(this);
	}
	if (mpLocation.IsNotNull())
	{
		mpLocation->GetChangeEvent()->Remove(this);
	}
	if (mpChoose.IsNotNull())
	{
		mpChoose->GetClickEvent()->Remove(this);
	}
	maszDirectories.Kill();
	maszNames.Kill();
	maszDescriptions.Kill();
	maiRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDENewProjectDialog::Save(CObjectWriter* pcFile) { return false; }
bool CIDENewProjectDialog::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// The templates on the left; on the right the chosen one's description,
// the name, the location with its chooser, the folder to be made, the git
// box and why Create won't do.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CIDENewProjectDialog::CreateBody(void)
{
	Ptr<CWindow>			pWindow;
	SDialogLook*			psLook;
	Ptr<CGridContainer>		pBody;
	Ptr<CGridContainer>		pLocation;
	Ptr<CGridContainer>		pRight;
	Ptr<CForm>				pForm;
	Ptr<CFillContainer>		pGap;
	SInsets					sInsets;

	pWindow = mpDialog->GetWindow();
	psLook = mpDialog->GetLook();

	sInsets.Init(0, 0);
	OMallocHeld<CListContainer>(mpList, pWindow, psLook->pcTheme);
	mpList->SetHighlightDraws(OMalloc<CRoundedBoxCanvasDraw>(psLook->pcTheme->GetColour(TC_ListSelected), 4, &sInsets), OMalloc<CRoundedBoxCanvasDraw>(psLook->pcTheme->GetColour(TC_ListHover), 4, &sInsets));
	mpList->SetAlignment(CSH_Stretch, CSV_Top);
	OMallocHeld<CScrollPane>(mpScrollPane, pWindow, psLook->pcTheme);
	mpScrollPane->SetContent(mpList);
	mpScrollPane->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpScrollPane->SetDesiredSize(IDE_NEW_PROJECT_LIST_WIDTH, -1);

	//Wrapped to the width the form gives it, so as tall as its lines; read like a label: no caret, selection or focus.
	OMallocHeld<CTextArea>(mpDescription, pWindow, psLook->pcTheme, psLook->pcTheme->GetFont(), "");
	mpDescription->SetWordWrap(true);
	mpDescription->SetEditable(false);
	mpDescription->SetSelectable(false);
	mpDescription->SetCanGetFocus(false);
	mpDescription->SetAlignment(CSH_Stretch, CSV_Top);
	mpName = mpDialog->CreateField();
	mpLocation = mpDialog->CreateField();
	OMallocHeld<CButton>(mpChoose, pWindow, psLook->pcTheme, "...");
	mpChoose->SetAlignment(CSH_Left, CSV_Center);
	pLocation = OMalloc<CGridContainer>(pWindow);
	pLocation->SetAlignment(CSH_Stretch, CSV_Center);
	pLocation->AddComponent(mpLocation, 0, 0, 1, 1, 1, 0);
	pGap = OMalloc<CFillContainer>(pWindow);
	pGap->SetDesiredSize(IDE_NEW_PROJECT_GAP / 2, 1);
	pLocation->AddComponent(pGap, 1, 0);
	pLocation->AddComponent(mpChoose, 2, 0);
	mpFolder = mpDialog->GetForm()->CreateLabel("", true);
	OMallocHeld<CCheckBox>(mpGit, pWindow, psLook->pcTheme, IDE_NEW_PROJECT_GIT_CREATE, true);
	mpGit->SetAlignment(CSH_Left, CSV_Center);
	mpError = mpDialog->GetForm()->CreateLabel("", false);

	pForm = OMalloc<CForm>(pWindow, psLook);
	pForm->AddRow(NULL, mpDescription);
	pForm->AddRow("Name", mpName);
	pForm->AddRow("Location", pLocation);
	pForm->AddRow("", mpFolder);
	pForm->AddRow("", mpGit);
	pForm->AddRow(NULL, mpError);

	//What is left over goes under the rows, which keeps them at the top.
	pRight = OMalloc<CGridContainer>(pWindow);
	pRight->AddComponent(pForm, 0, 0, 1, 1, 1, 0);
	pRight->AddComponent(OMalloc<CFillContainer>(pWindow), 0, 1, 1, 1, 1, 1);

	pBody = OMalloc<CGridContainer>(pWindow);
	pBody->AddComponent(mpScrollPane, 0, 0, 1, 1, 0, 1);
	pGap = OMalloc<CFillContainer>(pWindow);
	pGap->SetDesiredSize(IDE_NEW_PROJECT_GAP, 1);
	pBody->AddComponent(pGap, 1, 0);
	pBody->AddComponent(pRight, 2, 0, 1, 1, 1, 1);
	return pBody;
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each readable template in paszDirectories, after a heading
// row (which can't be chosen) if szHeading is given and there are any.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::AddTemplates(CArrayChars* paszDirectories, const char* szHeading)
{
	CProjectTemplate	cTemplate;
	CChars				szWhyNot;
	Ptr<CLabel>			pLabel;
	size				i;
	bool				bHeading;

	bHeading = szHeading != NULL;
	szWhyNot.Init();
	for (i = 0; i < paszDirectories->NumElements(); i++)
	{
		cTemplate.Init();
		if (cTemplate.Read(paszDirectories->GetText(i), &szWhyNot))
		{
			if (bHeading)
			{
				pLabel = OMalloc<CLabel>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme->GetFont(), szHeading);
				pLabel->SetAlignment(CSH_Left, CSV_Center);
				mpList->AddItem(pLabel, false);
				maiRows.Add(-1);
				bHeading = false;
			}
			maiRows.Add((int)maszDirectories.NumElements());
			maszDirectories.Add(cTemplate.GetDirectory());
			maszNames.Add(cTemplate.GetName());
			maszDescriptions.Add(cTemplate.GetDescription());
			pLabel = OMalloc<CLabel>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme->GetFont(), cTemplate.GetName());
			pLabel->SetAlignment(CSH_Left, CSV_Center);
			mpList->AddItem(pLabel);
		}
		cTemplate.Kill();
	}
	szWhyNot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The template iTemplate chosen: its row selected and its description
// shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::SelectTemplate(int32 iTemplate)
{
	size	i;

	miTemplate = iTemplate;
	mbUpdating = true;
	for (i = 0; i < maiRows.NumElements(); i++)
	{
		if ((iTemplate >= 0) && (maiRows.GetValue(i) == iTemplate))
		{
			mpList->Select((int32)i);
		}
	}
	mbUpdating = false;
	mpDescription->SetText((iTemplate >= 0) ? maszDescriptions.GetText(iTemplate) : "There are no project templates.");
}


//////////////////////////////////////////////////////////////////////////
//
// A row chosen in the list: the heading isn't a template.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::SelectionChanged(void)
{
	int32	iRow;

	if (mbUpdating)
	{
		return;
	}
	iRow = mpList->GetSelected();
	if ((iRow >= 0) && ((size)iRow < maiRows.NumElements()) && (maiRows.GetValue(iRow) >= 0))
	{
		SelectTemplate(maiRows.GetValue(iRow));
	}
	else
	{
		SelectTemplate(miTemplate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The name or the location typed in.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::FieldChanged(void)
{
	if (!mbUpdating)
	{
		ShowFolder();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The location chosen with the folder chooser, which starts in it.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::ChooseClicked(CButton* pcButton)
{
	CFileUtil	cFileUtil;
	CChars		szStart;

	szStart.Init(mpLocation->GetText());
	cFileUtil.AppendToPath(&szStart, "x");
	OMallocHeld<CFileChooser>(mpChooser, mpDialog->GetWindow(), mpDialog->GetLook(), "Choose Location", false, szStart.Text(), (SFileChooserType*)NULL, 0, mpFolderIcon, mpFileIcon);
	szStart.Kill();
	mpChooser->SetChoosesFolder();
	if (mpChooser->Show())
	{
		mpLocation->SetText(mpChooser->GetChosen());
	}
	mpChooser = NULL;
	ShowFolder();
}


//////////////////////////////////////////////////////////////////////////
//
// The folder that will be made under the fields, the git box as the
// location is in a working tree or not, and why Create won't do.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::ShowFolder(void)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	CChars		szRoot;
	CChars		szProblem;
	bool		bInRepository;

	szFolder.Init(mpLocation->GetText());
	cFileUtil.FullPath(&szFolder);
	cFileUtil.AppendToPath(&szFolder, mpName->GetText());
	mpFolder->SetText(szFolder.Text());
	szFolder.Kill();

	szRoot.Init();
	bInRepository = (mpLocation->GetText()[0] != '\0') && FindGitRoot(mpLocation->GetText(), &szRoot);
	szRoot.Kill();
	if (bInRepository != mbInRepository)
	{
		mbInRepository = bInRepository;
		mpGit->SetCaption(mbInRepository ? IDE_NEW_PROJECT_GIT_ADD : IDE_NEW_PROJECT_GIT_CREATE);
	}

	szProblem.Init();
	FindProblem(&szProblem);
	mpError->SetText(szProblem.Text());
	szProblem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why Create won't do, in pszDest: no template, the name, or the
// location.  False if it will.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENewProjectDialog::FindProblem(CChars* pszDest)
{
	if (miTemplate < 0)
	{
		pszDest->Set("There are no project templates.");
		return true;
	}
	if (!IsProjectNameUsable(mpName->GetText(), pszDest))
	{
		return true;
	}
	if (!IsProjectLocationUsable(mpLocation->GetText(), mpName->GetText(), pszDest))
	{
		return true;
	}
	pszDest->Set("");
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A name for the project that the location hasn't: Untitled, else
// Untitled2, Untitled3 and so on, as IntelliJ IDEA's untitled1.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::DefaultName(void)
{
	CChars	szName;
	CChars	szWhyNot;
	int		i;

	szName.Init(IDE_NEW_PROJECT_DEFAULT_NAME);
	szWhyNot.Init();
	for (i = 2; (i < 1000) && !IsProjectLocationUsable(mpLocation->GetText(), szName.Text(), &szWhyNot); i++)
	{
		szName.Set(IDE_NEW_PROJECT_DEFAULT_NAME);
		szName.Append(i);
	}
	mbUpdating = true;
	mpName->SetText(szName.Text());
	mbUpdating = false;
	szWhyNot.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Create closes the dialog only when the template, the name and the
// location will do; otherwise the form says why.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENewProjectDialog::Approve(void)
{
	ShowFolder();
	return mpError->GetText()[0] == '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// For checking, what a user would do in the dialog, separated by
// semicolons: template:<name>, name:<text>, location:<folder>, git:<0|1>,
// print, which prints the form, printrows, which prints the description's
// rows as it is wrapped, and check, which prints whether Create would
// close it and why not.  CIDENewProject::ApplyEdits adds size:.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	size		i;
	size		j;
	char*		sz;
	const char*	szArgument;
	bool		bApproved;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		sz = aszEdits.GetText(i);
		if ((szArgument = FindIDEStepArgument(sz, "template:")) != NULL)
		{
			for (j = 0; j < maszNames.NumElements(); j++)
			{
				if (StringCompare(maszNames.GetText(j), szArgument) == 0)
				{
					SelectTemplate((int32)j);
				}
			}
			ShowFolder();
		}
		else if ((szArgument = FindIDEStepArgument(sz, "name:")) != NULL)
		{
			mpName->SetText(szArgument);
			ShowFolder();
		}
		else if ((szArgument = FindIDEStepArgument(sz, "location:")) != NULL)
		{
			mpLocation->SetText(szArgument);
			ShowFolder();
		}
		else if ((szArgument = FindIDEStepArgument(sz, "git:")) != NULL)
		{
			mpGit->SetTicked(atoi(szArgument) != 0);
		}
		else if (strcmp(sz, "print") == 0)
		{
			printf("New Project templates:");
			for (j = 0; j < maiRows.NumElements(); j++)
			{
				printf((maiRows.GetValue(j) < 0) ? " [%s]" : " %s", (maiRows.GetValue(j) < 0) ? IDE_NEW_PROJECT_YOURS : maszNames.GetText(maiRows.GetValue(j)));
			}
			printf("\nNew Project form: template [%s] name [%s] git [%s %s]\n", (miTemplate >= 0) ? maszNames.GetText(miTemplate) : "", mpName->GetText(), mpGit->GetCaption(), mpGit->IsTicked() ? "ticked" : "not ticked");
			printf("New Project description: %s\n", mpDescription->GetText());
			fflush(stdout);
		}
		else if (strcmp(sz, "printrows") == 0)
		{
			PrintDescriptionRows();
		}
		else if (strcmp(sz, "check") == 0)
		{
			bApproved = Approve();
			PrintIDEDialogCheck("New Project", bApproved, mpError->GetText());
		}
	}
	aszEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// For checking, the description's width and each row it is wrapped to.
//
//////////////////////////////////////////////////////////////////////////
void CIDENewProjectDialog::PrintDescriptionRows(void)
{
	CChars	szRow;
	size	uiRow;
	size	uiStart;
	size	uiEnd;
	bool	bRowEnd;

	printf("New Project description rows (%d wide):", mpDescription->GetActualSize().x);
	szRow.Init();
	for (uiRow = 0; mpDescription->HasRows() && (uiRow < mpDescription->NumRows()); uiRow++)
	{
		uiStart = mpDescription->GetRowStart(uiRow);
		uiEnd = mpDescription->GetRowEnd(uiRow, &bRowEnd);
		szRow.Clear();
		szRow.AppendSubString(mpDescription->GetText(), uiStart, uiEnd);
		szRow.StripWhitespace();
		printf(" [%s]", szRow.Text());
	}
	szRow.Kill();
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// True if Create closed it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDENewProjectDialog::Show(void)
{
	return mpDialog->Show(IDE_NEW_PROJECT_WIDTH, IDE_NEW_PROJECT_HEIGHT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDialog> CIDENewProjectDialog::GetDialog(void) const { return mpDialog; }
const char* CIDENewProjectDialog::GetTemplateDirectory(void) { return (miTemplate >= 0) ? maszDirectories.GetText(miTemplate) : ""; }
const char* CIDENewProjectDialog::GetName(void) { return mpName->GetText(); }
const char* CIDENewProjectDialog::GetLocation(void) { return mpLocation->GetText(); }
bool CIDENewProjectDialog::IsGit(void) { return mpGit->IsTicked(); }
bool CIDENewProjectDialog::IsInRepository(void) const { return mbInRepository; }

