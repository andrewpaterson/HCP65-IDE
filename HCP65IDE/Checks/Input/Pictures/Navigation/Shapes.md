# Shapes

A [`CShape`] is something that can be drawn: [`CShape::Init`] places it, and
[`CShape::Move`] moves it and draws it again.  Each kind of shape gives its own
[`CShape::Area`].

| Function | What it does |
|---|---|
| [`CShape::Draw`] | Draws the outline, then fills it. |
| [`CShape::Move`] | Adds to the place, then draws. |

The shapes are declared in [`Shape.h`].
