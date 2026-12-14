#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// An if-else ladder comparing one value with four strings, each branch
// returning a constant or setting one target to one, is found, in each of
// its compare's forms.  Not three rungs, separate ifs, a branch doing
// more, two targets, nor a program's arguments.
//
//////////////////////////////////////////////////////////////////////////
void TestStringDispatchFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "StringDispatch");
	cText.AddWritten("Output/StringDispatch/Kinds.cpp", "\
int strcmp(const char* sz1, const char* sz2);\n\
class CText { public: bool Equals(const char* sz); };\n\
enum EKind { K_A, K_B, K_C, K_D, K_None };\n\
void Log(const char* sz);\n\
EKind Return(const char* szName)\n\
{\n\
	if (strcmp(szName, \"a\") == 0)\n\
	{\n\
		return K_A;\n\
	}\n\
	else if (strcmp(szName, \"b\") == 0)\n\
		return K_B;\n\
	else if (!strcmp(szName, \"c\"))\n\
	{\n\
		return K_C;\n\
	}\n\
	else if (strcmp(\"d\", szName) == 0)\n\
	{\n\
		return K_D;\n\
	}\n\
	return K_None;\n\
}\n\
EKind Set(CText* pcName)\n\
{\n\
	EKind	eKind;\n\
\n\
	if (pcName->Equals(\"a\")) { eKind = K_A; }\n\
	else if (pcName->Equals(\"b\")) { eKind = K_B; }\n\
	else if (pcName->Equals(\"c\")) { eKind = K_C; }\n\
	else if (pcName->Equals(\"d\")) { eKind = K_D; }\n\
	else { eKind = K_None; }\n\
	return eKind;\n\
}\n\
EKind Three(const char* szName)\n\
{\n\
	if (strcmp(szName, \"a\") == 0) { return K_A; }\n\
	else if (strcmp(szName, \"b\") == 0) { return K_B; }\n\
	else if (strcmp(szName, \"c\") == 0) { return K_C; }\n\
	return K_None;\n\
}\n\
EKind Separate(const char* szName)\n\
{\n\
	if (strcmp(szName, \"a\") == 0) { return K_A; }\n\
	if (strcmp(szName, \"b\") == 0) { return K_B; }\n\
	if (strcmp(szName, \"c\") == 0) { return K_C; }\n\
	if (strcmp(szName, \"d\") == 0) { return K_D; }\n\
	return K_None;\n\
}\n\
EKind More(const char* szName)\n\
{\n\
	if (strcmp(szName, \"a\") == 0) { return K_A; }\n\
	else if (strcmp(szName, \"b\") == 0) { return K_B; }\n\
	else if (strcmp(szName, \"c\") == 0) { Log(szName); return K_C; }\n\
	else if (strcmp(szName, \"d\") == 0) { return K_D; }\n\
	return K_None;\n\
}\n\
void Targets(const char* szName, EKind* peKind, int* piCount)\n\
{\n\
	if (strcmp(szName, \"a\") == 0) { *peKind = K_A; }\n\
	else if (strcmp(szName, \"b\") == 0) { *peKind = K_B; }\n\
	else if (strcmp(szName, \"c\") == 0) { *piCount = 1; }\n\
	else if (strcmp(szName, \"d\") == 0) { *peKind = K_D; }\n\
}\n\
EKind Arguments(const char* szArg)\n\
{\n\
	if (strcmp(szArg, \"-a\") == 0) { return K_A; }\n\
	else if (strcmp(szArg, \"-b\") == 0) { return K_B; }\n\
	else if (strcmp(szArg, \"-c\") == 0) { return K_C; }\n\
	else if (strcmp(szArg, \"-d\") == 0) { return K_D; }\n\
	return K_None;\n\
}\n");

	AssertString("\
Output/StringDispatch/Kinds.cpp:7:2: note: [StringDispatch] An if-else ladder compares szName with 4 strings, each branch returning a constant: put the strings and their values in a table (an array of pairs, looked up with FindStringInTable, or a CHashMapString) and look the value up.\n\
Output/StringDispatch/Kinds.cpp:27:2: note: [StringDispatch] An if-else ladder compares pcName with 4 strings, each branch setting eKind to a constant: put the strings and their values in a table (an array of pairs, looked up with FindStringInTable, or a CHashMapString) and look the value up.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  StringDispatch (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStringDispatch(void)
{
	BeginTests();

	TestStringDispatchFound();

	TestStatistics();
}

