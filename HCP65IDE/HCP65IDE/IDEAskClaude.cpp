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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "ClaudeLib/IndexServerFile.h"
#include "ClaudeLib/IndexTools.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEAskClaude.h"


#define IDE_CLAUDE_POLL		50		//Milliseconds between looks at Claude while it works.

#define IDE_CLAUDE_SETTINGS_TAG			"Claude"
#define IDE_CLAUDE_DIRECTORY_ATTRIBUTE	"Directory"
#define IDE_CLAUDE_FOLDER_ATTRIBUTE		"Folder"


//Where Claude is started, by EIDEClaudeDirectory: its name in the settings file and what the settings page shows.
static const char*	gaszIDEClaudeDirectoryNames[ICD_NumDirectories] = { "Solution", "Repository", "Folder" };
static const char*	gaszIDEClaudeDirectoryTexts[ICD_NumDirectories] = { "The startup solution's folder", "The startup solution's repository", "The folder below" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcClaude.Init();
	muiClaudeReloaded = 0;
	muiClaudeTools = 0;
	meDirectory = ICD_Solution;
	mszFolder.Init();
	mszAskedDirectory.Init();
	mcRegistration.Init();
	mbRegistering = false;
	mszRegistered.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpClaudePane);
	M_Pointer(mpClaudeTool);
	M_Pointer(mpClaudeMenu);
	U_Unknown(CClaudeCommand, mcClaude);
	U_Size(muiClaudeReloaded);
	U_Size(muiClaudeTools);
	U_Enum(meDirectory);
	U_String(mszFolder);
	U_String(mszAskedDirectory);
	U_Unknown(CIndexRegistration, mcRegistration);
	U_Bool(mbRegistering);
	U_String(mszRegistered);
	M_Pointer(mpRegistered);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::Free(void)
{
	if (mpClaudePane.IsNotNull() && mpClaudePane->GetSendButton().IsNotNull())
	{
		mpClaudePane->GetSendButton()->GetClickEvent()->Remove(this);
		mpClaudePane->GetStopButton()->GetClickEvent()->Remove(this);
		mpClaudePane->GetNewButton()->GetClickEvent()->Remove(this);
		mpClaudePane->GetRequestArea()->GetEnterEvent()->Remove(this);
	}
	//A request Claude is still working on is stopped.
	mcClaude.Kill();
	mszRegistered.Kill();
	mcRegistration.Kill();
	mszAskedDirectory.Kill();
	mszFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Send, or Enter in the request's box: the request typed in the Claude
// tab is sent.  The keys go back to the request's box from the button, so
// the next can be typed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ClaudeSendClicked(void)
{
	CChars	szRequest;

	szRequest.Init(mpClaudePane->GetRequest());
	szRequest.StripWhitespace(true);
	if (!szRequest.Empty() && AskClaude(szRequest.Text()))
	{
		mpClaudePane->SetRequest("");
	}
	szRequest.Kill();
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpClaudePane->GetRequestArea());
}


