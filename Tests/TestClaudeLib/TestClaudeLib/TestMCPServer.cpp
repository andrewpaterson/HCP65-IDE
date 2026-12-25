#include <string.h>
#include "BaseLib/StringHelper.h"
#include "ClaudeLib/IndexTools.h"
#include "ClaudeLib/MCPServer.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Tools that say what they were called with, but one, which fails.
//
//////////////////////////////////////////////////////////////////////////
class CTestMCPTools : public CMCPTools
{
public:
	int		miCalls;

	bool CallTool(const SMCPTool* psTool, CMCPArguments* pcArguments, CChars* pszAnswer) override
	{
		size	i;

		miCalls++;
		pszAnswer->Append(psTool->szName)->Append(':');
		for (i = 0; i < pcArguments->NumElements(); i++)
		{
			pszAnswer->Append(' ')->Append(pcArguments->GetName(i))->Append('=')->Append(pcArguments->GetValue(i));
		}
		return StringCompare(psTool->szName, "find_pages") != 0;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void InitTestMCPServer(CMCPServer* pcServer, CTestMCPTools* pcTools)
{
	pcTools->miCalls = 0;
	pcServer->Init("hcp65", "7", "Ask me.", GetIndexTools(), IT_NumTools, pcTools);
}


//////////////////////////////////////////////////////////////////////////
//
// What the server answers szLine with, "" for nothing.
//
//////////////////////////////////////////////////////////////////////////
static const char* AnswerTestLine(CMCPServer* pcServer, const char* szLine, CChars* pszAnswer)
{
	pszAnswer->Clear();
	if (!pcServer->Answer(szLine, strlen(szLine), pszAnswer))
	{
		AssertTrue(pszAnswer->Empty());
	}
	return pszAnswer->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// As Claude Code 2.1.358 starts: a request the server doesn't know, with a
// text for its id, then initialize and the notice that it is done.
//
//////////////////////////////////////////////////////////////////////////
void TestMCPServerStart(void)
{
	CMCPServer		cServer;
	CTestMCPTools	cTools;
	CChars			sz;

	InitTestMCPServer(&cServer, &cTools);
	sz.Init();
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":\"server-discover-probe-1\",\"error\":{\"code\":-32601,\"message\":\"Method not found\"}}",
				 AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"id\":\"server-discover-probe-1\",\"method\":\"server/discover\",\"params\":{\"_meta\":{\"io.modelcontextprotocol/protocolVersion\":\"2026-07-28\"}}}", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":0,\"result\":{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{\"tools\":{}},\"serverInfo\":{\"name\":\"hcp65\",\"version\":\"7\"},\"instructions\":\"Ask me.\"}}",
				 AnswerTestLine(&cServer, "{\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-11-25\",\"capabilities\":{\"roots\":{\"listChanged\":true}},\"clientInfo\":{\"name\":\"claude-code\"}},\"jsonrpc\":\"2.0\",\"id\":0}\r", &sz));
	AssertString("", AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":3,\"result\":{}}", AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"ping\"}", &sz));

	//An older version it knows is answered with itself; one it doesn't, or none, with the newest.
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2024-11-05\"}}", &sz), "\"protocolVersion\":\"2024-11-05\""));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2026-07-28\"}}", &sz), "\"protocolVersion\":\"2025-11-25\""));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\"}", &sz), "\"protocolVersion\":\"2025-11-25\""));
	sz.Kill();
	cServer.Kill();
	AssertInt(0, cTools.miCalls);
}


