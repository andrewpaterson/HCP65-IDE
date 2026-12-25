#include <stdlib.h>
#include "BaseLib/ConnectSocket.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/ThreadRole.h"
#include "BaseLib/Timer.h"
#include "ClaudeLib/IndexClient.h"
#include "ClaudeLib/IndexListener.h"
#include "ClaudeLib/IndexTools.h"
#include "TestLib/Assert.h"


THREAD_NAME(TestIDE);


#define INDEX_TEST_FOLDER	"Output" _FS_ "Index"
#define INDEX_TEST_WAIT		5000	//Milliseconds for something that is coming.


//////////////////////////////////////////////////////////////////////////
//
// Sets the variable szName, or with NULL unsets it.
//
//////////////////////////////////////////////////////////////////////////
static void SetTestVariable(const char* szName, const char* szValue)
{
#ifdef _WIN32
	_putenv_s(szName, (szValue == NULL) ? "" : szValue);
#else
	if (szValue == NULL)
	{
		unsetenv(szName);
	}
	else
	{
		setenv(szName, szValue, 1);
	}
#endif // _WIN32
}


//////////////////////////////////////////////////////////////////////////
//
// What a stand-in for the IDE does with each call.
//
//////////////////////////////////////////////////////////////////////////
enum ETestIDE
{
	TI_Answers,		//With the tool, the folder and what the tool was given.
	TI_Silent,		//Never.
	TI_Drops,		//Closes the connection, as a listener does that was given another's token.
	TI_NotAnIDE,	//Answers as some other program would.
};


//////////////////////////////////////////////////////////////////////////
//
// A stand-in for the IDE: a listener driven by a thread, as the IDE's tick
// drives its, and its file.
//
//////////////////////////////////////////////////////////////////////////
class CTestIDE
{
public:
	CIndexListener	mcListener;
	THREAD_ROLE(TestIDE);
	CNativeThread	mcThread;
	ETestIDE		meDoes;
	CChars			mszFile;
	volatile bool	mbStop;

