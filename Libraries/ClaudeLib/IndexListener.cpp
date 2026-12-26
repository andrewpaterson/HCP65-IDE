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
#include "BaseLib/PointerFunctions.h"
#include "IndexListener.h"


#define INDEX_READ_SIZE	4096


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::Init(void)
{
	mcSocket.Init(0);
	meState = ICS_Done;
	mszText.Init();
	muiSent = 0;
	mbHeader = false;
	memset(&msHeader, 0, sizeof(msHeader));
	mcRequest.Init();
	miSince = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::Kill(void)
{
	mcRequest.Kill();
	mszText.Kill();
	mcSocket.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its socket has been connected.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::Start(int64 iNow)
{
	mcSocket.SetNoDelay(true);
	SetState(ICS_Reading, iNow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::SetState(EIndexConnectionState eState, int64 iNow)
{
	meState = eState;
	miSince = iNow;
	if (eState == ICS_Done)
	{
		mcSocket.Close();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Moves it on as far as it can go without waiting.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::Poll(const char* szToken, int64 iNow)
{
	if (meState == ICS_Reading)
	{
		PollReading(szToken, iNow);
	}
	else if (meState == ICS_Waiting)
	{
		PollWaiting();
	}
	if (meState == ICS_Sending)
	{
		PollSending(iNow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Takes what has arrived of the request, and no more than its header says
// there is.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::PollReading(const char* szToken, int64 iNow)
{
	char	acRead[INDEX_READ_SIZE];
	size	uiWanted;
	int		iReceived;
	bool	bConnected;

	do
	{
		uiWanted = INDEX_REQUEST_HEADER_LENGTH + (mbHeader ? msHeader.uiLength : 0) - mszText.Length();
		if (uiWanted > INDEX_READ_SIZE)
		{
			uiWanted = INDEX_READ_SIZE;
		}
		bConnected = mcSocket.ReceiveNow(acRead, (int)uiWanted, &iReceived);
		mszText.Append(acRead, (size)iReceived);
		if (!mbHeader && (mszText.Length() == INDEX_REQUEST_HEADER_LENGTH))
		{
			if (!ReadIndexRequestHeader(mszText.Text(), &msHeader) || !IsSameIndexToken(msHeader.szToken, szToken) || (msHeader.uiLength > INDEX_REQUEST_LIMIT))
			{
				SetState(ICS_Done, iNow);
				return;
			}
			mbHeader = true;
		}
		if (mbHeader && (mszText.Length() == INDEX_REQUEST_HEADER_LENGTH + (size)msHeader.uiLength))
		{
			ReadRequest(iNow);
			return;
		}
	}
	while (bConnected && (iReceived > 0));

	if (!bConnected || (GetWaited(iNow) > INDEX_TRANSFER_TIMEOUT))
	{
		SetState(ICS_Done, iNow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The request is all here.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::ReadRequest(int64 iNow)
{
	const char*	szProblem;

	SetState(ICS_Waiting, iNow);
	szProblem = NULL;
	if (msHeader.uiProtocol != INDEX_PROTOCOL)
	{
		szProblem = (msHeader.uiProtocol < INDEX_PROTOCOL) ? "The hcp65mcp that asked is an older build than the IDE that is open: build hcp65mcp again." : "The IDE that is open is an older build than the hcp65mcp that asked: build the IDE again and restart it.";
	}
	else if (!mcRequest.Read(mszText.Text(INDEX_REQUEST_HEADER_LENGTH), msHeader.uiLength))
	{
		szProblem = "The IDE couldn't read the request hcp65mcp sent.";
	}
	if (szProblem != NULL)
	{
		Answer(true, szProblem, StrLen(szProblem), iNow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One that has gone away needs no answer.  Nothing more is to come, so
// one that sends more isn't hcp65mcp.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::PollWaiting(void)
{
	char	cRead;
	int		iReceived;

	if (!mcSocket.ReceiveNow(&cRead, 1, &iReceived) || (iReceived > 0))
	{
		SetState(ICS_Done, miSince);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Sends as much of the answer as there is room for, INDEX_SEND_SIZE at a
// time.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::PollSending(int64 iNow)
{
	size	uiSize;
	int		iSent;
	bool	bConnected;

	do
	{
		uiSize = mszText.Length() - muiSent;
		if (uiSize > INDEX_SEND_SIZE)
		{
			uiSize = INDEX_SEND_SIZE;
		}
		bConnected = mcSocket.SendNow(mszText.Text(muiSent), (int)uiSize, &iSent);
		muiSent += (size)iSent;
	}
	while (bConnected && (iSent > 0) && (muiSent < mszText.Length()));

	if (!bConnected || (muiSent == mszText.Length()) || (GetWaited(iNow) > INDEX_TRANSFER_TIMEOUT))
	{
		SetState(ICS_Done, iNow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The answer to the request it is waiting with, of which what there is
// room for is sent now and the rest by Poll.
//
//////////////////////////////////////////////////////////////////////////
void CIndexConnection::Answer(bool bError, const char* szText, size uiLength, int64 iNow)
{
	mszText.Clear();
	WriteIndexAnswer(&mszText, bError, szText, uiLength);
	muiSent = 0;
	SetState(ICS_Sending, iNow);
	PollSending(iNow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexListener::Init(void)
{
	mbListening = false;
	miPort = 0;
	mszToken.Init();
	mapcConnections.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexListener::Kill(void)
{
	Stop();
	mapcConnections.Kill();
	mszToken.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Listens on a port of the loopback the system chooses, with a token that
// can't be guessed.  Without one it doesn't listen.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexListener::Start(void)
{
	Stop();
	if (!MakeIndexToken(&mszToken))
	{
		return false;
	}
	mbListening = mcSocket.Init("127.0.0.1", 0);
	miPort = mbListening ? mcSocket.GetPort() : 0;
	if (!mbListening)
	{
		mcSocket.Kill();
	}
	return mbListening;
}


//////////////////////////////////////////////////////////////////////////
//
// Stops listening, and drops whatever is connected.
//
//////////////////////////////////////////////////////////////////////////
void CIndexListener::Stop(void)
{
	CIndexConnection*	pcConnection;
	size				i;

	for (i = 0; i < mapcConnections.NumElements(); i++)
	{
		pcConnection = mapcConnections.GetPtr(i);
		SafeKill(pcConnection);
	}
	mapcConnections.ReInit();
	if (mbListening)
	{
		mcSocket.Kill();
		mbListening = false;
		miPort = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Takes who has connected and moves each connection on.  True if there are
// any, and it should be called again soon.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexListener::Poll(int64 iNow)
{
	CIndexConnection*	pcConnection;
	size				i;

	if (!mbListening)
	{
		return false;
	}
	Accept(iNow);
	for (i = mapcConnections.NumElements(); i > 0; i--)
	{
		pcConnection = mapcConnections.GetPtr(i - 1);
		pcConnection->Poll(mszToken.Text(), iNow);
		if (pcConnection->GetState() == ICS_Done)
		{
			SafeKill(pcConnection);
			mapcConnections.RemoveAt(i - 1);
		}
	}
	return mapcConnections.NumElements() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexListener::Accept(int64 iNow)
{
	CIndexConnection*	pcConnection;

	while (mapcConnections.NumElements() < INDEX_MAX_CONNECTIONS)
	{
		pcConnection = NewMalloc<CIndexConnection>();
		pcConnection->Init();
		if (!mcSocket.Accept(pcConnection->GetSocket(), 0))
		{
			SafeKill(pcConnection);
			return;
		}
		pcConnection->Start(iNow);
		mapcConnections.Add(pcConnection);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CSocket* CIndexConnection::GetSocket(void) { return &mcSocket; }
CIndexRequest* CIndexConnection::GetRequest(void) { return &mcRequest; }
EIndexConnectionState CIndexConnection::GetState(void) const { return meState; }
int64 CIndexConnection::GetWaited(int64 iNow) const { return iNow - miSince; }
bool CIndexListener::IsListening(void) const { return mbListening; }
int CIndexListener::GetPort(void) const { return miPort; }
const char* CIndexListener::GetToken(void) const { return mszToken.Text(); }
size CIndexListener::NumConnections(void) const { return mapcConnections.NumElements(); }
CIndexConnection* CIndexListener::GetConnection(size uiIndex) { return mapcConnections.GetPtr(uiIndex); }

