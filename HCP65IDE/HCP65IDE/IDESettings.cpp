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
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDESettings.h"


//The keymap's groups, in the order they're shown: the part of a command's name before its dot and what's shown.
static SKeymapGroup	gasIDEKeymapGroups[] =
{
	{ "File", "File" },
	{ "Edit", "Edit" },
	{ "Navigate", "Navigate" },
	{ "Refactor", "Refactor" },
	{ "View", "View" },
	{ "Git", "Git" },
	{ "Build", "Build" },
	{ "Run", "Run" },
	{ "Debug", "Debug" },
	{ "Window", "Window" },
	{ "Explorer", "Solution Explorer" },
	{ "Editor", "Editor Actions" },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mszKeymapFile.Init();
	mszSettingsFile.Init();
	mbInspections = false;
	mszCheck.Init();
	mbKeyRepeat = true;
	muiKeyRepeatDelay = IDE_KEY_REPEAT_DELAY;
	muiKeyRepeatRate = IDE_KEY_REPEAT_RATE;
	muiCodeFontSize = IDE_CODE_FONT_SIZE;
	mbWheelZoom = true;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::Class(void)
{
	CIDEFeature::Class();
	U_String(mszKeymapFile);
	U_String(mszSettingsFile);
	U_Bool(mbInspections);
	U_String(mszCheck);
	U_Bool(mbKeyRepeat);
	U_UInt32(muiKeyRepeatDelay);
	U_UInt32(muiKeyRepeatRate);
	U_UInt32(muiCodeFontSize);
	U_Bool(mbWheelZoom);
	M_Pointer(mpDialog);
	M_Pointer(mpKeymapPage);
	M_Pointer(mpTemplatesPage);
	M_Pointer(mpDuplicatesPage);
	M_Pointer(mpRefactoringPage);
	M_Pointer(mpSolutionPage);
	M_Pointer(mpClaudePage);
	M_Pointer(mpEditorPage);
	M_Pointer(mpTodoPage);
	M_Pointer(mpInspectionsPage);
	M_Pointer(mpIndexingPage);
	M_Pointer(mpGitPage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::Free(void)
{
	mszCheck.Kill();
	mszSettingsFile.Kill();
	mszKeymapFile.Kill();
}


const char* CIDESettings::GetKeymapFile(void) const { return mszKeymapFile.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// A check's capture:<keys> shows Add Shortcut once the settings dialog is
// drawn, from the IDE's script (see CKeymapPageWatcher).
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ShowCaptureWhenDrawn(CKeymapPage* pcPage) { mpcContent->GetScript()->SetDialogDrawnCall(pcPage, &CKeymapPage::ShowCapture); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("File.Settings", "Settings...", "Control+Alt+S", Ptr<CImageCel>(), this, &CIDESettings::ShowDialog);
	pCommands->Add("View.IncreaseFontSize", "Increase Font Size", "Control+=", Ptr<CImageCel>(), this, &CIDESettings::IncreaseFontSize);
	pCommands->Add("View.DecreaseFontSize", "Decrease Font Size", "Control+-", Ptr<CImageCel>(), this, &CIDESettings::DecreaseFontSize);
	pCommands->Add("View.ResetFontSize", "Reset Font Size", "Control+0", Ptr<CImageCel>(), this, &CIDESettings::ResetFontSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The user's keys, from szFile, before the commands are bound.  It being
// missing only means none have been changed; one that can't be read is
// said, and the commands keep their own keys.  "" keeps none.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ReadKeymap(const char* szFile)
{
	CFileUtil	cFileUtil;

	mszKeymapFile.Set(szFile);
	if (!mszKeymapFile.Empty() && cFileUtil.Exists(szFile))
	{
		if (!mpcContent->GetCommands()->ReadKeys(szFile))
		{
			gcLogger.Warning2(__METHOD__, " Keymap [", szFile, "] couldn't be read: the default keys are used.", NULL);
			mpcContent->ShowStatus("The keymap couldn't be read: the default keys are used.");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the IDE keeps of how the user left it, from szFile, as it starts:
// each part of the IDE reads its own from the file's root (Find Usages its
// groups).  It being missing only means nothing has been kept; "" keeps
// nothing.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ReadSettings(const char* szFile)
{
	CIDEResultsWindow*	apcWindows[IDE_NUM_RESULTS_WINDOWS];
	size				uiWindows;
	size				i;
	CXMLFile	cFile;
	CFileUtil	cFileUtil;
	CMarkupTag*	pcRoot;

	mszSettingsFile.Set(szFile);
	if (mszSettingsFile.Empty() || !cFileUtil.Exists(szFile))
	{
		return;
	}
	cFile.Init();
	pcRoot = ReadVcxXMLFile(&cFile, szFile) ? cFile.mcMarkup.mpcDoc->GetRootTag() : NULL;
	if (pcRoot && (StringCompare(pcRoot->GetName(), IDE_SETTINGS_TAG) == 0))
	{
		uiWindows = mpcContent->GetResultsWindows(apcWindows);
		for (i = 0; i < uiWindows; i++)
		{
			apcWindows[i]->ReadSettings(pcRoot);
		}
		mpcContent->GetRename()->ReadSettings(pcRoot);
		mpcContent->GetFileRename()->ReadSettings(pcRoot);
		mpcContent->GetNewProject()->ReadSettings(pcRoot);
		mpcContent->GetFileTemplates()->ReadSettings(pcRoot);
		mpcContent->GetAskClaude()->ReadSettings(pcRoot);
		mpcContent->GetIndexServer()->ReadSettings(pcRoot);
		mpcContent->GetEditorSettings()->ReadSettings(pcRoot);
		mpcContent->GetStructure()->ReadSettings(pcRoot);
		mpcContent->GetFind()->ReadSettings(pcRoot);
		mpcContent->GetSolutions()->ReadSettings(pcRoot);
		mpcContent->GetNavigator()->ReadSettings(pcRoot);
		mpcContent->GetIncludes()->ReadSettings(pcRoot);
		mpcContent->GetReformat()->ReadSettings(pcRoot);
		mpcContent->GetIndexing()->ReadSettings(pcRoot);
		mpcContent->GetGitUpdate()->ReadSettings(pcRoot);
		ReadKeyRepeat(pcRoot);
		ReadCodeFont(pcRoot);
	}
	else
	{
		gcLogger.Warning2(__METHOD__, " Settings [", szFile, "] couldn't be read.", NULL);
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What ReadSettings reads, written when a part of it changes.  False if
// it couldn't be written; true if it was, or nothing is kept.
//
//////////////////////////////////////////////////////////////////////////
bool CIDESettings::WriteSettings(void)
{
	CIDEResultsWindow*	apcWindows[IDE_NUM_RESULTS_WINDOWS];
	size				uiWindows;
	size				i;
	CXMLWriter	cWriter;
	CFileUtil	cFileUtil;
	bool		bResult;

	if (mszSettingsFile.Empty())
	{
		return true;
	}
	cFileUtil.TouchDir(mszSettingsFile.Text(), true);
	cWriter.Init();
	cWriter.Begin(IDE_SETTINGS_TAG);
	uiWindows = mpcContent->GetResultsWindows(apcWindows);
	for (i = 0; i < uiWindows; i++)
	{
		apcWindows[i]->WriteSettings(&cWriter);
	}
	mpcContent->GetRename()->WriteSettings(&cWriter);
	mpcContent->GetFileRename()->WriteSettings(&cWriter);
	mpcContent->GetNewProject()->WriteSettings(&cWriter);
	mpcContent->GetFileTemplates()->WriteSettings(&cWriter);
	mpcContent->GetAskClaude()->WriteSettings(&cWriter);
	mpcContent->GetIndexServer()->WriteSettings(&cWriter);
	mpcContent->GetEditorSettings()->WriteSettings(&cWriter);
	mpcContent->GetStructure()->WriteSettings(&cWriter);
	mpcContent->GetFind()->WriteSettings(&cWriter);
	mpcContent->GetSolutions()->WriteSettings(&cWriter);
	mpcContent->GetNavigator()->WriteSettings(&cWriter);
	mpcContent->GetIncludes()->WriteSettings(&cWriter);
	mpcContent->GetReformat()->WriteSettings(&cWriter);
	mpcContent->GetIndexing()->WriteSettings(&cWriter);
	mpcContent->GetGitUpdate()->WriteSettings(&cWriter);
	cWriter.Begin("KeyRepeat");
	cWriter.Attribute("On", mbKeyRepeat);
	cWriter.Attribute("Delay", (int32)muiKeyRepeatDelay);
	cWriter.Attribute("Rate", (int32)muiKeyRepeatRate);
	cWriter.End();
	cWriter.Begin("CodeFont");
	cWriter.Attribute("Size", (int32)muiCodeFontSize);
	cWriter.Attribute("WheelZoom", mbWheelZoom);
	cWriter.End();
	cWriter.End();
	bResult = cWriter.Write(mszSettingsFile.Text());
	cWriter.Kill();
	return bResult;
}


const char* CIDESettings::GetSettingsFile(void) const { return mszSettingsFile.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// <KeyRepeat On="true" Delay="500" Rate="30"/> in the settings: whether
// held keys repeat, after how many milliseconds and how many times a
// second.  Without it, or with a number out of range, they repeat as
// Windows' defaults do.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ReadKeyRepeat(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;
	int			iValue;

	pcTag = pcSettings->GetTag("KeyRepeat");
	if (pcTag == NULL)
	{
		return;
	}
	szValue = pcTag->GetStringAttribute("On");
	mbKeyRepeat = (szValue == NULL) || (StringCompare(szValue, "false") != 0);
	szValue = pcTag->GetStringAttribute("Delay");
	iValue = (szValue != NULL) ? atoi(szValue) : 0;
	muiKeyRepeatDelay = ((iValue >= IDE_KEY_REPEAT_MIN_DELAY) && (iValue <= IDE_KEY_REPEAT_MAX_DELAY)) ? (uint32)iValue : IDE_KEY_REPEAT_DELAY;
	szValue = pcTag->GetStringAttribute("Rate");
	iValue = (szValue != NULL) ? atoi(szValue) : 0;
	muiKeyRepeatRate = ((iValue >= IDE_KEY_REPEAT_MIN_RATE) && (iValue <= IDE_KEY_REPEAT_MAX_RATE)) ? (uint32)iValue : IDE_KEY_REPEAT_RATE;
}


//////////////////////////////////////////////////////////////////////////
//
// The Editor page's: held keys repeat (bRepeat) after uiDelay
// milliseconds, uiRate times a second, from now on.  The page writes the
// settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::SetKeyRepeat(bool bRepeat, uint32 uiDelay, uint32 uiRate)
{
	mbKeyRepeat = bRepeat;
	muiKeyRepeatDelay = uiDelay;
	muiKeyRepeatRate = uiRate;
	ApplyKeyRepeat();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's input is given the key repeat, once it has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ApplyKeyRepeat(void)
{
	CComponentInput*	pcInput;

	pcInput = mpcContent->GetWindow().IsNotNull() ? mpcContent->GetWindow()->GetComponentInput() : NULL;
	if (pcInput)
	{
		pcInput->SetRepeat(mbKeyRepeat ? muiKeyRepeatDelay : 0, 1000 / muiKeyRepeatRate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// <CodeFont Size="13" WheelZoom="true"/> in the settings: the code's font
// size, as it was last zoomed, and whether Control and the wheel zoom it.
// A size out of range is the default's.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ReadCodeFont(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;
	int			iValue;

	pcTag = pcSettings->GetTag("CodeFont");
	if (pcTag == NULL)
	{
		return;
	}
	szValue = pcTag->GetStringAttribute("Size");
	iValue = (szValue != NULL) ? atoi(szValue) : 0;
	muiCodeFontSize = ((iValue >= IDE_CODE_FONT_MIN_SIZE) && (iValue <= IDE_CODE_FONT_MAX_SIZE)) ? (uint32)iValue : IDE_CODE_FONT_SIZE;
	szValue = pcTag->GetStringAttribute("WheelZoom");
	mbWheelZoom = (szValue == NULL) || (StringCompare(szValue, "false") != 0);
	ApplyCodeFontSize();
}


//////////////////////////////////////////////////////////////////////////
//
// The Editor page's: the code's font size, and whether Control and the
// wheel zoom it.  The page writes the settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::SetCodeFont(uint32 uiSize, bool bWheelZoom)
{
	mbWheelZoom = bWheelZoom;
	ZoomCodeFont(uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Every code view (editors, previews, the Build, Run and Indexing tool
// windows' text, diffs) is in the code font family's default size: each
// text area in it is laid out again in the new size as the window is
// (CTextArea::SeeFamilySize).
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ApplyCodeFontSize(void)
{
	if (mpcContent->GetCodeFamily().IsNotNull())
	{
		mpcContent->GetCodeFamily()->SetDefaultPixelSize((float32)muiCodeFontSize);
		if (mpcContent->GetWindow().IsNotNull())
		{
			mpcContent->GetWindow()->InvalidateLayout();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The code zoomed to uiSize (kept in range), as IntelliJ's Increase and
// Decrease Font Size zoom all its editors: the active editor's caret is
// kept in view and the size is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ZoomCodeFont(uint32 uiSize)
{
	Ptr<CIDEEditorTab>	pTab;
	char				szStatus[64];

	uiSize = (uiSize < IDE_CODE_FONT_MIN_SIZE) ? IDE_CODE_FONT_MIN_SIZE : ((uiSize > IDE_CODE_FONT_MAX_SIZE) ? IDE_CODE_FONT_MAX_SIZE : uiSize);
	if (uiSize == muiCodeFontSize)
	{
		return;
	}
	muiCodeFontSize = uiSize;
	ApplyCodeFontSize();
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNotNull())
	{
		mpcContent->GetWindow()->Layout();
		pTab->GetEditor()->ShowCaret();
	}
	snprintf(szStatus, sizeof(szStatus), "Font size: %d", (int)muiCodeFontSize);
	mpcContent->ShowStatus(szStatus);
}


void CIDESettings::IncreaseFontSize(void) { ZoomCodeFont(muiCodeFontSize + 1); WriteSettings(); }
void CIDESettings::DecreaseFontSize(void) { ZoomCodeFont(muiCodeFontSize - 1); WriteSettings(); }
void CIDESettings::ResetFontSize(void) { ZoomCodeFont(IDE_CODE_FONT_SIZE); WriteSettings(); }


//////////////////////////////////////////////////////////////////////////
//
// After View's other items: the code's zoom.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::AddViewItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddSeparator();
	pMenu->AddItem(mpcContent->GetCommands()->Find("View.IncreaseFontSize"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("View.DecreaseFontSize"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("View.ResetFontSize"));
}


//////////////////////////////////////////////////////////////////////////
//
// Scroll panes pass Control and the wheel on (CScrollPane::WheelAction):
// pRoot, the window's container, gets it from whatever it was over.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::AddZoomWheel(Ptr<CComponent> pRoot)
{
	pRoot->AddInputAction(IAF_Wheel, NULL, this, &CIDESettings::ZoomWheel);
}


//////////////////////////////////////////////////////////////////////////
//
// Control and the wheel: over code (a text area in the code font) it
// zooms one size a notch, up bigger, unless the Editor page turned that
// off; anywhere else, or then, it scrolls what it is over as the wheel
// alone does.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ZoomWheel(SComponentInputEvent* psEvent)
{
	Ptr<CComponent>		pComponent;
	Ptr<CTextArea>		pText;
	Ptr<CScrollPane>	pPane;

	if (!psEvent->bControl)
	{
		psEvent->bPass = true;
		return;
	}
	for (pComponent = mpcContent->GetWindow()->GetFocus()->GetMouseOverComponent(); pComponent.IsNotNull(); pComponent = pComponent->GetParent())
	{
		pText = pComponent;
		if (mbWheelZoom && pText.IsNotNull() && pText.IsInstanceOfTemplateClass() && (pText->GetFontFamily() == mpcContent->GetCodeFamily()))
		{
			if (psEvent->iDown != 0)
			{
				ZoomCodeFont((uint32)((int32)muiCodeFontSize - psEvent->iDown));
				WriteSettings();
			}
			return;
		}
		pPane = pComponent;
		if (pPane.IsNotNull() && pPane.IsInstanceOfTemplateClass() && pPane->Wheel(psEvent->iRight, psEvent->iDown))
		{
			return;
		}
	}
	psEvent->bPass = true;
}


bool CIDESettings::IsKeyRepeat(void) const { return mbKeyRepeat; }
uint32 CIDESettings::GetKeyRepeatDelay(void) const { return muiKeyRepeatDelay; }
uint32 CIDESettings::GetKeyRepeatRate(void) const { return muiKeyRepeatRate; }
uint32 CIDESettings::GetCodeFontSize(void) const { return muiCodeFontSize; }
bool CIDESettings::IsWheelZoom(void) const { return mbWheelZoom; }


//////////////////////////////////////////////////////////////////////////
//
// What OK keeps applies now, and is written for next time.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ShowDialog(void)
{
	Ptr<CWindow>	pWindow;
	CChars			szProblem;
	size			uiPage;
	bool			bOK;

	pWindow = mpcContent->GetWindow();
	OTMallocHeld<CSettingsDialog>(mpDialog, pWindow, mpcContent->GetDialogLook());
	OTMallocHeld<CKeymapPage>(mpKeymapPage, mpDialog->GetDialog(), mpcContent->GetCommands(), pWindow->GetComponentInput(), gasIDEKeymapGroups, sizeof(gasIDEKeymapGroups) / sizeof(gasIDEKeymapGroups[0]), this);
	mpDialog->AddPage(mpKeymapPage);
	OTMallocHeld<CIDEFileTemplatesPage>(mpTemplatesPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpTemplatesPage);
	OTMallocHeld<CIDEDuplicatesPage>(mpDuplicatesPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpDuplicatesPage);
	OTMallocHeld<CIDERefactoringPage>(mpRefactoringPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpRefactoringPage);
	OTMallocHeld<CIDESolutionPage>(mpSolutionPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpSolutionPage);
	OTMallocHeld<CIDEClaudePage>(mpClaudePage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpClaudePage);
	OTMallocHeld<CIDEEditorPage>(mpEditorPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpEditorPage);
	OTMallocHeld<CIDETodoPage>(mpTodoPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpTodoPage);
	OTMallocHeld<CIDEInspectionsPage>(mpInspectionsPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpInspectionsPage);
	OTMallocHeld<CIDEIndexingPage>(mpIndexingPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpIndexingPage);
	OTMallocHeld<CIDEGitPage>(mpGitPage, mpcContent, mpDialog->GetDialog());
	mpDialog->AddPage(mpGitPage);
	if (mpcContent->GetScript()->GetVariables()->szKeymapEdits != NULL)
	{
		mpKeymapPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szKeymapEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szTemplateEdits != NULL)
	{
		mpTemplatesPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szTemplateEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szDuplicatesEdits != NULL)
	{
		mpDuplicatesPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szDuplicatesEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szRefactoringEdits != NULL)
	{
		mpRefactoringPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szRefactoringEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szSolutionEdits != NULL)
	{
		mpSolutionPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szSolutionEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szClaudeEdits != NULL)
	{
		mpClaudePage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szClaudeEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szEditorEdits != NULL)
	{
		mpEditorPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szEditorEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szTodoEdits != NULL)
	{
		mpTodoPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szTodoEdits);
	}
	uiPage = FindPage(mpcContent->GetScript()->GetVariables()->szSettingsPage);
	if (mbInspections)
	{
		uiPage = FindPage(mpInspectionsPage->GetTitle());
		mpInspectionsPage->SelectCheck(mszCheck.Text());
		mbInspections = false;
	}
	if (mpcContent->GetScript()->GetVariables()->szInspectionsEdits != NULL)
	{
		mpInspectionsPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szInspectionsEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szIndexingEdits != NULL)
	{
		mpIndexingPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szIndexingEdits);
	}
	if (mpcContent->GetScript()->GetVariables()->szGitEdits != NULL)
	{
		mpGitPage->ApplyEdits(mpcContent->GetScript()->GetVariables()->szGitEdits);
	}
	bOK = mpDialog->Show(uiPage);
	szProblem.Init(mpTemplatesPage->GetKeepProblem());
	szProblem.Append((szProblem.Empty() || (mpInspectionsPage->GetKeepProblem()[0] == '\0')) ? "" : "  ")->Append(mpInspectionsPage->GetKeepProblem());
	mpKeymapPage = NULL;
	mpTemplatesPage = NULL;
	mpDuplicatesPage = NULL;
	mpRefactoringPage = NULL;
	mpSolutionPage = NULL;
	mpClaudePage = NULL;
	mpEditorPage = NULL;
	mpTodoPage = NULL;
	mpInspectionsPage = NULL;
	mpIndexingPage = NULL;
	mpGitPage = NULL;
	mpDialog = NULL;

	if (bOK)
	{
		mpcContent->GetCommands()->BindKeys(pWindow->GetComponentInput());
		if (mszKeymapFile.Empty())
		{
			mpcContent->ShowStatus("Changed the keymap.");
		}
		else if (mpcContent->GetCommands()->WriteKeys(mszKeymapFile.Text()))
		{
			mpcContent->ShowStatus("Saved the keymap.");
		}
		else
		{
			mpcContent->ShowStatus("Changed the keymap, but it couldn't be saved for next time.");
		}
		if (!szProblem.Empty())
		{
			mpcContent->ShowStatus(szProblem.Text());
		}
	}
	szProblem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog on its Inspections page, with a check selected if szCheck
// names one.
//
//////////////////////////////////////////////////////////////////////////
void CIDESettings::ShowInspections(const char* szCheck)
{
	mbInspections = true;
	mszCheck.Set(szCheck ? szCheck : "");
	ShowDialog();
}


//////////////////////////////////////////////////////////////////////////
//
// The place among Settings' pages of the one titled szTitle (a picture
// of a page opens Settings on it), the first's if NULL or none is.
//
//////////////////////////////////////////////////////////////////////////
size CIDESettings::FindPage(const char* szTitle)
{
	CSettingsPage*	apcPages[11];
	size			i;

	if (szTitle == NULL)
	{
		return 0;
	}
	apcPages[0] = &mpKeymapPage;
	apcPages[1] = &mpTemplatesPage;
	apcPages[2] = &mpDuplicatesPage;
	apcPages[3] = &mpRefactoringPage;
	apcPages[4] = &mpSolutionPage;
	apcPages[5] = &mpClaudePage;
	apcPages[6] = &mpEditorPage;
	apcPages[7] = &mpTodoPage;
	apcPages[8] = &mpInspectionsPage;
	apcPages[9] = &mpIndexingPage;
	apcPages[10] = &mpGitPage;
	for (i = 0; i < 11; i++)
	{
		if (StringCompare(apcPages[i]->GetTitle(), szTitle) == 0)
		{
			return i;
		}
	}
	gcLogger.Warning2(__METHOD__, " Settings has no page [", szTitle, "].", NULL);
	return 0;
}