	void	Init(const char* szName, const char* szWorkspace, const char* szRoot, ETestIDE eDoes);
	void	Kill(void);
	void	Run(void);

protected:
	void	Answer(CIndexConnection* pcConnection);
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void RunTestIDE(void* pvIDE)
{
	((CTestIDE*)pvIDE)->Run();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIDE::Init(const char* szName, const char* szWorkspace, const char* szRoot, ETestIDE eDoes)
{
	CFileUtil			cFileUtil;
	CIndexServerFile	cFile;

	meDoes = eDoes;
	mbStop = false;
	mcListener.Init();
	AssertTrue(mcListener.Start());

	mszFile.Init(INDEX_TEST_FOLDER);
	cFileUtil.AppendToPath(&mszFile, szName);
	cFile.Init();
	cFile.miPort = mcListener.GetPort();
	cFile.mszToken.Set((eDoes == TI_Drops) ? "00000000000000000000000000000000" : mcListener.GetToken());
	cFile.mszWorkspace.Set(szWorkspace);
	cFile.maszRoots.Add(szRoot);
	AssertTrue(cFile.Write(mszFile.Text()));
	cFile.Kill();
	ThreadSleep(2);		//The next one is written later.

	mcThread.Init();
	AssertTrue(mcThread.Start(RunTestIDE, this));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIDE::Kill(void)
{
	mbStop = true;
	mcThread.Join();
	mcThread.Kill();
	mcListener.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIDE::Run(void)
{
	size	i;

	while (!mbStop)
	{
		mcListener.Poll(GetDebugTickCount());
		for (i = 0; i < mcListener.NumConnections(); i++)
		{
			if ((mcListener.GetConnection(i)->GetState() == ICS_Waiting) && (meDoes != TI_Silent))
			{
				Answer(mcListener.GetConnection(i));
			}
		}
		ThreadSleep(1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CTestIDE::Answer(CIndexConnection* pcConnection)
{
	CIndexRequest*	pcRequest;
	CChars			sz;
	size			i;
	int				iSent;

	if (meDoes == TI_NotAnIDE)
	{
		pcConnection->GetSocket()->SendNow("HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n", 47, &iSent);
		return;
	}
	pcRequest = pcConnection->GetRequest();
	sz.Init(pcRequest->mszTool.Text());
	sz.Append(" in ")->Append(pcRequest->mszFolder);
	for (i = 0; i < pcRequest->mcArguments.NumElements(); i++)
	{
		sz.Append(", ")->Append(pcRequest->mcArguments.GetName(i))->Append("=")->Append(pcRequest->mcArguments.GetValue(i));
	}
	pcConnection->Answer(pcRequest->mcArguments.GetBool("fail"), sz.Text(), sz.Length(), GetDebugTickCount());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A request and an answer read back as they were written, whatever is in
// them, and refused when they aren't whole.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexMessages(void)
{
	CIndexRequest		cRequest;
	CIndexRequest		cRead;
	SIndexRequestHeader	sRequest;
	SIndexAnswerHeader	sAnswer;
	CChars				sz;
	CChars				szToken;
	CChars				szOther;
	size				i;

	szToken.Init();
	szOther.Init();
	AssertTrue(MakeIndexToken(&szToken));
	AssertTrue(MakeIndexToken(&szOther));
	AssertSize(INDEX_TOKEN_LENGTH, szToken.Length());
	AssertTrue(IsSameIndexToken(szToken.Text(), szToken.Text()));
	AssertFalse(IsSameIndexToken(szToken.Text(), szOther.Text()));
	AssertFalse(IsSameIndexToken(szToken.Text(), ""));
	AssertFalse(IsSameIndexToken("", ""));

	cRequest.Init();
	cRequest.mszTool.Set("find_usages");
	cRequest.mszFolder.Set("/home/me/Some folder");
	cRequest.mcArguments.Add("symbol", "CShape::Init(int, const char*)");
	cRequest.mcArguments.Add("at", "");
	cRequest.mcArguments.Add("folder", "line one\nline: two");
	sz.Init();
	cRequest.Write(&sz, szToken.Text());
	AssertTrue(ReadIndexRequestHeader(sz.Text(), &sRequest));
	AssertString(szToken.Text(), sRequest.szToken);
	AssertInt(INDEX_PROTOCOL, (int)sRequest.uiProtocol);
	AssertSize(sz.Length() - INDEX_REQUEST_HEADER_LENGTH, sRequest.uiLength);

	cRead.Init();
	AssertTrue(cRead.Read(sz.Text(INDEX_REQUEST_HEADER_LENGTH), sRequest.uiLength));
	AssertString("find_usages", cRead.mszTool.Text());
	AssertString("/home/me/Some folder", cRead.mszFolder.Text());
	AssertSize(3, cRead.mcArguments.NumElements());
	AssertString("CShape::Init(int, const char*)", cRead.mcArguments.Get("symbol"));
	AssertString("at", cRead.mcArguments.GetName(1));
	AssertString("", cRead.mcArguments.GetValue(1));
	AssertString("line one\nline: two", cRead.mcArguments.Get("folder"));
	cRead.Kill();

	//Cut anywhere, it is refused or has fewer of its arguments, and nothing past its end is read.
	for (i = 0; i < sRequest.uiLength; i++)
	{
		cRead.Init();
		AssertFalse(cRead.Read(sz.Text(INDEX_REQUEST_HEADER_LENGTH), i) && (cRead.mcArguments.NumElements() == 3));
		cRead.Kill();
	}
	cRead.Init();
	AssertFalse(cRead.Read("ffffffff:abc", 12));
	AssertFalse(cRead.Read("0000000g:abc", 12));
	AssertFalse(cRead.Read("00000003;abc", 12));
	cRead.Kill();
	sz.SetChar(0, 'h');
	AssertFalse(ReadIndexRequestHeader(sz.Text(), &sRequest));
	sz.Kill();
	cRequest.Kill();

	sz.Init();
	WriteIndexAnswer(&sz, true, "Not there", 9);
	AssertTrue(ReadIndexAnswerHeader(sz.Text(), &sAnswer));
	AssertTrue(sAnswer.bError);
	AssertInt(INDEX_PROTOCOL, (int)sAnswer.uiProtocol);
	AssertInt(9, (int)sAnswer.uiLength);
	AssertString("Not there", sz.Text(INDEX_ANSWER_HEADER_LENGTH));
	sz.Kill();
	AssertFalse(ReadIndexAnswerHeader("HTTP/1.1 400 Bad Request\r\nCon", &sAnswer));

	szOther.Kill();
	szToken.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An IDE's file read back, and which folders it is for: those in its code
// and those its code is in, but not one whose name only starts the same.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexServerFile(void)
{
	CFileUtil			cFileUtil;
	CIndexServerFile	cFile;
	CIndexServerFile	cRead;
	char				szName[] = INDEX_TEST_FOLDER _FS_ "One.json";

	cFileUtil.RemoveDir(INDEX_TEST_FOLDER);
	AssertTrue(cFileUtil.TouchDir(INDEX_TEST_FOLDER));
	cFile.Init();
	cFile.miPort = 40123;
	cFile.mszToken.Set("0123456789abcdef0123456789abcdef");
	cFile.mszWorkspace.Set("My \"work\"");
	cFile.maszRoots.Add(_FS_ "home" _FS_ "me" _FS_ "Code" _FS_ "HCP65");
	cFile.maszRoots.Add(_FS_ "home" _FS_ "me" _FS_ "Code" _FS_ "LogiCim" _FS_);
	AssertTrue(cFile.Write(szName));

	cRead.Init();
	AssertTrue(cRead.Read(szName));
	AssertInt(40123, cRead.miPort);
	AssertString("0123456789abcdef0123456789abcdef", cRead.mszToken.Text());
	AssertString("My \"work\"", cRead.mszWorkspace.Text());
	AssertSize(2, cRead.maszRoots.NumElements());
	AssertLong(cFile.miUsed, cRead.miUsed);

	AssertTrue(cRead.IsFor(_FS_ "home" _FS_ "me" _FS_ "Code" _FS_ "HCP65"));
	AssertTrue(cRead.IsFor(_FS_ "home" _FS_ "me" _FS_ "Code" _FS_ "HCP65" _FS_ "Tests"));
	AssertTrue(cRead.IsFor(_FS_ "home" _FS_ "me" _FS_ "Code"));
	AssertTrue(cRead.IsFor(_FS_ "home" _FS_ "me" _FS_ "Code" _FS_ "LogiCim"));
	AssertTrue(cRead.IsFor(_FS_));
	AssertFalse(cRead.IsFor(_FS_ "home" _FS_ "me" _FS_ "Code" _FS_ "HCP65-IDE"));
	AssertFalse(cRead.IsFor(_FS_ "home" _FS_ "me" _FS_ "Co"));
	AssertFalse(cRead.IsFor(_FS_ "home" _FS_ "you"));

	AssertTrue(cRead.IsUnchanged());
	cFile.miPort = 40124;
	AssertTrue(cFile.Write(szName));
	AssertFalse(cRead.IsUnchanged());
	cRead.Kill();

	//Files that aren't one.
	AssertTrue(cFileUtil.WritePrivate(szName, "{\"port\": 1}", 11));
	cRead.Init();
	AssertFalse(cRead.Read(szName));
	AssertTrue(cFileUtil.WritePrivate(szName, "nonsense", 8));
	AssertFalse(cRead.Read(szName));
	AssertFalse(cRead.Read(INDEX_TEST_FOLDER _FS_ "NoFile.json"));
	cRead.Kill();
	cFile.Kill();
	cFileUtil.RemoveDir(INDEX_TEST_FOLDER);
}


//////////////////////////////////////////////////////////////////////////
//
// Calls the tool szTool through a client in szFolder and checks what it
// gives back.
//
//////////////////////////////////////////////////////////////////////////
static void AssertIndexCall(const char* szFolder, const char* szSymbol, bool bFail, bool bExpected, const char* szExpected)
{
	CIndexClient	cClient;
	CMCPArguments	cArguments;
	CChars			szAnswer;

	cClient.Init(szFolder, 300);
	cArguments.Init();
	cArguments.Add("symbol", szSymbol);
	if (bFail)
	{
		cArguments.Add("fail", "true");
	}
	szAnswer.Init();
	AssertBool(bExpected, cClient.CallTool(&GetIndexTools()[IT_FindUsages], &cArguments, &szAnswer));
	AssertString(szExpected, szAnswer.Text());
	szAnswer.Kill();
	cArguments.Kill();
	cClient.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Which IDE hcp65mcp asks: none, one, the one used last of two, one that
// has died, another program with a dead one's port, one that doesn't
// answer, and the one HCP65_IDE_INDEX names.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexClient(void)
{
	CFileUtil	cFileUtil;
	CTestIDE	cFirst;
	CTestIDE	cSecond;
	CTestIDE	cOther;
	SLogConfig	sConfig;
	CChars		szLong;

	//A connection refused is logged; here it is expected.
	sConfig = gcLogger.SetSilent();
	SetTestVariable(INDEX_FILE_VARIABLE, NULL);
	SetTestVariable(INDEX_FOLDER_VARIABLE, INDEX_TEST_FOLDER);
	cFileUtil.RemoveDir(INDEX_TEST_FOLDER);
	AssertIndexCall("/code/HCP65", "CShape", false, false, "No IDE is running with its index served, so there is no index to ask. Search the text instead, or index the solution with hcp65index (-usages, -classes).");
	AssertTrue(cFileUtil.TouchDir(INDEX_TEST_FOLDER));
	AssertIndexCall("/code/HCP65", "CShape", false, false, "No IDE is running with its index served, so there is no index to ask. Search the text instead, or index the solution with hcp65index (-usages, -classes).");

	cFirst.Init("1.json", "First", "/code/HCP65", TI_Answers);
	AssertIndexCall("/code/HCP65/Tests", "CShape", false, true, "find_usages in /code/HCP65/Tests, symbol=CShape");
	AssertIndexCall("/code", "CShape", true, false, "find_usages in /code, symbol=CShape, fail=true");
	AssertIndexCall("/elsewhere", "CShape", false, false, "No IDE has the code of /elsewhere open, only: First. Search the text instead, or index the solution with hcp65index (-usages, -classes).");

	szLong.Init('x', INDEX_REQUEST_LIMIT);
	AssertIndexCall("/code", szLong.Text(), false, false, "What was asked for is too long.");
	szLong.Kill();

	//The one written last is asked, and once it dies the other, its file deleted.
	cSecond.Init("2.json", "Second", "/code/HCP65", TI_Silent);
	AssertIndexCall("/code", "CShape", false, false, "The IDE (Second) is open but didn't answer in 0 seconds: it is busy, or has a dialog open. Ask again later. Search the text instead, or index the solution with hcp65index (-usages, -classes).");
	cSecond.Kill();
	AssertTrue(cFileUtil.Exists(INDEX_TEST_FOLDER _FS_ "2.json"));
	AssertIndexCall("/code", "CShape", false, true, "find_usages in /code, symbol=CShape");
	AssertFalse(cFileUtil.Exists(INDEX_TEST_FOLDER _FS_ "2.json"));
	AssertTrue(cFileUtil.Exists(INDEX_TEST_FOLDER _FS_ "1.json"));

	//Another program has a dead one's port: it is passed over, and its file left.
	cOther.Init("3.json", "Third", "/code/HCP65", TI_Drops);
	AssertIndexCall("/code", "CShape", false, true, "find_usages in /code, symbol=CShape");
	cOther.Kill();
	cOther.Init("3.json", "Third", "/code/HCP65", TI_NotAnIDE);
	AssertIndexCall("/code", "CShape", false, true, "find_usages in /code, symbol=CShape");
	AssertTrue(cFileUtil.Exists(INDEX_TEST_FOLDER _FS_ "3.json"));

	//The one named is asked whatever it has open, and no other in its place.
	SetTestVariable(INDEX_FILE_VARIABLE, INDEX_TEST_FOLDER _FS_ "1.json");
	AssertIndexCall("/elsewhere", "CShape", false, true, "find_usages in /elsewhere, symbol=CShape");
	SetTestVariable(INDEX_FILE_VARIABLE, INDEX_TEST_FOLDER _FS_ "3.json");
	AssertIndexCall("/code", "CShape", false, false, "The IDE this session was started from isn't serving its index: it has closed, has nothing open, or has it turned off in Settings. Search the text instead, or index the solution with hcp65index (-usages, -classes).");
	SetTestVariable(INDEX_FILE_VARIABLE, INDEX_TEST_FOLDER _FS_ "4.json");
	AssertIndexCall("/code", "CShape", false, false, "The IDE this session was started from isn't serving its index: it has closed, has nothing open, or has it turned off in Settings. Search the text instead, or index the solution with hcp65index (-usages, -classes).");

	SetTestVariable(INDEX_FILE_VARIABLE, NULL);
	SetTestVariable(INDEX_FOLDER_VARIABLE, NULL);
	cOther.Kill();
	cFirst.Kill();
	cFileUtil.RemoveDir(INDEX_TEST_FOLDER);
	gcLogger.SetConfig(&sConfig);
}


//////////////////////////////////////////////////////////////////////////
//
// Polls the listener as if at iNow until it has uiExpected connections, or
// has had long enough to.
//
//////////////////////////////////////////////////////////////////////////
static void AssertIndexConnections(CIndexListener* pcListener, size uiExpected, int64 iNow)
{
	int64	iUntil;

	iUntil = GetDebugTickCount() + INDEX_TEST_WAIT;
	pcListener->Poll(iNow);
	while ((pcListener->NumConnections() != uiExpected) && (GetDebugTickCount() < iUntil))
	{
		ThreadSleep(1);
		pcListener->Poll(iNow);
	}
	AssertSize(uiExpected, pcListener->NumConnections());
}


//////////////////////////////////////////////////////////////////////////
//
// Polls the listener as if at iNow until its first connection has come to
// be in a state, or has had long enough to.
//
//////////////////////////////////////////////////////////////////////////
static void AssertIndexState(CIndexListener* pcListener, EIndexConnectionState eExpected, int64 iNow)
{
	int64	iUntil;

	iUntil = GetDebugTickCount() + INDEX_TEST_WAIT;
	while ((pcListener->NumConnections() > 0) && (pcListener->GetConnection(0)->GetState() != eExpected) && (GetDebugTickCount() < iUntil))
	{
		ThreadSleep(1);
		pcListener->Poll(iNow);
	}
	AssertSize(1, pcListener->NumConnections());
	if (pcListener->NumConnections() == 1)
	{
		AssertInt(eExpected, pcListener->GetConnection(0)->GetState());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Connects and sends uiLength characters of szText.
//
//////////////////////////////////////////////////////////////////////////
static void ConnectToIndex(CConnectSocket* pcSocket, CIndexListener* pcListener, const char* szText, size uiLength)
{
	pcSocket->Init("127.0.0.1", pcListener->GetPort());
	AssertTrue(pcSocket->Connect());
	if (uiLength > 0)
	{
		AssertTrue(pcSocket->SendAll((void*)szText, (int)uiLength));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's side drops who doesn't have the token, asks for too much or
// takes too long, says who is older when the protocols differ, and takes a
// request that comes in pieces.  The time is given to it, so nothing here
// waits for a timeout.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexListener(void)
{
	CIndexListener	cListener;
	CConnectSocket	cSocket;
	CIndexRequest	cRequest;
	CChars			sz;
	CChars			szWrong;
	char			acAnswer[256];
	char*			szHuge;
	size			uiHuge;
	int				iReceived;
	size			i;

	cListener.Init();
	AssertFalse(cListener.IsListening());
	AssertFalse(cListener.Poll(0));
	AssertTrue(cListener.Start());
	AssertTrue(cListener.IsListening());
	AssertFalse(cListener.Poll(0));

	cRequest.Init();
	cRequest.mszTool.Set("find_pages");
	sz.Init();
	cRequest.Write(&sz, cListener.GetToken());

	//The wrong token, and something else entirely.
	szWrong.Init(sz);
	szWrong.SetChar(9, (szWrong.GetChar(9) == '0') ? '1' : '0');
	ConnectToIndex(&cSocket, &cListener, szWrong.Text(), szWrong.Length());
	AssertInt(SOCKET_WAIT_TIMEOUT, cSocket.WaitForData(0));
	do
	{
		cListener.Poll(0);
	}
	while (cSocket.WaitForData(1) == SOCKET_WAIT_TIMEOUT);
	AssertFalse(cSocket.ReceiveNow(acAnswer, sizeof(acAnswer), &iReceived));
	AssertSize(0, cListener.NumConnections());
	cSocket.Kill();
	szWrong.Kill();

	//Too long, though it has the token.
	szWrong.Init(sz);
	szWrong.Overwrite(INDEX_REQUEST_HEADER_LENGTH - 9, "00010001");
	ConnectToIndex(&cSocket, &cListener, szWrong.Text(), INDEX_REQUEST_HEADER_LENGTH);
	do
	{
		cListener.Poll(0);
	}
	while (cSocket.WaitForData(1) == SOCKET_WAIT_TIMEOUT);
	AssertFalse(cSocket.ReceiveNow(acAnswer, sizeof(acAnswer), &iReceived));
	cSocket.Kill();
	szWrong.Kill();

	//One that sends some and stops: dropped only once its time is up.
	ConnectToIndex(&cSocket, &cListener, sz.Text(), 20);
	AssertIndexConnections(&cListener, 1, 1000);
	AssertTrue(cListener.Poll(1000 + INDEX_TRANSFER_TIMEOUT));
	AssertFalse(cListener.Poll(1001 + INDEX_TRANSFER_TIMEOUT));
	AssertSize(0, cListener.NumConnections());
	cSocket.Kill();

	//Another protocol.
	szWrong.Init(sz);
	szWrong.Overwrite(INDEX_REQUEST_HEADER_LENGTH - 18, "00000000");
	ConnectToIndex(&cSocket, &cListener, szWrong.Text(), szWrong.Length());
	do
	{
		cListener.Poll(0);
	}
	while (cSocket.WaitForData(1) == SOCKET_WAIT_TIMEOUT);
	i = (size)cSocket.Receive(acAnswer, sizeof(acAnswer) - 1);
	acAnswer[i] = '\0';
	AssertString("The hcp65mcp that asked is an older build than the IDE that is open: build hcp65mcp again.", &acAnswer[INDEX_ANSWER_HEADER_LENGTH]);
	cSocket.Kill();
	szWrong.Overwrite(INDEX_REQUEST_HEADER_LENGTH - 18, "00000fff");
	ConnectToIndex(&cSocket, &cListener, szWrong.Text(), szWrong.Length());
	do
	{
		cListener.Poll(0);
	}
	while (cSocket.WaitForData(1) == SOCKET_WAIT_TIMEOUT);
	i = (size)cSocket.Receive(acAnswer, sizeof(acAnswer) - 1);
	acAnswer[i] = '\0';
	AssertString("The IDE that is open is an older build than the hcp65mcp that asked: build the IDE again and restart it.", &acAnswer[INDEX_ANSWER_HEADER_LENGTH]);
	cSocket.Kill();
	szWrong.Kill();
	AssertIndexConnections(&cListener, 0, 0);

	//A byte at a time; it waits for as long as its answer takes, but not once it has gone.
	ConnectToIndex(&cSocket, &cListener, "", 0);
	for (i = 0; i < sz.Length(); i++)
	{
		AssertTrue(cSocket.SendAll(sz.Text(i), 1));
		cListener.Poll(5000);
	}
	AssertIndexConnections(&cListener, 1, 5000);
	AssertIndexState(&cListener, ICS_Waiting, 5000);
	AssertTrue(cListener.Poll(900000));
	AssertString("find_pages", cListener.GetConnection(0)->GetRequest()->mszTool.Text());
	AssertLong(100, cListener.GetConnection(0)->GetWaited(5100));
	cSocket.Kill();
	AssertIndexConnections(&cListener, 0, 900000);

	//An answer that isn't read is given up on.
	ConnectToIndex(&cSocket, &cListener, sz.Text(), sz.Length());
	AssertIndexConnections(&cListener, 1, 0);
	AssertIndexState(&cListener, ICS_Waiting, 0);
	uiHuge = 64 MB;
	szHuge = (char*)calloc(uiHuge, 1);
	cListener.GetConnection(0)->Answer(false, szHuge, uiHuge, 0);
	free(szHuge);
	AssertInt(ICS_Sending, cListener.GetConnection(0)->GetState());
	AssertTrue(cListener.Poll(INDEX_TRANSFER_TIMEOUT));
	AssertFalse(cListener.Poll(INDEX_TRANSFER_TIMEOUT + 1));
	cSocket.Kill();

	//Stopped with one connected, and started again with another token.
	ConnectToIndex(&cSocket, &cListener, sz.Text(), 20);
	AssertIndexConnections(&cListener, 1, 0);
	cListener.Stop();
	AssertSize(0, cListener.NumConnections());
	AssertInt(0, cListener.GetPort());
	cSocket.Kill();
	AssertTrue(cListener.Start());
	AssertFalse(IsSameIndexToken(cListener.GetToken(), sz.Text(9)));

	sz.Kill();
	cRequest.Kill();
	cListener.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexServer(void)
{
	BeginTests();
	AssertTrue(SocketsInit());

	TestIndexMessages();
	TestIndexServerFile();
	TestIndexListener();
	TestIndexClient();

	SocketsKill();
	TestStatistics();
}

