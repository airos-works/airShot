# airShot in air/OS Mobile

Under air/OS Mobile (MobileShell) airShot lays itself out for a touch
screen. It declares the Mobile Kit resource
(`resource(1, "Mobile Kit") #'MOBV' $"01";` in `resources/airShot.rdef`) and
calls `BMobileKit::PrepareWindow` at the end of the launcher and editor
constructors. `B_MOBILE_VIEW_CHANGED` switches between the touch layout and
the desktop one, both ways and any number of times, with screenshots open.
Leaving the shell gives back the desktop windows as they were: menu bars,
tool and style bars, status line, sizes and size limits. The touch layout
never writes its full-screen frames into the settings.

The touch code is in `src/ui/MainWindowMobile.cpp`,
`src/editor/EditorWindowMobile.cpp`, `src/AppMobile.cpp`,
`src/editor/CanvasTouch.cpp` and the controls in `src/ui/MobileControls.cpp`.
The Mobile Kit header is pinned in `vendor/mobile-kit`.

| Capture screen (phone) | Editor (phone) | Editor (tablet) |
| --- | --- | --- |
| ![The capture screen](screenshots/mobile-capture.png) | ![The editor on a phone](screenshots/mobile-editor-phone.png) | ![The editor on a tablet](screenshots/mobile-editor-tablet.png) |

## The capture screen

The launcher becomes the capture screen: a navigation bar with the title and ⋯
(Open Image, Settings, About airShot), a big round Capture button, and three
segmented controls:

- **Capture**: *Screen* (everything, with the shell's status and navigation
  bars), *App* (the application under airShot, the shell's work area) or
  *Region* (the screen, then the editor opens with the crop tool).
- **Timer**: Off, 3 s, 5 s or 10 s (the delay setting).
- **Then**: Edit, Copy or Save (the after-capture setting; Region always
  edits).

A line below says what the choice will do. Capturing hides every airShot
window (the capture screen and any open editors) first, waits for the shell
to show what was under it (another application, or the home screen) plus
the timer, and reads the screen. Edit opens the editor; Copy and Save bring
the capture screen back with a toast. The shortcuts of the desktop work the
same way while the shell runs. Closing the capture screen quits airShot
(there is no Deskbar icon to come back by); starting airShot again from the
shell's drawer shows it.

## The editor

The screenshot fills the screen, fitted, under a navigation bar with:

- **Capture** (back): closes the editor (with unsaved annotations, a sheet offers Save,
  Don't Save and Cancel)
  and returns to the capture screen;
- the size, or the saved file's name, with • when annotations are unsaved;
- **Undo** and **Redo**;
- the colour dot, which opens and closes the style panel;
- the share button: an action sheet with Copy, Save and Save As, then Delete
  Annotation (when one is selected), Actual Size or Fit to Screen, and New
  Capture.

The tools are segments with airShot's own icons: Select, Arrow, Shapes, Pen,
Highlighter, Text, Counter, Blur and Crop. On a phone they sit in a bar at the
bottom; on a tablet under the top bar. Shapes shows the last shape used;
tapping it again offers Rectangle, Ellipse and Line. The style panel has the
eight colours as finger-sized dots, the line width (Thin, Normal, Thick,
Heavy), the text size (16 to 64), Fill Shapes and Pixelate Blur. It opens
above the bottom tool bar on a phone and below the tool bar on a tablet.

A finger draws with the chosen tool: drag to draw an arrow, line, shape,
stroke, highlight, blur or crop rectangle, in any direction; tap to place
text (the shell's keyboard comes up) or a numbered counter; with Select, drag
an annotation or its handles, or drag on nothing to scroll a screenshot shown
at actual size (in both directions at once). The scroll bars beside the
canvas scroll with a finger whatever the tool.
The screenshot fits the window again when the keyboard, a turn or the style
panel changes the room, unless Actual Size was chosen.

A window narrower than 18 times the Mobile Kit target size (810 px at the
default font) is a phone. The layout follows `FrameResized`.

### Direct touch

In the touch layout the canvas asks the shell for direct touch (Mobile Kit
version 4, `BMobileKit::SetDirectTouch(canvas, true)` in
`CanvasView::SetTouch`), with every tool, Select included: a shell that has
it sends a finger on the canvas as a mouse (press where it lands, moves,
release where it lifts), so the tools run exactly as with a mouse, strokes
and shapes go in any direction, and a long press there neither selects nor
brings up the shell's edit menu. Panning is part of Select: a finger on
nothing scrolls the screenshot (`kDragPan`, which follows the finger
without gliding), and the scroll bars stay outside the direct area. Leaving
the touch layout switches direct touch off again.

### Drawing through an older shell's touch filter

A shell from before direct touch (MobileShell before Mobile Kit 4) ignores
the request, and airShot keeps drawing the way it did:
the shell's touch filter sends a finger that moves as a scroll gesture
(wheel events with `be:wheel_pixel_delta_*` and `be:wheel_phase`) instead of
mouse moves. The canvas (`CanvasTouch.cpp`) presses where the pointer is when
the gesture begins (the touch screen moves the pointer to the finger first),
follows the steps and releases when it ends, so the tools work as with a
mouse. A finger that lifts while moving fast flings, and the filter goes on
sending slowing steps; those are recognised (parallel, shrinking as the
filter's glide decay predicts) and dropped: the canvas applies the steps
three behind, and three gliding steps in a row end the stroke where the
applied ones end. Focusing a text box brings up the keyboard; the zoom stays
as it is until the text is done, so the box is not ended by a refit.

## Testing

Tested in an air/OS x86_64 VM under MobileShell at 720×1280 (phone) and
1280×800 (tablet), with the built application in
`~/config/non-packaged/apps/`: the capture screen and its segments, all
three capture kinds with and without the timer, Edit, Copy (toast) and Save
(toast), the editor's bars, tools, style panel and share sheet, drawing
arrows, shapes, pen strokes and blur with a finger, cropping, text through
the shell keyboard, Undo/Redo, Save and Copy from the editor, and desktop →
mobile → desktop with an editor open. `make check` (host) and the native
`make check-ui`, which now switches both windows to the touch layout and back,
pass.

Direct touch was tested in the same VM under MobileShell built from the
Haiku branch `mobile-direct-touch` (with its `mobile_touch` filter in
`~/config/non-packaged/add-ons/input_server/filters/`): diagonal arrows,
rectangles, pen and highlighter strokes, blur and crop at 720×1280 and
1280×800, moving an arrow diagonally with Select, a diagonal pan at Actual
Size, text and a long press (no edit menu); then the desktop (the mouse as
before), and the stock shell of the image, where the scroll-gesture path
still draws (axis-locked, as before).

## Gaps

- Under a shell without direct touch, the touch filter scrolls along one
  axis when a gesture starts mostly along it (more than twice as far one way
  as the other) and keeps that for the gesture: such a pen stroke or arrow
  stays straight along that axis. A second drag on a shape's handle adjusts
  the other way. Once in that mode a stroke started a fraction of a second
  after the previous one's fling began at the previous stroke's start (the
  pointer had not moved yet when the gesture began).
- At Actual Size, placing text scrolls the screenshot back to its top left
  corner when the keyboard comes up (the canvas lays out again), so the box
  being typed into can be out of view; the text lands where it was tapped.
  Placing text at the fitted size is not affected.
- Pinch to zoom needs multi-touch, which the shell does not deliver; the
  share sheet switches between Fit to Screen and Actual Size.
- *Window* capture with a highlight under the pointer and the region overlay
  are desktop-only: a finger has no hover. *App* and *Region* replace them.
- The Settings window is the desktop one, shown full screen by the shell.