//////////////////////////////////////////////////////////////////////////
//
// Stop: Claude is stopped.  What it changed stays changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ClaudeStopClicked(void)
{
	if (mcClaude.IsRunning())
	{
		mcClaude.Terminate();
		mpClaudePane->AppendNote("Stopped.", true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// New Conversation: the next request starts one, with nothing said
// before.  Not while Claude is working.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ClaudeNewClicked(void)
{
	if (mcClaude.IsRunning())
	{
		mpClaudePane->SetStatus("Claude is still working: stop it first.");
		return;
	}
	mcClaude.Forget();
	mszAskedDirectory.Clear();
	mpClaudePane->Clear();
	mpClaudePane->SetStatus("New conversation.");
}


//////////////////////////////////////////////////////////////////////////
//
// Sends szRequest to Claude Code, run in the solution's folder (or the
// open file's, with no solution), carrying the conversation on.  Where the
// caret and the selection are in the open file is said after it.  Files
// with unsaved changes are saved first: Claude reads them from the disk.
// False if Claude is already working or couldn't be started.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAskClaude::AskClaude(const char* szRequest)
{
	CChars	szDirectory;
	CChars	szFull;
	CChars	szMessage;
	bool	bResult;

	ShowClaudeTab();
	if (mcClaude.IsRunning())
	{
		mpClaudePane->SetStatus("Claude is still working on the last request.");
		return false;
	}

	szDirectory.Init();
	if (!GetClaudeDirectory(&szDirectory))
	{
		if (szDirectory.Empty())
		{
			mpClaudePane->SetStatus("Open a solution or a file first: Claude works in its folder.");
		}
		else
		{
			szMessage.Init("Claude wasn't asked: its folder [");
			mpcContent->GetPaths()->AppendShown(&szMessage, szDirectory.Text());
			szMessage.Append("] isn't there.  It is set in File, Settings, Claude.");
			mpClaudePane->SetStatus(szMessage.Text());
			szMessage.Kill();
		}
		szDirectory.Kill();
		return false;
	}
	if (!mpcContent->GetDocuments()->SaveAllFiles())
	{
		szDirectory.Kill();
		mpClaudePane->SetStatus("Claude wasn't asked: a file couldn't be saved.");
		return false;
	}

	szFull.Init(szRequest);
	AppendClaudeContext(&szFull);
	mpClaudePane->SetDirectory(szDirectory.Text());
	if (!mszAskedDirectory.Empty() && !mszAskedDirectory.Equals(szDirectory.Text()))
	{
		//Claude Code keeps a conversation with the folder it was started in, and can't carry it on from another.
		mcClaude.Forget();
		mpClaudePane->AppendNote("Claude's folder changed: a new conversation.", false);
	}
	mszAskedDirectory.Set(szDirectory.Text());
	mpClaudePane->AppendRequest(szRequest);
	muiClaudeReloaded = 0;
	muiClaudeTools = 0;
	AddClaudeDirectories(szDirectory.Text());
	GiveClaudeIndex();
	bResult = mcClaude.Start(szDirectory.Text(), szFull.Text());
	szFull.Kill();
	szDirectory.Kill();

	if (!bResult)
	{
		mpClaudePane->AppendNote("Claude Code couldn't be started: is claude on the path?", true);
		mpClaudePane->SetStatus("");
		return false;
	}
	mpClaudePane->SetStatus("Claude is working.");
	mpcContent->GetWindow()->RequestTick(IDE_CLAUDE_POLL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder Claude is started in, as the settings have it: the startup
// solution's (the open file's if no solution is open), the repository
// that is in (itself if it is in none), or the settings' folder, from the
// solution's if it isn't a full path.  False with pszDirectory empty if
// neither a solution nor a file is open, and with the folder in it if the
// settings' folder isn't there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAskClaude::GetClaudeDirectory(CChars* pszDirectory)
{
	CFileUtil	cFileUtil;
	CChars		szRoot;

	if (!GetSolutionDirectory(pszDirectory))
	{
		return false;
	}

	if (meDirectory == ICD_Repository)
	{
		szRoot.Init();
		if (FindGitRoot(pszDirectory->Text(), &szRoot))
		{
			pszDirectory->Set(szRoot.Text());
		}
		szRoot.Kill();
	}
	else if ((meDirectory == ICD_Folder) && !mszFolder.Empty())
	{
		if (cFileUtil.IsAbsolutePath(mszFolder.Text()))
		{
			pszDirectory->Set(mszFolder.Text());
		}
		else
		{
			cFileUtil.AppendToPath(pszDirectory, mszFolder.Text());
		}
		MakeFullGitPath(pszDirectory);
		return cFileUtil.IsDirectory(pszDirectory->Text());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The startup solution's folder, or the open file's if no solution is
// open.  False if neither is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAskClaude::GetSolutionDirectory(CChars* pszDirectory)
{
	CFileUtil	cFileUtil;

	if (mpcContent->GetSolutions()->IsSolutionOpen())
	{
		pszDirectory->Append(mpcContent->GetSolutions()->GetStartupFile());
	}
	else if (HasActiveTab())
	{
		pszDirectory->Append(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
	}
	else
	{
		return false;
	}
	cFileUtil.FullPath(pszDirectory);
	cFileUtil.RemoveLastFromPath(pszDirectory);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The folders Claude may work in as well as szDirectory, the one it is run
// in, and those in it: the open solutions' code's (FindCodeFolders).
// Without them it can't read or search the projects that aren't under the
// startup solution's folder, which is most of them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::AddClaudeDirectories(const char* szDirectory)
{
	CArrayChars	aszFolders;
	CChars		szRun;
	size		i;

	mcClaude.ClearDirectories();
	szRun.Init(szDirectory);
	MakeFullGitPath(&szRun);
	aszFolders.Init();
	mpcContent->GetSolutions()->FindCodeFolders(&aszFolders);
	for (i = 0; i < aszFolders.NumElements(); i++)
	{
		if (!IsGitPathIn(aszFolders.GetText(i), szRun.Text()))
		{
			mcClaude.AddDirectory(aszFolders.GetText(i));
		}
	}
	aszFolders.Kill();
	szRun.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Claude is given this IDE's index to ask: the hcp65mcp built with it, all
// its tools allowed (a headless run can't ask), and the variable that names
// this IDE's file, of the IDEs that may be open.  Not while the index isn't
// served, and then a server Claude Code is set up with is left to find an
// IDE itself.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::GiveClaudeIndex(void)
{
	CChars		szProgram;
	CChars		szServers;
	const char*	szFile;

	szFile = mpcContent->GetIndexServer()->GetFileName();
	szProgram.Init();
	szServers.Init();
	if (!StrEmpty(szFile) && FindIndexProgram(&szProgram))
	{
		GetIndexServerConfiguration(szProgram.Text(), &szServers);
	}
	mcClaude.SetServers(szServers.Text());
	mcClaude.SetAllowedTools(szServers.Empty() ? "" : INDEX_SERVER_RULE);
	SetClaudeVariable(INDEX_FILE_VARIABLE, szServers.Empty() ? NULL : szFile);
	szServers.Kill();
	szProgram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts registering the hcp65mcp built with this IDE with Claude Code.
// PollRegistration says when it has ended, and ShowRegistered how.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::RegisterIndex(void)
{
	CChars	szProgram;

	if (mbRegistering)
	{
		return;
	}
	mbRegistering = true;
	mszRegistered.Clear();
	szProgram.Init();
	if (!FindIndexProgram(&szProgram))
	{
		mszRegistered.Set("The index wasn't registered: " INDEX_PROGRAM_NAME " isn't beside the IDE's program.\nBuild the HCP65MCP project, then register it again.");
	}
	else if (!mcRegistration.Start(szProgram.Text()))
	{
		mszRegistered.Set("The index wasn't registered: Claude Code couldn't be started.  Is claude on the path?");
	}
	szProgram.Kill();
	mpcContent->GetWindow()->RequestTick(IDE_CLAUDE_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
// True while the index is being registered.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAskClaude::PollRegistration(void) { return mbRegistering && mcRegistration.Poll(); }


//////////////////////////////////////////////////////////////////////////
//
// How registering the index ended, in a dialog over pOwner: what is still to
// be done in Claude Code, or what went wrong.  From a posted call, as any
// dialog is shown.  Nothing if it has been said already.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ShowRegistered(Ptr<CWindow> pOwner)
{
	CChars	szOutput;
	bool	bSucceeded;

	if (!mbRegistering)
	{
		return;
	}
	mbRegistering = false;
	bSucceeded = mszRegistered.Empty() && mcRegistration.Succeeded();
	if (bSucceeded)
	{
		mszRegistered.Set("Claude Code sessions started from now on can ask this IDE where a symbol is defined and used.\n"
						  "\n"
						  "Claude Code asks before it first uses each of the index's tools.  To allow them all, type /permissions in a\n"
						  "session and allow this rule, or add it to \"allow\" under \"permissions\" in .claude/settings.json in your home folder:");
	}
	else if (mszRegistered.Empty())
	{
		szOutput.Init(mcRegistration.GetOutput());
		szOutput.StripWhitespace(true);
		mszRegistered.Set("The index wasn't registered.  Claude Code said:\n");
		mszRegistered.Append(szOutput.Empty() ? "nothing.  Is claude on the path?" : szOutput.Text());
		szOutput.Kill();
	}
	OTMallocHeld<CMessageDialog>(mpRegistered, pOwner, mpcContent->GetDialogLook(), "Register with Claude Code", mszRegistered.Text());
	if (bSucceeded)
	{
		mpRegistered->AddItem(INDEX_SERVER_RULE);
	}
	mpRegistered->GetDialog()->SetCancelCaption(NULL);
	mpRegistered->Show();
	mpRegistered = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The settings were closed while the index was being registered: its end is
// said over the IDE's window.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::RegistrationEnded(void)
{
	ShowRegistered(mpcContent->GetWindow());
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: what was said when registering the index ended.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::PrintRegistration(void)
{
	printf("Registered: [%s]\n", mszRegistered.Text());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// After the request, where the user is: the open file, the caret's line
// and the lines selected, counted from 1 as Claude counts them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::AppendClaudeContext(CChars* pszRequest)
{
	CFileUtil		cFileUtil;
	CChars			szFile;
	Ptr<CTextArea>	pEditor;
	size			uiStart;
	size			uiEnd;
	size			uiFirst;
	size			uiLast;

	if (!HasActiveTab())
	{
		return;
	}
	pEditor = mpcContent->GetDocuments()->GetEditor();

	szFile.Init(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
	cFileUtil.FullPath(&szFile);
	pszRequest->Append("\n\n(From the HCP65 IDE: the file open in the editor is ");
	pszRequest->Append(szFile);
	szFile.Kill();
	pszRequest->Append(", with the caret on line ");
	pszRequest->Append((uint64)(pEditor->FindLine(pEditor->GetCaretPosition()) + 1));
	if (pEditor->GetSelection(&uiStart, &uiEnd) && (uiEnd > uiStart))
	{
		uiFirst = pEditor->FindLine(uiStart);
		uiLast = pEditor->FindLine(uiEnd - 1);
		if (uiFirst == uiLast)
		{
			pszRequest->Append(" and part of it selected");
		}
		else
		{
			pszRequest->Append(" and lines ");
			pszRequest->Append((uint64)(uiFirst + 1));
			pszRequest->Append(" to ");
			pszRequest->Append((uint64)(uiLast + 1));
			pszRequest->Append(" selected");
		}
	}
	pszRequest->Append(".)");
}


//////////////////////////////////////////////////////////////////////////
//
// What Claude has done since the last look goes in the Claude tab, and
// files it changed that are open are read again.  When it finishes every
// open file is looked at, in case it changed one some other way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::PollClaude(Ptr<CWindow> pWindow)
{
	CArrayClaudeEvents	aEvents;
	CClaudeEvent*		pcEvent;
	bool				bRunning;
	size				i;
	CChars				szStatus;

	if (mbRegistering)
	{
		if (PollRegistration())
		{
			pWindow->RequestTick(IDE_CLAUDE_POLL);
		}
		else
		{
			pWindow->Post(this, &CIDEAskClaude::RegistrationEnded);
		}
	}
	if (!mcClaude.IsRunning())
	{
		return;
	}

	aEvents.Init();
	bRunning = mcClaude.Poll(&aEvents);
	szStatus.Init();
	for (i = 0; i < aEvents.NumElements(); i++)
	{
		pcEvent = aEvents.Get(i);
		mpClaudePane->AppendEvent(pcEvent);
		if (pcEvent->GetType() == CET_ToolUse)
		{
			muiClaudeTools++;
		}
		else if (pcEvent->GetType() == CET_Finished)
		{
			szStatus.Append(pcEvent->IsError() ? "Failed" : "Done");
			if (pcEvent->GetDetail()[0] != '\0')
			{
				szStatus.Append(", $");
				szStatus.Append(pcEvent->GetDetail());
			}
			szStatus.Append('.');
		}
	}
	aEvents.Kill();

	ReloadClaudeFiles(!bRunning);

	if (bRunning)
	{
		//Claude finishes a moment before it exits: the finished status stays until it does.
		if (!szStatus.Empty())
		{
			mpClaudePane->SetStatus(szStatus.Text());
		}
		else if ((muiClaudeTools > 0) && !mcClaude.IsFinished())
		{
			szStatus.Append("Claude is working: ");
			AppendIDECount(&szStatus, muiClaudeTools, " tool used.", " tools used.");
			mpClaudePane->SetStatus(szStatus.Text());
		}
		pWindow->RequestTick(IDE_CLAUDE_POLL);
	}
	else
	{
		if (szStatus.Empty() && !mcClaude.IsFinished())
		{
			//It exited without saying it had finished: stopped, or it failed before it started.
			if (!mcClaude.GetErrors()->Empty())
			{
				mpClaudePane->AppendNote(mcClaude.GetErrors()->Text(), true);
			}
			szStatus.Append("Claude stopped (exit code ");
			szStatus.Append((int32)mcClaude.GetExitCode());
			szStatus.Append(").");
		}
		if (!szStatus.Empty())
		{
			mpClaudePane->SetStatus(szStatus.Text());
		}
	}
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The open files Claude has changed since the last look are read again.
// With bAll every open file is looked at, and read again if it is no
// longer what its tab shows.  A tab with changes of its own isn't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ReloadClaudeFiles(bool bAll)
{
	CArrayChars*		paszChanged;
	Ptr<CIDEEditorTab>	pTab;
	size				i;

	//Every file read again is one edit for undo: undoing any of them undoes them all.
	mpcContent->GetEdit()->BeginUndoGroup();
	paszChanged = mcClaude.GetChangedFiles();
	for (; muiClaudeReloaded < paszChanged->NumElements(); muiClaudeReloaded++)
	{
		pTab = FindClaudeTab(paszChanged->GetText(muiClaudeReloaded));
		if (pTab.IsNotNull())
		{
			ReloadClaudeFile(pTab);
		}
	}

	if (bAll)
	{
		for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
		{
			ReloadClaudeFile(mpcContent->GetDocuments()->GetTab(i));
		}
	}
	mpcContent->GetEdit()->EndUndoGroup();
}


//////////////////////////////////////////////////////////////////////////
//
// pTab shows its file as it is on the disk, if that is different.  False
// if it couldn't be read, or the tab has changes of its own.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAskClaude::ReloadClaudeFile(Ptr<CIDEEditorTab> pTab)
{
	CFileUtil		cFileUtil;
	CChars			szNote;
	EIDEDiskReload	eReload;

	eReload = mpcContent->GetDocuments()->ReloadFromDisk(pTab);
	if ((eReload == IDR_Same) || (eReload == IDR_Missing))
	{
		return eReload == IDR_Same;
	}

	szNote.Init();
	cFileUtil.GetFileName(&szNote, pTab->GetFileName());
	if (eReload == IDR_Edited)
	{
		szNote.Append(" changed, but it has unsaved changes so it wasn't read again.");
		mpClaudePane->AppendNote(szNote.Text(), true);
	}
	else
	{
		szNote.Append(" read again.");
		mpClaudePane->AppendNote(szNote.Text(), false);
	}
	szNote.Kill();
	return eReload == IDR_Reloaded;
}


//////////////////////////////////////////////////////////////////////////
//
// The open file that is szFileName as Claude named it: a full path, in
// any case, with either slash.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEAskClaude::FindClaudeTab(const char* szFileName)
{
	CFileUtil	cFileUtil;
	CChars		szWanted;
	CChars		szTab;
	size		i;
	bool		bFound;

	szWanted.Init(szFileName);
	szWanted.Replace('/', '\\');
	bFound = false;
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		szTab.Init(mpcContent->GetDocuments()->GetTab(i)->GetFileName());
		cFileUtil.FullPath(&szTab);
		szTab.Replace('/', '\\');
		bFound = StringInsensitiveCompare(szTab.Text(), szWanted.Text()) == 0;
		szTab.Kill();
		if (bFound)
		{
			break;
		}
	}
	szWanted.Kill();
	return bFound ? mpcContent->GetDocuments()->GetTab(i) : Ptr<CIDEEditorTab>();
}


//////////////////////////////////////////////////////////////////////////
//
// True if the texts are the same but for carriage returns.
//
//////////////////////////////////////////////////////////////////////////
bool SameIDEText(const char* szText1, const char* szText2)
{
	for (;;)
	{
		while (*szText1 == '\r')
		{
			szText1++;
		}
		while (*szText2 == '\r')
		{
			szText2++;
		}
		if (*szText1 != *szText2)
		{
			return false;
		}
		if (*szText1 == '\0')
		{
			return true;
		}
		szText1++;
		szText2++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ShowClaudeTab(void)
{
	mpcContent->GetDock()->Show(mpClaudeTool);
}


//////////////////////////////////////////////////////////////////////////
//
// The Settings page's: where Claude is started, written with the
// settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::SetDirectorySettings(EIDEClaudeDirectory eDirectory, const char* szFolder)
{
	meDirectory = eDirectory;
	mszFolder.Set(szFolder);
	mszFolder.StripWhitespace(true);
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// <Claude Directory="Repository" Folder=""/> in the settings.  Without it
// Claude is started in the startup solution's folder.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;

	pcTag = pcSettings->GetTag(IDE_CLAUDE_SETTINGS_TAG);
	if (pcTag == NULL)
	{
		return;
	}
	FindIDEClaudeDirectory(pcTag->GetStringAttribute(IDE_CLAUDE_DIRECTORY_ATTRIBUTE), &meDirectory);
	szValue = pcTag->GetStringAttribute(IDE_CLAUDE_FOLDER_ATTRIBUTE);
	if (szValue)
	{
		mszFolder.Set(szValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_CLAUDE_SETTINGS_TAG);
	pcWriter->Attribute(IDE_CLAUDE_DIRECTORY_ATTRIBUTE, GetIDEClaudeDirectoryName(meDirectory));
	pcWriter->Attribute(IDE_CLAUDE_FOLDER_ATTRIBUTE, mszFolder.Text());
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// The directory named szName in the settings file.  False, with
// peDirectory as it was, if it is NULL or none is.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDEClaudeDirectory(const char* szName, EIDEClaudeDirectory* peDirectory)
{
	size	i;

	i = FindStringInList(szName, gaszIDEClaudeDirectoryNames, ICD_NumDirectories);
	if (i == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	*peDirectory = (EIDEClaudeDirectory)i;
	return true;
}


const char* GetIDEClaudeDirectoryName(EIDEClaudeDirectory eDirectory) { return gaszIDEClaudeDirectoryNames[eDirectory]; }  //In the settings file.
const char* GetIDEClaudeDirectoryText(EIDEClaudeDirectory eDirectory) { return gaszIDEClaudeDirectoryTexts[eDirectory]; }  //On the settings page.
EIDEClaudeDirectory CIDEAskClaude::GetDirectorySetting(void) const { return meDirectory; }
const char* CIDEAskClaude::GetFolderSetting(void) const { return mszFolder.Text(); }
Ptr<CIDEClaudePane> CIDEAskClaude::GetClaudePane(void) const { return mpClaudePane; }
Ptr<CDockPane> CIDEAskClaude::GetTool(void) const { return mpClaudeTool; }
Ptr<CIDEOutputMenu> CIDEAskClaude::GetClaudeMenu(void) const { return mpClaudeMenu; }


//////////////////////////////////////////////////////////////////////////
//
// Ask Claude, in the editors' menu: the Claude tab is shown and the box a
// request is typed in has the keys.  The request sent says where the
// caret and the selection are (AppendClaudeContext), so "explain this"
// is about what was selected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Claude.Ask", "Ask Claude...", "", Ptr<CImageCel>(), this, &CIDEAskClaude::ShowRequest);
}


void CIDEAskClaude::AddEditorItems(Ptr<CMenuContainer> pMenu) { pMenu->AddItem(mpcContent->GetCommands()->Find("Claude.Ask")); }


void CIDEAskClaude::ShowRequest(void)
{
	mpcContent->GetDock()->Activate(mpClaudeTool);
	mpcContent->GetWindow()->Layout();
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpClaudePane->GetRequestArea());
}


//////////////////////////////////////////////////////////////////////////
//
// The Claude tab, with its Send, Stop and New Conversation buttons, put
// at psPlace.  The conversation's context menu has Stop and New
// Conversation after its Copies; the box a request is typed in keeps the
// window's text menu (Cut, Copy, Paste, Select All).
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::CreatePane(SDockPlace* psPlace)
{
	OTMallocHeld<CIDEClaudePane>(mpClaudePane, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetFontColours()->GetFont(mpcContent->GetTheme()->GetColour(TC_Icon)), mpcContent->GetCodeFamily());
	mpClaudePane->GetSendButton()->GetClickEvent()->Add(this, &CIDEAskClaude::ClaudeSendClicked);
	mpClaudePane->GetStopButton()->GetClickEvent()->Add(this, &CIDEAskClaude::ClaudeStopClicked);
	mpClaudePane->GetNewButton()->GetClickEvent()->Add(this, &CIDEAskClaude::ClaudeNewClicked);
	//Enter sends the request as Send does, and Shift+Enter starts a line in it, as IntelliJ IDEA's chat.
	mpClaudePane->GetRequestArea()->SetEnterEvent(true);
	mpClaudePane->GetRequestArea()->GetEnterEvent()->Add(this, &CIDEAskClaude::ClaudeSendClicked);
	OTMallocHeld<CIDEOutputMenu>(mpClaudeMenu, mpcContent, mpClaudePane->GetConversationArea());
	mpClaudeMenu->AddSeparator();
	mpClaudeMenu->AddOwnCommand("Claude.Stop", "Stop", "", this, &CIDEAskClaude::ClaudeStopClicked)->SetEnabledCheck(this, &CIDEAskClaude::IsClaudeRunning);
	mpClaudeMenu->AddOwnCommand("Claude.NewConversation", "New Conversation", "", this, &CIDEAskClaude::ClaudeNewClicked);
	mpClaudeTool = mpcContent->GetDock()->AddPane(IDE_CLAUDE_ID, "Claude", NULL, mpClaudePane->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// What Claude is writing is kept in view.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAskClaude::ScrollToEnd(void)
{
	if (mpClaudePane.IsNotNull())
	{
		mpClaudePane->ScrollToEnd();
	}
}
bool CIDEAskClaude::IsClaudeRunning(void) { return mcClaude.IsRunning(); }

