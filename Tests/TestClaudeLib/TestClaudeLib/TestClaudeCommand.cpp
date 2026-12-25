#include "ClaudeLib/ClaudeCommand.h"
#include "ClaudeLib/IndexRegistration.h"
#include "ClaudeLib/IndexTools.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The arguments with " | " between them.
//
//////////////////////////////////////////////////////////////////////////
void JoinTestArguments(CArrayChars* paszArguments, CChars* pszDest)
{
	size	i;

	for (i = 0; i < paszArguments->NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(" | ");
		}
		pszDest->Append(paszArguments->GetText(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The command line: the request straight after -p, the session carried
// on, and the options set.  Claude itself isn't run: each run costs money
// and what it says changes.
//
//////////////////////////////////////////////////////////////////////////
void TestClaudeCommandArguments(void)
{
	CClaudeCommand	cCommand;
	CArrayChars		aszArguments;
	CChars			sz;
	CChars			szServers;

	szServers.Init();
	cCommand.Init();

	aszArguments.Init();
	cCommand.GetArguments("Rename Add to Sum", &aszArguments);
	sz.Init();
	JoinTestArguments(&aszArguments, &sz);
	AssertString("-p | Rename Add to Sum | --output-format | stream-json | --verbose | --permission-mode | acceptEdits", sz.Text());
	sz.Kill();
	aszArguments.Kill();

	cCommand.SetSessionId("d844c748-d234");
	cCommand.SetPermissionMode("plan");
	cCommand.SetModel("sonnet");
	cCommand.SetAllowedTools("Bash(git diff:*),Read");
	aszArguments.Init();
	cCommand.GetArguments("-1 is wrong here", &aszArguments);
	sz.Init();
	JoinTestArguments(&aszArguments, &sz);
	AssertString("-p |  -1 is wrong here | --output-format | stream-json | --verbose | --permission-mode | plan | --model | sonnet | --resume | d844c748-d234 | --allowedTools | Bash(git diff:*),Read", sz.Text());
	sz.Kill();
	aszArguments.Kill();

	cCommand.Forget();
	AssertString("", cCommand.GetSessionId());
	aszArguments.Init();
	cCommand.GetArguments("Again", &aszArguments);
	AssertSize(MAX_SIZE, aszArguments.GetIndex("--resume"));
	AssertSize(MAX_SIZE, aszArguments.GetIndex("--add-dir"));
	aszArguments.Kill();

	//The folders Claude may work in as well as the one it is run in follow one --add-dir, each added once.
	cCommand.AddDirectory("/home/me/Libraries");
	cCommand.AddDirectory("/home/me/Other Code");
	cCommand.AddDirectory("/home/me/Libraries");
	AssertSize(2, cCommand.GetDirectories()->NumElements());
	aszArguments.Init();
	cCommand.GetArguments("Again", &aszArguments);
	sz.Init();
	JoinTestArguments(&aszArguments, &sz);
	AssertString("-p | Again | --output-format | stream-json | --verbose | --permission-mode | plan | --model | sonnet | --allowedTools | Bash(git diff:*),Read | --add-dir | /home/me/Libraries | /home/me/Other Code", sz.Text());
	sz.Kill();
	aszArguments.Kill();

	cCommand.ClearDirectories();
	aszArguments.Init();
	cCommand.GetArguments("Again", &aszArguments);
	AssertSize(MAX_SIZE, aszArguments.GetIndex("--add-dir"));
	AssertSize(MAX_SIZE, aszArguments.GetIndex("--mcp-config"));
	aszArguments.Kill();

	//A server of the caller's, and its tools allowed: the server's configuration is one argument, another option after it.
	GetIndexServerConfiguration("/home/me/My IDE/hcp65mcp", &szServers);
	cCommand.SetServers(szServers.Text());
	cCommand.SetAllowedTools(INDEX_SERVER_RULE);
	aszArguments.Init();
	cCommand.GetArguments("Again", &aszArguments);
	sz.Init();
	JoinTestArguments(&aszArguments, &sz);
	AssertString("-p | Again | --output-format | stream-json | --verbose | --permission-mode | plan | --model | sonnet | --mcp-config | "
				 "{\"mcpServers\":{\"hcp65\":{\"type\":\"stdio\",\"command\":\"/home/me/My IDE/hcp65mcp\",\"args\":[],\"alwaysLoad\":true}}} | --allowedTools | mcp__hcp65", sz.Text());
	sz.Kill();
	aszArguments.Kill();
	szServers.Kill();

	AssertFalse(cCommand.IsRunning());
	AssertFalse(cCommand.Succeeded());
	cCommand.Kill();

	AssertString("claude", GetClaudeExecutable());
}


//////////////////////////////////////////////////////////////////////////
//
// The commands that register the server for the user: Claude Code isn't
// run, as it would change the user's own registration.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexRegistrationArguments(void)
{
	CIndexRegistration	cRegistration;
	CArrayChars			aszArguments;
	CChars				sz;

	cRegistration.Init();
	AssertFalse(cRegistration.IsRunning());
	AssertFalse(cRegistration.Poll());
	AssertFalse(cRegistration.Succeeded());

	aszArguments.Init();
	cRegistration.GetArguments(false, &aszArguments);
	sz.Init();
	JoinTestArguments(&aszArguments, &sz);
	AssertString("mcp | remove | --scope | user | hcp65", sz.Text());
	sz.Kill();
	aszArguments.Kill();

	aszArguments.Init();
	cRegistration.GetArguments(true, &aszArguments);
	aszArguments.Remove(aszArguments.NumElements() - 1);
	sz.Init();
	JoinTestArguments(&aszArguments, &sz);
	AssertString("mcp | add-json | --scope | user | hcp65", sz.Text());
	sz.Kill();
	aszArguments.Kill();
	cRegistration.Kill();

	//A Windows path's backslashes are escaped.
	sz.Init();
	GetIndexServerEntry("C:\\IDE\\hcp65mcp.exe", &sz);
	AssertString("{\"type\":\"stdio\",\"command\":\"C:\\\\IDE\\\\hcp65mcp.exe\",\"args\":[],\"alwaysLoad\":true}", sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClaudeCommand(void)
{
	BeginTests();

	TestClaudeCommandArguments();
	TestIndexRegistrationArguments();

	TestStatistics();
}