//////////////////////////////////////////////////////////////////////////
//
// What isn't a request it can answer: refused as JSON-RPC refuses it, or
// passed over where JSON-RPC answers nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMCPServerRefuses(void)
{
	CMCPServer		cServer;
	CTestMCPTools	cTools;
	CChars			sz;

	InitTestMCPServer(&cServer, &cTools);
	sz.Init();
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32700,\"message\":\"Not JSON\"}}", AnswerTestLine(&cServer, "Hello", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32700,\"message\":\"Not JSON\"}}", AnswerTestLine(&cServer, "{\"id\":1", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32600,\"message\":\"Not a request\"}}", AnswerTestLine(&cServer, "[]", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":4,\"error\":{\"code\":-32600,\"message\":\"Not a request\"}}", AnswerTestLine(&cServer, "{\"id\":4,\"method\":5}", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":5,\"error\":{\"code\":-32601,\"message\":\"Method not found\"}}", AnswerTestLine(&cServer, "{\"id\":5,\"method\":\"resources/list\"}", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":6,\"error\":{\"code\":-32602,\"message\":\"Unknown tool\"}}", AnswerTestLine(&cServer, "{\"id\":6,\"method\":\"tools/call\",\"params\":{\"name\":\"rename\"}}", &sz));
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":7,\"error\":{\"code\":-32602,\"message\":\"Unknown tool\"}}", AnswerTestLine(&cServer, "{\"id\":7,\"method\":\"tools/call\"}", &sz));
	AssertString("", AnswerTestLine(&cServer, "", &sz));
	AssertString("", AnswerTestLine(&cServer, " \r", &sz));
	AssertString("", AnswerTestLine(&cServer, "{\"id\":8,\"result\":{}}", &sz));
	AssertString("", AnswerTestLine(&cServer, "{\"method\":\"notifications/cancelled\",\"params\":{\"requestId\":1}}", &sz));
	sz.Kill();
	cServer.Kill();
	AssertInt(0, cTools.miCalls);
}


//////////////////////////////////////////////////////////////////////////
//
// The six tools as they are listed, read back: each with a description and
// its arguments' types.
//
//////////////////////////////////////////////////////////////////////////
void TestMCPServerToolsList(void)
{
	CMCPServer		cServer;
	CTestMCPTools	cTools;
	CJSONDocument	cDocument;
	CChars			sz;
	size			uiTools;
	size			uiTool;
	size			uiSchema;
	size			i;
	EIndexTool		eTool;

	InitTestMCPServer(&cServer, &cTools);
	sz.Init();
	AnswerTestLine(&cServer, "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/list\"}", &sz);
	cDocument.Init();
	AssertTrue(cDocument.Parse(sz.Text()));
	uiTools = cDocument.GetMember(cDocument.GetMember(cDocument.GetRoot(), "result"), "tools");
	AssertSize(IT_NumTools, cDocument.NumChildren(uiTools));
	for (i = 0; i < IT_NumTools; i++)
	{
		uiTool = cDocument.GetElement(uiTools, i);
		AssertTrue(FindIndexTool(cDocument.GetString(uiTool, "name"), &eTool));
		AssertInt((int)i, eTool);
		AssertTrue(strlen(cDocument.GetString(uiTool, "description")) > 20);
		AssertString("object", cDocument.GetString(cDocument.GetMember(uiTool, "inputSchema"), "type"));
		AssertTrue(cDocument.GetBool(cDocument.GetMember(uiTool, "annotations"), "readOnlyHint", false));
	}

	AssertString("find_symbol", cDocument.GetString(cDocument.GetElement(uiTools, 0), "name"));
	uiSchema = cDocument.GetMember(cDocument.GetElement(uiTools, 0), "inputSchema");
	AssertString("string", cDocument.GetString(cDocument.GetMember(cDocument.GetMember(uiSchema, "properties"), "pattern"), "type"));
	AssertString("pattern", cDocument.GetText(cDocument.GetElement(cDocument.GetMember(uiSchema, "required"), 0)));

	AssertString("find_callers", cDocument.GetString(cDocument.GetElement(uiTools, 5), "name"));
	uiSchema = cDocument.GetMember(cDocument.GetElement(uiTools, 5), "inputSchema");
	AssertSize(3, cDocument.NumChildren(cDocument.GetMember(uiSchema, "properties")));
	AssertString("boolean", cDocument.GetString(cDocument.GetMember(cDocument.GetMember(uiSchema, "properties"), "callees"), "type"));
	AssertSize(0, cDocument.NumChildren(cDocument.GetMember(uiSchema, "required")));
	cDocument.Kill();
	sz.Kill();
	cServer.Kill();

	AssertFalse(FindIndexTool("rename", &eTool));
	//Claude Code cuts a server's instructions at 4,096 characters.
	AssertTrue(strlen(GetIndexInstructions()) < 4096);
}


//////////////////////////////////////////////////////////////////////////
//
// A call's arguments given to the tool as texts, its answer escaped, a
// failure said to be one, and arguments it doesn't take refused as a call
// that failed.
//
//////////////////////////////////////////////////////////////////////////
void TestMCPServerCalls(void)
{
	CMCPServer		cServer;
	CTestMCPTools	cTools;
	CChars			sz;

	InitTestMCPServer(&cServer, &cTools);
	sz.Init();
	AssertString("{\"jsonrpc\":\"2.0\",\"id\":2,\"result\":{\"content\":[{\"type\":\"text\",\"text\":\"find_usages: symbol=CShape::Init(\\\"int\\\") kind=call\"}],\"isError\":false}}",
				 AnswerTestLine(&cServer, "{\"method\":\"tools/call\",\"params\":{\"name\":\"find_usages\",\"arguments\":{\"symbol\":\"CShape::Init(\\\"int\\\")\",\"at\":null,\"kind\":\"call\"},\"_meta\":{\"progressToken\":2}},\"jsonrpc\":\"2.0\",\"id\":2}", &sz));
	AssertInt(1, cTools.miCalls);
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"find_callers\",\"arguments\":{\"symbol\":12,\"callees\":true}}}", &sz), "\"find_callers: symbol=12 callees=true\"}],\"isError\":false"));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"find_pages\"}}", &sz), "\"find_pages:\"}],\"isError\":true"));
	AssertInt(3, cTools.miCalls);

	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"find_definition\",\"arguments\":{\"name\":\"CShape\"}}}", &sz), "\"find_definition has no argument name: it takes symbol, at.\"}],\"isError\":true"));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":6,\"method\":\"tools/call\",\"params\":{\"name\":\"find_callers\",\"arguments\":{\"callees\":\"yes\"}}}", &sz), "\"find_callers's callees is true or false.\"}],\"isError\":true"));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":7,\"method\":\"tools/call\",\"params\":{\"name\":\"find_definition\",\"arguments\":{\"symbol\":[\"CShape\"]}}}", &sz), "\"find_definition's symbol is a text.\"}],\"isError\":true"));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":8,\"method\":\"tools/call\",\"params\":{\"name\":\"find_symbol\",\"arguments\":{}}}", &sz), "\"find_symbol needs pattern.\"}],\"isError\":true"));
	AssertNotNull(strstr(AnswerTestLine(&cServer, "{\"id\":9,\"method\":\"tools/call\",\"params\":{\"name\":\"find_symbol\"}}", &sz), "\"find_symbol needs pattern.\"}],\"isError\":true"));
	AssertInt(3, cTools.miCalls);
	sz.Kill();
	cServer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestMCPServer(void)
{
	BeginTests();

	TestMCPServerStart();
	TestMCPServerRefuses();
	TestMCPServerToolsList();
	TestMCPServerCalls();

	TestStatistics();
}

