/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ClaudeLib

Codaphela ClaudeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ClaudeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ClaudeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/ConnectSocket.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "IndexClient.h"


#define INDEX_READ_SIZE	4096

#define INDEX_INSTEAD	" Search the text instead, or index the solution with hcp65index (-usages, -classes)."


//////////////////////////////////////////////////////////////////////////
//
// For a Claude Code started in szFolder.  An IDE is waited iTimeout
// milliseconds for.
//
//////////////////////////////////////////////////////////////////////////
void CIndexClient::Init(const char* szFolder, int iTimeout)
{
	mszFolder.Init(szFolder);
	miTimeout = iTimeout;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexClient::Kill(void)
{
	mszFolder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Asks the IDE used last of those that have the folder's code open, or the
// one HCP65_IDE_INDEX names.  The file of one that is no longer running is
// deleted, and the next is asked.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexClient::CallTool(const SMCPTool* psTool, CMCPArguments* pcArguments, CChars* pszAnswer)
{
	CFileUtil			cFileUtil;
	CIndexServerFiles	cFiles;
	CIndexServerFile*	pcFile;
	CIndexRequest		cRequest;
	CChars				szRequest;
	size				uiRequest;
	EIndexAsked			eAsked;
	bool				bError;
	size				i;

	cRequest.Init();
	cRequest.mszTool.Set(psTool->szName);
	cRequest.mszFolder.Set(mszFolder.Text());
	for (i = 0; i < pcArguments->NumElements(); i++)
	{
		cRequest.mcArguments.Add(pcArguments->GetName(i), pcArguments->GetValue(i));
	}

	szRequest.Init();
	cRequest.Write(&szRequest, "");
	uiRequest = szRequest.Length();
	szRequest.Kill();
	if (uiRequest > INDEX_REQUEST_LIMIT)
	{
		//The IDE would drop it with nothing said.
		pszAnswer->Append("What was asked for is too long.");
		cRequest.Kill();
		return false;
	}

	cFiles.Init();
	cFiles.Read();
	bError = true;
	eAsked = IA_Gone;
	for (i = 0; (i < cFiles.NumElements()) && (eAsked != IA_Answered) && (eAsked != IA_Busy); i++)
	{
		pcFile = cFiles.Get(i);
		if (cFiles.IsNamed() || pcFile->IsFor(mszFolder.Text()))
		{
			eAsked = Ask(pcFile, &cRequest, &bError, pszAnswer);
			if ((eAsked == IA_Gone) && pcFile->IsUnchanged())
			{
				cFileUtil.Delete(pcFile->mszFileName.Text());
			}
			else if (eAsked == IA_Busy)
			{
				pszAnswer->Append("The IDE (")->Append(pcFile->mszWorkspace)->Append(") is open but didn't answer in ");
				pszAnswer->Append((int64)(miTimeout / 1000))->Append(" seconds: it is busy, or has a dialog open. Ask again later." INDEX_INSTEAD);
			}
		}
	}
	if ((eAsked == IA_Gone) || (eAsked == IA_NotIDE))
	{
		SayNoIDE(&cFiles, pszAnswer);
	}
	cFiles.Kill();
	cRequest.Kill();
	return !bError;
}


//////////////////////////////////////////////////////////////////////////
//
// Why there was no one to ask.
//
//////////////////////////////////////////////////////////////////////////
void CIndexClient::SayNoIDE(CIndexServerFiles* pcFiles, CChars* pszAnswer)
{
	CChars	szOthers;
	size	i;

	if (pcFiles->IsNamed())
	{
		pszAnswer->Append("The IDE this session was started from isn't serving its index: it has closed, has nothing open, or has it turned off in Settings." INDEX_INSTEAD);
		return;
	}

	//Those that weren't asked are open on something else, or were.
	szOthers.Init();
	for (i = 0; i < pcFiles->NumElements(); i++)
	{
		if (!pcFiles->Get(i)->IsFor(mszFolder.Text()))
		{
			szOthers.Append(szOthers.Empty() ? "" : ", ")->Append(pcFiles->Get(i)->mszWorkspace);
		}
	}
	if (szOthers.Empty())
	{
		pszAnswer->Append("No IDE is running with its index served, so there is no index to ask.");
	}
	else
	{
		pszAnswer->Append("No IDE has the code of ")->Append(mszFolder)->Append(" open, only: ")->Append(szOthers)->Append('.');
	}
	pszAnswer->Append(INDEX_INSTEAD);
	szOthers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Sends the request and takes the answer, by miTimeout.  pszAnswer is
// given a text only for IA_Answered.
//
//////////////////////////////////////////////////////////////////////////
EIndexAsked CIndexClient::Ask(CIndexServerFile* pcFile, CIndexRequest* pcRequest, bool* pbError, CChars* pszAnswer)
{
	CConnectSocket		cSocket;
	SIndexAnswerHeader	sHeader;
	CChars				szText;
	EIndexAsked			eAsked;
	char				acRead[INDEX_READ_SIZE];
	int64				iUntil;
	int64				iLeft;
	int					iReceived;
	bool				bHeader;

	cSocket.Init("127.0.0.1", pcFile->miPort);
	if (!cSocket.Connect())
	{
		cSocket.Kill();
		return IA_Gone;
	}

	szText.Init();
	pcRequest->Write(&szText, pcFile->mszToken.Text());
	iUntil = GetDebugTickCount() + miTimeout;
	bHeader = false;
	eAsked = cSocket.SendAll(szText.Text(), (int)szText.Length()) ? IA_Busy : IA_NotIDE;
	szText.Clear();

	//Busy until it is known to be something else.
	while (eAsked == IA_Busy)
	{
		iLeft = iUntil - GetDebugTickCount();
		if ((iLeft <= 0) || (cSocket.WaitForData((int)iLeft) == SOCKET_WAIT_TIMEOUT))
		{
			break;
		}
		if (!cSocket.ReceiveNow(acRead, INDEX_READ_SIZE, &iReceived))
		{
			//Closed with no answer: the token isn't its token.
			eAsked = IA_NotIDE;
			break;
		}
		szText.Append(acRead, (size)iReceived);
		if (!bHeader && (szText.Length() >= INDEX_ANSWER_HEADER_LENGTH))
		{
			if (!ReadIndexAnswerHeader(szText.Text(), &sHeader) || (sHeader.uiLength > INDEX_ANSWER_LIMIT))
			{
				eAsked = IA_NotIDE;
				break;
			}
			bHeader = true;
		}
		if (bHeader && (szText.Length() >= INDEX_ANSWER_HEADER_LENGTH + (size)sHeader.uiLength))
		{
			*pbError = sHeader.bError;
			pszAnswer->Append(szText.Text(INDEX_ANSWER_HEADER_LENGTH), sHeader.uiLength);
			eAsked = IA_Answered;
		}
	}
	szText.Kill();
	cSocket.Kill();
	return eAsked;
}

