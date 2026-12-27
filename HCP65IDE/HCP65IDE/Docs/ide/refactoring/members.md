# Moving Members

IntelliJ's Pull Members Up and Push Members Down, for the class the caret is in: on one of its members (which is the
one offered, ticked) or on its name.

## Dialog

| Part | What it is |
|---|---|
| To class | Pull Members Up: which of the class's base classes they go to. |
| To classes | Push Members Down: the classes that derive from it, each with a tick. |
| Members | A table of the class's functions, fields and types (nested classes, enums, typedefs, alias templates), static ones too: **Move** ticks those that go; the third column is **Make abstract** (up) or **Keep abstract** (down). |

A member that can't move says why beside its name, and can't be ticked.

## Pull Members Up

The members move to the base class:

- each declaration, with the comment over it, goes to the end of the base class's part with its access (public,
  protected or private; made if the base class has none);
- a function defined outside the class has its definition renamed for the base class and moved to the file the base
  class's functions are defined in;
- a field goes after the base class's last field;
- a type goes to the start of the base class, in a part with its access, so that what names it there comes after it.
  What moves with it and is written with the class's name (`CJug::EHeld`) gets the base class's; other uses are left, as
  the class still has the type;
- a class a member names that the base class's file declares only below the base class (one that derives from it)
  is declared ahead of it (`class CRack;`);
- the files the members go to `#include` the headers of what the members name, macros and the compiler's own
  (`<string.h>` for [`strlen`]) included, that they don't have already;
- **Make abstract**: the base class gets the function pure virtual, and the class keeps it, marked `override`.

Pulling `CCircle::miRadius` up to `#!text CShape`: before, the dialog, and after.

![Shapes.h with the caret on CCircle, which has the field miRadius](../images/refactor-pull-members-up-before.png)

![The Pull Members Up dialog: To class CShape, miRadius ticked to move, Draw() and Area() not](../images/refactor-pull-members-up-dialog.png)

![After: Shape.h, CShape with int miRadius after its fields miX and miY](../images/refactor-pull-members-up-after.png)

## Push Members Down

The members move to the classes that derive from it (all of them, or those ticked): each gets the declaration, and a
copy of a definition outside the class under its own name, unless it has that function already (it overrides it).
A class's own that overrides nothing once it is gone (no class between it and the class has the function, and the
class didn't override one above) loses its `override`.
The files are given `#include`s as they are for Pull Members Up.

**Keep abstract**: the class keeps the function, pure virtual.

A type can be pushed down to one class only, as two would each have a type of their own.  Uses written with the class's
name get that class's, and their files its header.

## Templates

Where the class or the one a member goes to is a class template, a function defined outside goes with its body into the
class, which is right whatever the template's parameters are called.

## Problems Detected

Found first and shown:

- a member that uses one of the class's that isn't going with it;
- one the class it goes to has already;
- a private one the class's others still use;
- pushed down, one that is used from outside the classes it goes to.  A use through an object of one of those classes
  (`x.Seal()` where `x` is a `CDrum`) isn't a use of the class's: the object's type is asked of the compiler.
- something a member names that no `#include` can give the file it goes to: the source file's own (a `static`
  function, a `#define`), or a thing whose header `#include`s that file already, as each would then need the other.
  It isn't declared ahead instead.

Hand written assembly's labels of the members that move (`_CTun__Fill`, and a field's layout constant `CTun_miLevel`)
get the class they went to.  Not where members go down to more than one class, nor where only a declaration goes up.

## Not done

- A nested class with functions defined outside it can't be moved: its row says so.
- A member's use of a class template's parameters isn't checked where it goes to a class that isn't that template's.
