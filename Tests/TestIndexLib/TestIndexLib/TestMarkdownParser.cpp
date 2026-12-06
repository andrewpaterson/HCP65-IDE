#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/DocsSite.h"
#include "IndexLib/SymbolTable.h"
#include "IndexLib/ReferenceResolver.h"
#include "IndexLib/MarkdownParser.h"
#include "IndexLib/MermaidFlowchart.h"
#include "TestLib/Assert.h"


#define TEST_MARKDOWN_FOLDER	"Input" _FS_ "Markdown" _FS_
#define TEST_MARKDOWN_MKDOCS	TEST_MARKDOWN_FOLDER "Web" _FS_ "mkdocs.yml"
#define TEST_MARKDOWN_PAGE		TEST_MARKDOWN_FOLDER "Docs" _FS_ "Page.md"
#define TEST_MARKDOWN_WEBSITE	".." _FS_ ".." _FS_ ".." _FS_ ".." _FS_ "HCP65" _FS_ "Website" _FS_ "mkdocs.yml"


//////////////////////////////////////////////////////////////////////////
//
// szText parsed as the page TEST_MARKDOWN_PAGE (with the fixture's site
// map, or none), printed (CMarkdownDocument::Print) and compared with
// szExpected.
//
//////////////////////////////////////////////////////////////////////////
static void TestMarkdownParserCheck(const char* szText, const char* szExpected, CDocsSite* pcSite = NULL, CReferenceResolver* pcResolver = NULL)
{
	CMarkdownParser		cParser;
	CMarkdownDocument	cDocument;
	CChars				szPrinted;

	cParser.Init(pcSite, pcResolver);
	cDocument.Init();
	cParser.Parse(szText, TEST_MARKDOWN_PAGE, &cDocument);
	szPrinted.Init();
	cDocument.Print(&szPrinted);
	AssertString(szExpected, szPrinted.Text());
	szPrinted.Kill();
	cDocument.Kill();
	cParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Headings (their levels, anchors made as toc makes them and unique, an
// {#id}, a setext heading), paragraphs and their lines, a rule, a quote;
// front matter and hidden comments (one crossing lines, with a line that
// would be a heading) left out.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserBlocks(void)
{
	TestMarkdownParserCheck(
		"---\n"
		"hide:\n"
		"  - toc\n"
		"---\n"
		"\n"
		"<!-- cpp\n"
		"#include <stdio.h>\n"
		"-->\n"
		"# The `CShape` Class\n"
		"\n"
		"Some text\n"
		"over two lines.\n"
		"## Register → register\n"
		"## Register → register\n"
		"### Address (modes 2–5) {#address}\n"
		"Setext\n"
		"======\n"
		"\n"
		"***\n"
		"> A quote\n"
		"that carries on.\n"
		"\n"
		"Text <!-- hidden --> shown.\n",
		"heading 8-8 h1 #the-cshape-class\n"
		"  \"The \"\n"
		"  code \"CShape\"\n"
		"  \" Class\"\n"
		"paragraph 10-11\n"
		"  \"Some text over two lines.\"\n"
		"heading 12-12 h2 #register-register\n"
		"  \"Register \xE2\x86\x92 register\"\n"
		"heading 13-13 h2 #register-register_1\n"
		"  \"Register \xE2\x86\x92 register\"\n"
		"heading 14-14 h3 #address\n"
		"  \"Address (modes 2\xE2\x80\x93" "5)\"\n"
		"heading 15-16 h1 #setext\n"
		"  \"Setext\"\n"
		"rule 18-18\n"
		"quote 19-20\n"
		"  paragraph 19-20\n"
		"    \"A quote that carries on.\"\n"
		"paragraph 22-22\n"
		"  \"Text shown.\"\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Lists as MkDocs reads them: nested at four spaces, an item two spaces
// in the list's own; a line carrying on an item's text; an ordered list's
// start; a list after a blank line the same list; a fence in an item.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserLists(void)
{
	TestMarkdownParserCheck(
		"- One\n"
		"carried on\n"
		"    - Nested\n"
		"  - Sibling\n"
		"\n"
		"- After a blank line\n"
		"\n"
		"    Its second paragraph.\n"
		"\n"
		"    ```text\n"
		"    code\n"
		"    ```\n"
		"\n"
		"Text\n"
		"- not a list\n"
		"\n"
		"3. Three\n"
		"4. Four\n",
		"bullet-list 0-11\n"
		"  item 0-2\n"
		"    paragraph 0-1\n"
		"      \"One carried on\"\n"
		"    bullet-list 2-2\n"
		"      item 2-2\n"
		"        paragraph 2-2\n"
		"          \"Nested\"\n"
		"  item 3-3\n"
		"    paragraph 3-3\n"
		"      \"Sibling\"\n"
		"  item 5-11\n"
		"    paragraph 5-5\n"
		"      \"After a blank line\"\n"
		"    paragraph 7-7\n"
		"      \"Its second paragraph.\"\n"
		"    code 9-11 \"text\"\n"
		"      | code\n"
		"paragraph 13-14\n"
		"  \"Text - not a list\"\n"
		"ordered-list 16-17 start 3\n"
		"  item 16-16\n"
		"    paragraph 16-16\n"
		"      \"Three\"\n"
		"  item 17-17\n"
		"    paragraph 17-17\n"
		"      \"Four\"\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Pipe tables (escaped pipes, a pipe in code, entities, <br>, a short
// row, a cell's attribute list taken off as attr_list does), a table after a paragraph's line isn't one, and a raw HTML table
// with heading cells, spans and <br>.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserTables(void)
{
	TestMarkdownParserCheck(
		"| Name | Value |\n"
		"|---|:---:|\n"
		"| `x\\|y` and `a|b` | 1&#124;2 \\| 3 |\n"
		"| two<br>lines&nbsp;here |\n"
		"| if p {C + O2} | `{x}` |\n"
		"\n"
		"Text\n"
		"| a | b |\n"
		"|---|---|\n"
		"\n"
		"<div class=\"x-sheet-scroll\">\n"
		"<table class=\"x-sheet\">\n"
		"<colgroup><col style=\"width:50%\"></colgroup>\n"
		"<tr><th>Head</th><th class=\"x\">Two</th></tr>\n"
		"<tr><td colspan=\"2\">Wide<br>cell</td></tr>\n"
		"<tr><td rowspan=\"2\">&lt;x&gt;</td><td></td></tr>\n"
		"</table>\n"
		"</div>\n"
		"\n"
		"<p>Other HTML</p>\n",
		"table 0-4\n"
		"  row 0-0 header\n"
		"    cell 0-0 header\n"
		"      \"Name\"\n"
		"    cell 0-0 header\n"
		"      \"Value\"\n"
		"  row 2-2\n"
		"    cell 2-2\n"
		"      code \"x\\|y\"\n"
		"      \" and \"\n"
		"      code \"a|b\"\n"
		"    cell 2-2\n"
		"      \"1|2 | 3\"\n"
		"  row 3-3\n"
		"    cell 3-3\n"
		"      \"two\"\n"
		"      <br>\n"
		"      \"lines\xC2\xA0here\"\n"
		"    cell 3-3\n"
		"  row 4-4\n"
		"    cell 4-4\n"
		"      \"if p\"\n"
		"    cell 4-4\n"
		"      code \"{x}\"\n"
		"paragraph 6-8\n"
		"  \"Text | a | b | |---|---|\"\n"
		"html-table 10-17\n"
		"  row 13-13 header\n"
		"    cell 13-13 header\n"
		"      \"Head\"\n"
		"    cell 13-13 header\n"
		"      \"Two\"\n"
		"  row 14-14\n"
		"    cell 14-14 colspan 2\n"
		"      \"Wide\"\n"
		"      <br>\n"
		"      \"cell\"\n"
		"  row 15-15\n"
		"    cell 15-15 rowspan 2\n"
		"      \"<x>\"\n"
		"    cell 15-15\n"
		"html 19-19\n"
		"  | <p>Other HTML</p>\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Fenced code (a language, attributes with .no-check, mermaid, tildes, a
// fence in an admonition), indented code, admonitions and collapsibles
// with and without titles.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserCode(void)
{
	TestMarkdownParserCheck(
		"```asm\n"
		"\tlda #1\n"
		"```\n"
		"```{.cpp .no-check}\n"
		"x = 1;\n"
		"```\n"
		"~~~mermaid\n"
		"flowchart LR\n"
		"~~~\n"
		"\n"
		"    indented\n"
		"\n"
		"    code\n"
		"\n"
		"!!! note\n"
		"    A note.\n"
		"\n"
		"!!! warning \"Mind &amp; it\"\n"
		"    ```text\n"
		"    in it\n"
		"\n"
		"    after a blank\n"
		"    ```\n"
		"\n"
		"??? example \"Closed\"\n"
		"    Inside.\n"
		"\n"
		"???+ tip\n"
		"    Open.\n"
		"Not inside.\n",
		"code 0-2 \"asm\"\n"
		"  | \tlda #1\n"
		"code 3-5 \"cpp\" no-check\n"
		"  | x = 1;\n"
		"code 6-8 \"mermaid\"\n"
		"  | flowchart LR\n"
		"code 10-12 \"\"\n"
		"  | indented\n"
		"  | \n"
		"  | code\n"
		"admonition 14-15 note \"Note\"\n"
		"  paragraph 15-15\n"
		"    \"A note.\"\n"
		"admonition 17-22 warning \"Mind & it\"\n"
		"  code 18-22 \"text\"\n"
		"    | in it\n"
		"    | \n"
		"    | after a blank\n"
		"collapsible 24-25 example \"Closed\" closed\n"
		"  paragraph 25-25\n"
		"    \"Inside.\"\n"
		"collapsible 27-28 tip \"Tip\" open\n"
		"  paragraph 28-28\n"
		"    \"Open.\"\n"
		"paragraph 29-29\n"
		"  \"Not inside.\"\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Runs: emphasis, code spans and inline highlights, references (one
// starting a line before a colon, one escaped), links of each kind,
// images, raw HTML, entities, escapes and a hard line break.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserInline(void)
{
	CDocsSite	cSite;

	cSite.Init();
	AssertTrue(cSite.Read(TEST_MARKDOWN_MKDOCS));

	TestMarkdownParserCheck(
		"**Bold** and *italic*, ***both***, __strong__ _em_ snake_case_name, 2 * 3 * 4, *a **b** c*.\n"
		"The __restrict, the __func__ family, *a *b* c*, a**b**c.\n"
		"\n"
		"`code`, ``a ` b``, `#!text abs`, `#!kicad Audio Clock:~WR_B` and `#!asm lda`.\n"
		"\n"
		"[`CShape`]: what it is, \\[`CNot`] and [`CShape::Init`](Other.md).\n"
		"\n"
		"[Other](Other.md#its-part), [here](#the-page), [web](https://example.com), <https://example.com/a>, [gone](Gone.md).\n"
		"\n"
		"2<sup>n-1</sup>, <code>a&#124;b</code>, <b>b</b>, <span>kept</span>, &lt;&amp;&gt;&nbsp;&#x27;&#39;&bogus; \\*not\\* \\q.\n"
		"\n"
		"A line  \n"
		"broken, an ![inline](images/Picture.png) image.\n"
		"\n"
		"![Alone](images/Picture.png)\n",
		"paragraph 0-1\n"
		"  bold \"Bold\"\n"
		"  \" and \"\n"
		"  italic \"italic\"\n"
		"  \", \"\n"
		"  bold italic \"both\"\n"
		"  \", \"\n"
		"  bold \"strong\"\n"
		"  \" \"\n"
		"  italic \"em\"\n"
		"  \" snake_case_name, 2 * 3 * 4, \"\n"
		"  italic \"a \"\n"
		"  bold italic \"b\"\n"
		"  italic \" c\"\n"
		"  \". The __restrict, the \"\n"
		"  bold \"func\"\n"
		"  \" family, \"\n"
		"  italic \"a b c\"\n"
		"  \", a\"\n"
		"  bold \"b\"\n"
		"  \"c.\"\n"
		"paragraph 3-3\n"
		"  code \"code\"\n"
		"  \", \"\n"
		"  code \"a ` b\"\n"
		"  \", \"\n"
		"  code \"abs\"\n"
		"  \", \"\n"
		"  code \"~WR_B\"\n"
		"  \" and \"\n"
		"  code \"lda\"\n"
		"  \".\"\n"
		"paragraph 5-5\n"
		"  code \"CShape\" link 0\n"
		"  \": what it is, [\"\n"
		"  code \"CNot\"\n"
		"  \"] and \"\n"
		"  code \"CShape::Init\" link 1\n"
		"  \".\"\n"
		"paragraph 7-7\n"
		"  \"Other\" link 2\n"
		"  \", \"\n"
		"  \"here\" link 3\n"
		"  \", \"\n"
		"  \"web\" link 4\n"
		"  \", \"\n"
		"  \"https://example.com/a\" link 5\n"
		"  \", \"\n"
		"  \"gone\" link 6\n"
		"  \".\"\n"
		"paragraph 9-9\n"
		"  \"2\"\n"
		"  sup \"n-1\"\n"
		"  \", \"\n"
		"  code \"a|b\"\n"
		"  \", \"\n"
		"  bold \"b\"\n"
		"  \", <span>kept</span>, <&>\xC2\xA0''&bogus; *not* \\q.\"\n"
		"paragraph 11-12\n"
		"  \"A line\"\n"
		"  <br>\n"
		"  \"broken, an \"\n"
		"  \"inline\" link 7\n"
		"  \" image.\"\n"
		"image 14-14 \"Alone\" images/Picture.png found\n"
		"link 0 reference 5 CShape\n"
		"link 1 page 5 Other.md -> Other.md\n"
		"link 2 page 7 Other.md#its-part -> Other.md #its-part\n"
		"link 3 anchor 7 #the-page\n"
		"link 4 external 7 https://example.com\n"
		"link 5 external 7 https://example.com/a\n"
		"link 6 page 7 Gone.md missing\n"
		"link 7 image 12 images/Picture.png -> Picture.png\n"
		"link 8 image 14 images/Picture.png -> Picture.png\n"
		"error 7: Link names no file: Gone.md\n", &cSite);
	cSite.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The fixture's page: its snippets read in (a generated table becomes a
// table, a section of a C++ file is the code of a fence, dedented; a
// snippet in a fence in a collapsible), its links found through the
// site's map; and the errors of a snippet that names no file or section.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserSnippets(void)
{
	CDocsSite			cSite;
	CTextFile			cPage;
	CMarkdownParser		cParser;
	CMarkdownDocument	cDocument;
	CChars				szPrinted;

	cSite.Init();
	AssertTrue(cSite.Read(TEST_MARKDOWN_MKDOCS));
	cPage.Init();
	AssertTrue(cPage.Read(TEST_MARKDOWN_PAGE));
	cParser.Init(&cSite, NULL);
	cDocument.Init();
	cParser.Parse(cPage.Text(), TEST_MARKDOWN_PAGE, &cDocument);
	szPrinted.Init();
	cDocument.Print(&szPrinted);
	AssertString(
		"heading 0-0 h1 #the-page\n"
		"  \"The Page\"\n"
		"paragraph 2-2\n"
		"  \"See \"\n"
		"  \"the other page\" link 0\n"
		"  \", \"\n"
		"  \"here\" link 1\n"
		"  \" and \"\n"
		"  \"the web\" link 2\n"
		"  \".\"\n"
		"table 4-4\n"
		"  row 4-4 header\n"
		"    cell 4-4 header\n"
		"      \"Name\"\n"
		"    cell 4-4 header\n"
		"      \"Value\"\n"
		"  row 4-4\n"
		"    cell 4-4\n"
		"      code \"a\\|b\"\n"
		"    cell 4-4\n"
		"      \"1|2\"\n"
		"image 6-6 \"A picture\" images/Picture.png found\n"
		"collapsible 8-12 example \"Example.asm\" closed\n"
		"  code 10-12 \"asm\"\n"
		"    | start:\n"
		"    | \tlda #1\n"
		"    | \trts\n"
		"code 14-16 \"cpp\"\n"
		"  | int\ti;\n"
		"  | \n"
		"  | i = 1;\n"
		"link 0 page 2 Other.md#its-part -> Other.md #its-part\n"
		"link 1 anchor 2 #the-page\n"
		"link 2 external 2 https://example.com/x\n"
		"link 3 image 6 images/Picture.png -> Picture.png\n",
		szPrinted.Text());
	szPrinted.Kill();
	cDocument.Kill();
	cParser.Kill();
	cPage.Kill();

	TestMarkdownParserCheck(
		"--8<-- \"Missing.txt\"\n"
		"--8<-- \"Code.cpp:missing\"\n"
		";--8<-- \"Escaped.txt\"\n",
		"paragraph 2-2\n"
		"  \"--8<-- \"Escaped.txt\"\"\n"
		"error 0: Snippet names no file: Missing.txt\n"
		"error 1: Snippet names no section of its file: Code.cpp:missing\n", &cSite);

	//Without a site there are no snippets.
	TestMarkdownParserCheck("--8<-- \"Table.txt\"\n",
		"error 0: Snippet names no file: Table.txt\n");
	cSite.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// References resolved by a resolver: to a symbol, to a file, and one that
// names nothing (an error).
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserReferences(void)
{
	CSymbolTable		cTable;
	CArrayChars			aszFiles;
	CReferenceResolver	cResolver;

	cTable.Init(NULL);
	AssertTrue(cTable.Read("Input" _FS_ "References" _FS_ "Symbols.txt"));
	aszFiles.Init();
	AssertTrue(CReferenceResolver::ReadFiles("Input" _FS_ "References" _FS_ "Files.txt", &aszFiles));
	cResolver.Init(&cTable, &aszFiles);

	TestMarkdownParserCheck("[`CShape::Init`] in [`Lib/Shapes/Shape.h`], not [`Shapes/Shape.h`] or [`CNothing`].\n",
		"paragraph 0-0\n"
		"  code \"CShape::Init\" link 0\n"
		"  \" in \"\n"
		"  code \"Lib/Shapes/Shape.h\" link 1\n"
		"  \", not \"\n"
		"  code \"Shapes/Shape.h\" link 2\n"
		"  \" or \"\n"
		"  code \"CNothing\" link 3\n"
		"  \".\"\n"
		"link 0 reference 0 CShape::Init -> Lib/Shapes/Shape.h:11\n"
		"link 1 reference 0 Lib/Shapes/Shape.h -> Lib/Shapes/Shape.h:0\n"
		"link 2 reference 0 Shapes/Shape.h error\n"
		"link 3 reference 0 CNothing error\n"
		"error 0: [`Shapes/Shape.h`] names 2 files (Lib/Shapes/Shape.h, Other/Shapes/Shape.h): write more of its path\n"
		"error 0: [`CNothing`] names nothing the indexed solutions declare\n",
		NULL, &cResolver);

	cResolver.Kill();
	aszFiles.Kill();
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Anchors as toc's slugify makes them.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserSlugify(void)
{
	CChars	szSlug;

	szSlug.Init();
	CMarkdownParser::Slugify("Classes, vtables, typeid and dynamic_cast", &szSlug);
	AssertString("classes-vtables-typeid-and-dynamic_cast", szSlug.Text());
	CMarkdownParser::Slugify(" Caf\xC3\xA9 -- d\xC3\xA9j\xC3\xA0 vu \xC3\x97 2 ", &szSlug);
	AssertString("cafe-deja-vu-2", szSlug.Text());
	CMarkdownParser::Slugify("-Edge- case-", &szSlug);
	AssertString("-edge-case-", szSlug.Text());
	CMarkdownParser::Slugify("a\xC2\xA0" "b", &szSlug);
	AssertString("a-b", szSlug.Text());
	szSlug.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every page of the website (../HCP65/Website/mkdocs.yml's sources, when
// they are there) parsed with its snippets: no errors, an H1 on each, and
// no block whose last line is before its first.
//
//////////////////////////////////////////////////////////////////////////
static bool TestMarkdownParserSane(CMarkdownBlock* pcBlock, int* piH1)
{
	size	i;
	bool	bSane;

	bSane = pcBlock->miLastLine >= pcBlock->miFirstLine;
	if ((pcBlock->meKind == MBK_Heading) && (pcBlock->miLevel == 1))
	{
		(*piH1)++;
	}
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		bSane &= TestMarkdownParserSane(pcBlock->GetChild(i), piH1);
	}
	return bSane;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserWebsite(void)
{
	CFileUtil			cFileUtil;
	CDocsSite			cSite;
	CArrayChars			aszPages;
	CTextFile			cPage;
	CMarkdownParser		cParser;
	CMarkdownDocument	cDocument;
	CChars				szProblems;
	size				i;
	size				j;
	int					iH1;
	SMarkdownError*		psError;

	if (!cFileUtil.Exists(TEST_MARKDOWN_WEBSITE))
	{
		return;
	}
	cSite.Init();
	AssertTrue(cSite.Read(TEST_MARKDOWN_WEBSITE));
	aszPages.Init();
	for (i = 0; i < cSite.NumSources(); i++)
	{
		cFileUtil.FindFilesWithExtension(cSite.GetSourceFolder(i), "md", &aszPages, true);
	}
	AssertTrue(aszPages.NumElements() > 100);

	szProblems.Init();
	cParser.Init(&cSite, NULL);
	for (i = 0; i < aszPages.NumElements(); i++)
	{
		cPage.Init();
		if (!cPage.Read(aszPages.GetText(i)))
		{
			szProblems.Append(aszPages.GetText(i));
			szProblems.Append(": not read\n");
			cPage.Kill();
			continue;
		}
		cDocument.Init();
		cParser.Parse(cPage.Text(), aszPages.GetText(i), &cDocument);
		for (j = 0; j < cDocument.NumErrors(); j++)
		{
			psError = cDocument.GetError(j);
			szProblems.Append(aszPages.GetText(i));
			szProblems.Append(':');
			szProblems.Append(psError->iLine + 1);
			szProblems.Append(": ");
			szProblems.Append(psError->szMessage);
			szProblems.AppendNewLine();
		}
		iH1 = 0;
		if (!TestMarkdownParserSane(cDocument.GetRoot(), &iH1) || (cDocument.GetRoot()->NumChildren() == 0))
		{
			szProblems.Append(aszPages.GetText(i));
			szProblems.Append(": a block ends before it starts\n");
		}
		if (iH1 == 0)
		{
			szProblems.Append(aszPages.GetText(i));
			szProblems.Append(": ");
			szProblems.Append(iH1);
			szProblems.Append(" H1s\n");
		}
		cDocument.Kill();
		cPage.Kill();
	}
	AssertString("", szProblems.Text());
	cParser.Kill();
	szProblems.Kill();
	aszPages.Kill();
	cSite.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The flowchart a mermaid block holds, printed, or "" if it isn't read.
//
//////////////////////////////////////////////////////////////////////////
static void TestMermaidFlowchartCheck(const char* szText, const char* szExpected)
{
	CMermaidFlowchart	cFlowchart;
	CChars				szPrinted;

	cFlowchart.Init();
	szPrinted.Init();
	if (cFlowchart.Read(szText))
	{
		cFlowchart.Print(&szPrinted);
	}
	AssertString(szExpected, szPrinted.Text());
	szPrinted.Kill();
	cFlowchart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Mermaid flowcharts: the header and its directions, nodes with and
// without labels in each shape, <br> as a line feed, chained edges, a
// node's label given after it was first named, comments and semicolons.
// Anything else isn't read.  A mermaid code block's flowchart is read by
// the parser; the compiler page's is.
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParserMermaid(void)
{
	CMarkdownParser		cParser;
	CMarkdownDocument	cDocument;
	CMarkdownBlock*		pcCode;
	CTextFile			cFile;
	CFileUtil			cFileUtil;
	CChars				szPage;

	TestMermaidFlowchartCheck(
		"flowchart LR\n"
		"    src[\"C++ sources<br>.cpp .h\"] --> pp[\"Preprocessor\"]\n"
		"    pp --> parse(Parser) --> gen{Generator}\n"
		"    %% a comment\n"
		"\n"
		"    lib --> gen;\n"
		"    lib[\"Libc65 and<br/>runtime\"]\n",
		"flowchart LR\n"
		"  src \"C++ sources|.cpp .h\"\n"
		"  pp \"Preprocessor\"\n"
		"  parse \"Parser\"\n"
		"  gen \"Generator\"\n"
		"  lib \"Libc65 and|runtime\"\n"
		"  src --> pp\n"
		"  pp --> parse\n"
		"  parse --> gen\n"
		"  lib --> gen\n");
	TestMermaidFlowchartCheck("graph TD\n a --> b\n", "flowchart TB\n  a \"a\"\n  b \"b\"\n  a --> b\n");
	TestMermaidFlowchartCheck("graph\n a\n", "flowchart TB\n  a \"a\"\n");
	TestMermaidFlowchartCheck("flowchart BT\n a\n", "flowchart BT\n  a \"a\"\n");
	TestMermaidFlowchartCheck("flowchart RL\n a\n", "flowchart RL\n  a \"a\"\n");

	//Not read: no nodes, another diagram, another direction, another arrow, subgraphs, styles, a label not closed.
	TestMermaidFlowchartCheck("flowchart LR\n", "");
	TestMermaidFlowchartCheck("sequenceDiagram\n A->>B: hello\n", "");
	TestMermaidFlowchartCheck("flowchart XY\n a\n", "");
	TestMermaidFlowchartCheck("flowchart LR\n a --- b\n", "");
	TestMermaidFlowchartCheck("flowchart LR\n a -.-> b\n", "");
	TestMermaidFlowchartCheck("flowchart LR\n subgraph one\n a\n end\n", "");
	TestMermaidFlowchartCheck("flowchart LR\n a --> b\n style a fill:#f9f\n", "");
	TestMermaidFlowchartCheck("flowchart LR\n a[\"open\n", "");

	//The parser reads a mermaid block's flowchart, not another language's.
	TestMarkdownParserCheck(
		"```mermaid\n"
		"flowchart TB\n"
		"    a --> b\n"
		"```\n"
		"```text\n"
		"flowchart TB\n"
		"```\n",
		"code 0-3 \"mermaid\" flowchart\n"
		"  | flowchart TB\n"
		"  |     a --> b\n"
		"code 4-6 \"text\"\n"
		"  | flowchart TB\n");

	//The compiler page's: fifteen nodes, sixteen edges.
	szPage.Init(".." _FS_ ".." _FS_ ".." _FS_ ".." _FS_ "CommonLibraries" _FS_ "Libraries" _FS_ "CppCompilerLib" _FS_ "Docs" _FS_ "compiler" _FS_ "index.md");
	if (cFileUtil.Exists(szPage.Text()))
	{
		cFile.Init();
		AssertTrue(cFile.Read(szPage.Text()));
		cParser.Init(NULL, NULL);
		cDocument.Init();
		cParser.Parse(cFile.Text(), "compiler/index.md", &cDocument);
		pcCode = NULL;
		for (size i = 0; i < cDocument.GetRoot()->NumChildren(); i++)
		{
			if (cDocument.GetRoot()->GetChild(i)->mszLanguage.Equals("mermaid"))
			{
				pcCode = cDocument.GetRoot()->GetChild(i);
			}
		}
		AssertNotNull(pcCode);
		AssertNotNull(pcCode->mpcFlowchart);
		AssertSize(15, pcCode->mpcFlowchart->NumNodes());
		AssertSize(16, pcCode->mpcFlowchart->NumEdges());
		AssertInt(MD_LeftToRight, pcCode->mpcFlowchart->GetDirection());
		AssertString("Executable, ROM image,\nmodule or loaded program", pcCode->mpcFlowchart->GetNode(14)->szLabel.Text());
		cDocument.Kill();
		cParser.Kill();
		cFile.Kill();
	}
	szPage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMarkdownParser(void)
{
	BeginTests();

	TestMarkdownParserBlocks();
	TestMarkdownParserLists();
	TestMarkdownParserTables();
	TestMarkdownParserCode();
	TestMarkdownParserInline();
	TestMarkdownParserSnippets();
	TestMarkdownParserReferences();
	TestMarkdownParserSlugify();
	TestMarkdownParserMermaid();
	TestMarkdownParserWebsite();

	TestStatistics();
}

