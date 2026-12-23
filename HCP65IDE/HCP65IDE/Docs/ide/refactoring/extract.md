# Extract

## Extract Method

**Ctrl+Alt+M**: the selected statements, or the selected expression, become a function, and a call of it is
written where they were.

### Dialog

| Field | What it does |
|---|---|
| Name | The new function's name.  One is suggested, selected so that typing replaces it: from what it returns (`iSum` gives `GetSum`, a `bool` `bFull` `IsFull`), or from the one call it makes (`mcGauge.Fill(3)` gives `FillGauge`).  With neither, it is empty.  A name the file has already gets a number. |
| Signature | The function as it will be declared, changing as the ticks change. |
| Pass what it changes by pointer | Ticked to begin with: a variable the statements change, that is used afterwards, is passed by pointer, as the house style does (`int* piLow`), and its uses in the moved statements are rewritten (`*piLow`, `psOther->`), not its name in a comment or a string.  Unticked, by reference (`int& iLow`).  A selected expression keeps references. |
| Static | Makes a member function static.  Only where it uses nothing of the object; not ticked to begin with. |

Extracting main's two calls of `Init` as `InitShapes`: before, the dialog, and after.

![main with cCircle.Init(1, 2); and cSquare.Init(3, 4); selected](../images/refactor-extract-method-before.png)

![The Extract Method dialog: Name InitShapes, the signature void ...(CCircle& cCircle, CRoundedSquare* pcSquare), Pass what it changes by pointer ticked](../images/refactor-extract-method-dialog.png)

![After: void InitShapes(CCircle& cCircle, CRoundedSquare* pcSquare) above main, calling cCircle.Init(1, 2) and pcSquare->Init(3, 4), and main calling InitShapes(cCircle, &cSquare); cCircle stays a reference as pcCircle is a name Main.cpp has](../images/refactor-extract-method-after.png)

### What it is given and gives back

It works out what to pass and return from how the selection uses the function's variables and parameters:

- one the selection reads is a parameter;
- one it changes that is used afterwards is what it returns (`iSum = Sum(iA, iB);`); if there is more than one of
  those, each is passed by pointer (or reference);
- one declared in the selection that is used afterwards is what it returns, if it is the only one.  Otherwise its
  declaration goes before the call and it is passed as the others are (`int iLow;`, then `Around(iA, &iLow, &iHigh);`);
- an object (a variable whose type is a class) is always passed by pointer or reference, never copied;
- one only the selection uses becomes the new function's own, its declaration going with it; one the selection
  gives a value first, that nothing reads afterwards, is declared again in the new function.

A variable declared in the selection can't be passed so, and the extraction is refused, if it is made with a value it
needs there: an object made with constructor arguments, a reference, a `const` one, `static` or `auto`; or if it is
declared with others in one declaration.

A variable counts as read by the selection unless a statement of the selection itself (not one inside an `if` or a
loop) assigns it before anything reads it, and as used afterwards if anything after the selection names it, or,
where the selection is in a loop, anything in the loop.

A selection that ends by returning becomes `return Name(...);`.  One that returns part of the way through, or leaves
by `break`, `continue` or `goto`, is refused: it has more than one way out.  A `throw` is no way out of that kind: the
exception leaves the new function as it left the statements, so a selection that returns and ends with a `throw`
(`if (a) return 1; throw E();`) is extracted, and called as `return Name(...);`.  In a handler, the handler's
parameter is given to the new function as a local would be.  Statements that start after another statement on
their line are refused: that one would be written again with the call.

### Where it goes

- In a member function the new function is a protected member: declared at the end of the class's protected part
  (made if the class's last part isn't protected) and defined straight after the function it came from, with the
  class's name (and a class template's `template<...>`) written as that function writes them.  It is const if that
  function is.
- From a function of no class it is defined just before that function.
- From a function template it is a template of the same parameters, and the call names them.

### Duplicates

After you give the name, the other places in the file where the same statements are written are found, the
comparison not minding what their variables are called.  **Duplicates Detected** lists them, each ticked to be
replaced by a call; Refactor replaces those ticked.

Places where only the literals differ are listed too, with what they have ("with 20 for 10"), and aren't ticked to
begin with.  Ticking one gives the function a parameter in place of each literal that differs, and unticking it takes
them away.  The dialog shows the signature as it will be, and the parameters in a table, where their names can be
changed.  There are at most two, so places that would need more between them can't all be ticked.

A literal selected by itself isn't compared with the file's others, and of two places that overlap only one is
listed.

A [DuplicatedCode](../analysis.md) finding about statements is fixed the same way: **Alt+Enter** on it in the Inspection
Results tab.  Its places may be in other files too, and are in the one dialog with the name.  Each that can't be a call
of the new function is listed with the reason: it is in another class, say, or a variable there is of another type.

