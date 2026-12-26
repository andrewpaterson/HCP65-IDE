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
#ifndef __INDEX_LISTENER_H__
#define __INDEX_LISTENER_H__
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/ListenSocket.h"
#include "BaseLib/Socket.h"
#include "IndexMessage.h"


//How long hcp65mcp has to send its request, and to take its answer, before it is dropped (milliseconds).
#define INDEX_TRANSFER_TIMEOUT	2000

//The most of an answer given to the system at once.  Windows can take whatever one send is given, 64 MB too, with nobody
//reading it: in pieces, it stops when it has no more room.
#define INDEX_SEND_SIZE	(64 KB)

//More than this many at once wait to be connected.
#define INDEX_MAX_CONNECTIONS	8


enum EIndexConnectionState
{
	ICS_Reading,	//Its request is arriving.
	ICS_Waiting,	//Its request is here and hasn't been answered.
	ICS_Sending,	//Its answer is being sent.
	ICS_Done,		//Finished with or dropped.
};


//One call of a tool, from being connected to its answer being sent.  Nothing in it waits.
class CIndexConnection
{
protected:
	CSocket					mcSocket;
	EIndexConnectionState	meState;
	CChars					mszText;		//What has arrived, or what is being sent.
	size					muiSent;
	SIndexRequestHeader		msHeader;
	bool					mbHeader;		//msHeader has been read.
	CIndexRequest			mcRequest;
	int64					miSince;		//When it came to be in its state.

public:
	void					Init(void);
	void					Kill(void);

	CSocket*				GetSocket(void);
	void					Start(int64 iNow);
	void					Poll(const char* szToken, int64 iNow);
	void					Answer(bool bError, const char* szText, size uiLength, int64 iNow);

	CIndexRequest*			GetRequest(void);
	EIndexConnectionState	GetState(void) const;
	int64					GetWaited(int64 iNow) const;

protected:
	void					SetState(EIndexConnectionState eState, int64 iNow);
	void					PollReading(const char* szToken, int64 iNow);
	void					PollWaiting(void);
	void					PollSending(int64 iNow);
	void					ReadRequest(int64 iNow);
};


typedef CArrayTemplatePtr<CIndexConnection>	CArrayIndexConnectionPtr;


//The IDE's side of hcp65mcp's connection: a port of the loopback, taken by whoever has the token, that gives the calls
//that have come.  No call waits, so the thread that draws the window drives it: Poll from its tick, then an Answer for
//each connection that is waiting when there is one to give.
//
//A connection whose request doesn't begin with the token, is too long, or doesn't arrive in time is dropped with nothing
//said.  One from an hcp65mcp of another protocol is told which of the two is older.
class CIndexListener
{
protected:
	CListenSocket				mcSocket;
	bool						mbListening;
	int							miPort;
	CChars						mszToken;
	CArrayIndexConnectionPtr	mapcConnections;

public:
	void				Init(void);
	void				Kill(void);

	bool				Start(void);
	void				Stop(void);
	bool				IsListening(void) const;
	int					GetPort(void) const;
	const char*			GetToken(void) const;

	bool				Poll(int64 iNow);
	size				NumConnections(void) const;
	CIndexConnection*	GetConnection(size uiIndex);

protected:
	void				Accept(int64 iNow);
};


#endif // __INDEX_LISTENER_H__

