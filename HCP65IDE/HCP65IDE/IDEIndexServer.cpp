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
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "BaseLib/XMLWriter.h"
#include "ClaudeLib/IndexServerFile.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEIndexCall.h"
#include "IDEIndexServer.h"


//<ClaudeIndex Serve="false"/> in the settings.
#define IDE_INDEX_SETTINGS_TAG		"ClaudeIndex"
#define IDE_INDEX_SERVE_ATTRIBUTE	"Serve"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcListener.Init();
	mszFile.Init();
	mbServing = true;
	mbWrite = false;
	miRetry = 0;
	muiAnswered = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::Class(void)
{
	CIDEFeature::Class();
	//noinspection RepeatedExpression: this class's own fields.
	U_Unknown(CIndexListener, mcListener);
	U_String(mszFile);
	U_Bool(mbServing);
	U_Bool(mbWrite);
	U_Int64(miRetry);
	U_Size(muiAnswered);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::Free(void)
{
	Stop();
	mszFile.Kill();
	mcListener.Kill();
	CIDEFeature::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: listening is started or stopped as the setting and the
// solutions open say, and the calls that have come are answered.  How long
// until it wants the next tick, -1 for when there is one.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEIndexServer::Poll(int64 iNow)
{
	size	i;
	bool	bCalls;

	if (!CanServe())
	{
		Stop();
		return -1;
	}
	if (!mcListener.IsListening() && !Start(iNow))
	{
		return IDE_INDEX_RETRY;
	}
	if (mbWrite)
	{
		mbWrite = false;
		WriteFile();
	}

	bCalls = mcListener.Poll(iNow);
	for (i = 0; i < mcListener.NumConnections(); i++)
	{
		if ((mcListener.GetConnection(i)->GetState() == ICS_Waiting) && IsAnswerable(mcListener.GetConnection(i), iNow))
		{
			AnswerCall(mcListener.GetConnection(i), iNow);
		}
	}
	return bCalls ? IDE_INDEX_CALL_POLL : IDE_INDEX_POLL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the IDE is to listen now.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexServer::CanServe(void)
{
	return mbServing && mpcContent->GetSolutions()->IsSolutionOpen() && (!IsIDEScriptedRun() || (getenv(INDEX_FOLDER_VARIABLE) != NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// Listens, and says where in the file.  False if it can't: nobody could
// find it without the file.  It is tried again after IDE_INDEX_RETRY.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexServer::Start(int64 iNow)
{
	if ((miRetry != 0) && (iNow < miRetry))
	{
		return false;
	}
	if (!mcListener.Start() || !WriteFile())
	{
		mcListener.Stop();
		miRetry = iNow + IDE_INDEX_RETRY;
		return false;
	}
	miRetry = 0;
	mbWrite = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls there are are dropped, and the file goes: as the IDE ends, the
// setting is turned off, or the last solution is closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::Stop(void)
{
	CFileUtil	cFileUtil;

	if (!mszFile.Empty())
	{
		cFileUtil.Delete(mszFile.Text());
		mszFile.Clear();
	}
	mcListener.Stop();
}


//////////////////////////////////////////////////////////////////////////
//
// The file that says where the IDE listens and what it has open, readable
// only by the user.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexServer::WriteFile(void)
{
	CIndexServerFile	cFile;
	CFileUtil			cFileUtil;
	CChars				szFile;
	bool				bWritten;

	GetIndexFileName(&szFile);
	bWritten = false;
	if (!szFile.Empty())
	{
		cFileUtil.TouchDir(szFile.Text(), true);
		cFile.Init();
		cFile.miPort = mcListener.GetPort();
		cFile.mszToken.Set(mcListener.GetToken());
		GetWorkspaceName(&cFile.mszWorkspace);
		mpcContent->GetSolutions()->FindCodeFolders(&cFile.maszRoots);
		cFile.miUsed = GetDebugTickCount();
		bWritten = cFile.Write(szFile.Text());
		cFile.Kill();
		if (bWritten)
		{
			mszFile.Set(szFile);
		}
	}
	szFile.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// What the answers call what is open: the workspace file's name, or
// without one the startup solution's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::GetWorkspaceName(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	const char*	szFile;

	szFile = mpcContent->GetWorkspace()->GetFile();
	if (StrEmpty(szFile))
	{
		szFile = mpcContent->GetWorkspace()->GetStartupSolution()->mszFile.Text();
	}
	pszDest->Set(FindPathFileName(szFile));
	cFileUtil.RemoveExtension(pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call has waited as long as it is to: the index has everything,
// or there has been time enough for it to.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexServer::IsAnswerable(CIndexConnection* pcConnection, int64 iNow)
{
	int64	iWaited;

	iWaited = pcConnection->GetWaited(iNow);
	if (iWaited < IDE_INDEX_NOTICE)
	{
		return false;
	}
	return (iWaited >= IDE_INDEX_WAIT) || (!mpcContent->GetCodeModel()->IsIndexing() && (mpcContent->GetExternalChanges()->GetNoticed()->NumElements() == 0) && mpcContent->GetEditedFiles()->IsCaughtUp());
}


//////////////////////////////////////////////////////////////////////////
//
// A call answered from the index as it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::AnswerCall(CIndexConnection* pcConnection, int64 iNow)
{
	CIDEIndexCall	cCall;
	CIndexAnswer	cAnswer;
	CChars			szWorkspace;

	szWorkspace.Init();
	GetWorkspaceName(&szWorkspace);
	cAnswer.Init();
	cCall.Init(mpcContent, pcConnection->GetRequest(), &cAnswer);
	cCall.Answer(szWorkspace.Text());
	pcConnection->Answer(cAnswer.IsError(), cAnswer.GetText(), cAnswer.GetLength(), iNow);
	muiAnswered++;
	cCall.Kill();
	cAnswer.Kill();
	szWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions open aren't those the file says.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::WorkspaceChanged(void)
{
	mbWrite = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is the one used last now, which its file says.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::WindowActivated(void)
{
	mbWrite = true;
	if (mcListener.IsListening())
	{
		mpcContent->GetWindow()->RequestTick(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Settings' tick box: the next tick starts or stops listening.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::SetServing(bool bServing)
{
	mbServing = bServing;
	miRetry = 0;
	mpcContent->GetWindow()->RequestTick(0);
	mpcContent->GetSettings()->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// Without the tag the index is served.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_INDEX_SETTINGS_TAG);
	if (pcTag)
	{
		pcTag->GetBoolAttribute(IDE_INDEX_SERVE_ATTRIBUTE, &mbServing);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_INDEX_SETTINGS_TAG);
	pcWriter->Attribute(IDE_INDEX_SERVE_ATTRIBUTE, mbServing);
	pcWriter->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether uiCalls calls have been answered and every answer has been sent:
// a script waits for it, so that the IDE doesn't end before a program it is
// checked with has what it asked for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexServer::HasAnswered(size uiCalls) const
{
	return (muiAnswered >= uiCalls) && (mcListener.NumConnections() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it listens and its file is there, for the checks: not where it
// listens, nor the token.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexServer::Print(void)
{
	CFileUtil	cFileUtil;

	printf("Index served: %s, file: %s\n", mcListener.IsListening() ? "yes" : "no", (!mszFile.Empty() && cFileUtil.Exists(mszFile.Text())) ? "yes" : "no");
	fflush(stdout);
}


bool CIDEIndexServer::IsServing(void) const { return mbServing; }
const char* CIDEIndexServer::GetFileName(void) const { return mszFile.Text(); }  //The file hcp65mcp finds this IDE by, "" while it doesn't serve.