Where the places' literals differ, `15` in one and `7` in another, the new function is given parameters in place of
them in the same way ([Merge Duplicates](merge-duplicates.md#literals-that-differ) says which literals can be one).

```{.cpp .no-check}
// Before: Ctrl+Alt+M on the two lines, named Total, by pointer
void CPump::Run(void)
{
	int		iSum;
	int		iCount;

	iSum = 0;
	iCount = Count();
	iSum += iCount * 2;
	iCount++;
	Report(iSum, iCount);
}

// After
void CPump::Run(void)
{
	int		iSum;
	int		iCount;

	iSum = 0;
	iCount = Count();
	Total(&iSum, &iCount);
	Report(iSum, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPump::Total(int* piSum, int* piCount)
{
	*piSum += *piCount * 2;
	(*piCount)++;
}
```

## Extract Superclass, Interface and Class

IntelliJ's Extract Superclass, Extract Interface and Extract Class (Extract Delegate), for the class the caret is in.
Each makes a new class of members chosen from it, in a header of its own named for the new class without its `C`
(`CGauge` gives `Gauge.h`), in the class's header's directory, and a source file of its own if any member that moves
is defined in one.  The files are written from the [C++ Header and C++ Source templates](../templates.md#templates),
added to the projects, staged in git and saved.  The class's header `#include`s the new one.  (A superclass whose
class has a base declared in the class's own header goes in that header instead: see
[Extract Superclass](#extract-superclass).)

The dialog has the new class's name (and, for Extract Class, the field's name), and the class's members in a table:
**Extract** ticks the members that go, and, for Extract Superclass, **Make abstract** leaves a function where it is and
only declares it in the new class, pure virtual.

### Extract Superclass

The members move to the new class, and the class derives from it.  Each declaration goes with the comment over it,
under its access; a definition outside the class is renamed for the new class and moves with it.

Extracting `CPair` from `CPoint` with `miX`, `miY` and `Sum`: before, the dialog, and after.

![Shapes.h with the caret on CPoint: its fields miX and miY, and Init and Sum](../images/refactor-extract-superclass-before.png)

![The Extract Superclass dialog: New class CPair, miX, miY and Sum() ticked to extract, Init not](../images/refactor-extract-superclass-dialog.png)

![After: class CPoint : public CPair, with only Init left in it](../images/refactor-extract-superclass-after.png)

A class that has bases gets the new class between it and them, as IntelliJ's does: the new class takes all of the
class's bases, and the class derives from the new class alone, public.  What moves keeps reaching the bases: a
function that overrides one of theirs still overrides it, and one that uses their protected members still can.  The
class's own calls to a base's functions, such as `CShape::Init(...)` in its `Init`, are left as they are: the base is
still above it.

```{.cpp .no-check}
// Before: Extract Superclass on CSquare, CPolygon with miSide and Area
class CSquare : public CShape
{
protected:
	int		miSide;

public:
	void	Init(int iSide);
	int		Area(void) override;
};

// After, in Polygon.h and Shapes.h
class CPolygon : public CShape
{
protected:
	int		miSide;

public:
	int		Area(void) override;
};

class CSquare : public CPolygon
{
public:
	void	Init(int iSide);
};
```

Each base keeps the access the class had it with, written out (a struct's unwritten `public` too), except that a
private base becomes protected, so the class still reaches it through the new class.  `struct SWidget :
Parts::CNamed, protected CCounted, private virtual CSized` gives `class CPart : public Parts::CNamed, protected
CCounted, protected virtual CSized` and `struct SWidget : public CPart`.

Where one of the class's bases is declared in the class's own header, the new class goes in that header, just above
the class (and so below the base), and gets no header of its own: a header of its own couldn't include the base, as
the class's header would include it first.  Its functions defined outside the class go to the end of the class's
source file.

### Extract Interface

The functions chosen are declared pure virtual in the new class, the class keeps its own, and derives from it.

### Extract Class

The members move to the new class, all public, and the class gets a field of it where the first of them was.  Every
place one of them is named outside what moved gets the field before the name:

```{.cpp .no-check}
miLevel            // becomes mcGauge.miLevel
pcTank->Fill()     // becomes pcTank->mcGauge.Fill()
```

The new class gets an empty `Init`, and the class's own `Init`, where it has one, calls it.

### Templates

Where the class is a class template and what moves names its parameters, or the bases a superclass takes do
(`CBox<M>`), the new class is a template of the same parameters, and the class derives from (or has) it with them.
A function defined outside the class then goes with its body in the new class, as a class template's must.

### Problems Detected

As Pull Members Up's: a member that uses one of the class's that isn't going with it, and the rest.  One undo empties
the new files and puts everything back.
