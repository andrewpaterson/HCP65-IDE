#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A derived class's functions a letter from its base's virtuals: a
// letter dropped, a case changed and two letters swapped are reported.
// Not a short name (Fill and Kill), one beside the virtual's override
// (Paints beside Paint), nor one with other parameters.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualNearMissMisspelt(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "VirtualNearMiss");
	cText.Add("A.cpp", "\
class CBase\n\
{\n\
public:\n\
	virtual void	Update(int i);\n\
	virtual void	OnClick(void);\n\
	virtual void	Resize(int iWidth);\n\
	virtual void	Kill(void);\n\
	virtual void	Paint(void);\n\
	virtual void	Close(void);\n\
};\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	void	Updte(int i);\n\
	void	Onclick(void);\n\
	void	Reszie(int iWidth);\n\
	void	Fill(void);\n\
	void	Paint(void) override;\n\
	void	Paints(void);\n\
	void	Closed(int i);\n\
};\n");

	AssertString("\
A.cpp:14:7: note: [VirtualNearMiss] CDerived::Updte(int) is a letter from CBase::Update(int) (A.cpp:4), a virtual it doesn't override: a misspelt override?  Rename it to the virtual's name, or further from it if it is another function.\n\
A.cpp:15:7: note: [VirtualNearMiss] CDerived::Onclick() is a letter from CBase::OnClick() (A.cpp:5), a virtual it doesn't override: a misspelt override?  Rename it to the virtual's name, or further from it if it is another function.\n\
A.cpp:16:7: note: [VirtualNearMiss] CDerived::Reszie(int) is a letter from CBase::Resize(int) (A.cpp:6), a virtual it doesn't override: a misspelt override?  Rename it to the virtual's name, or further from it if it is another function.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  VirtualNearMiss (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualNearMiss(void)
{
	BeginTests();

	TestVirtualNearMissMisspelt();

	TestStatistics();
}
