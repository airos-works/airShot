// Touch controls for airShot's mobile layouts (docs/mobile.md), drawn in the
// Mobile Kit's metal look: the capture screen's shutter button, bar buttons
// with airShot's own icons, the tool bar and the colour swatches.
#pragma once
#include <Bitmap.h>
#include <Control.h>

#include <vector>

#include "editor/ToolIcons.h"
#include "ui/Mobile.h"

namespace airshot {

// A page of the touch layout: the panel colours, as the kit's controls use.
void SetPageColors(BView* view, bool secondary = false);


// The big round Capture button.
class ShutterButton : public BControl {
public:
								ShutterButton(const char* name, BMessage* message);

	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit, const BMessage* drag);
	virtual	void				MouseUp(BPoint where);

private:
			float				_Diameter() const;

			bool				fPressed;
			bool				fInside;
};


// A plain bar button showing one of airShot's action icons.
class IconBarButton : public BMobileKit::MetalButton {
public:
								IconBarButton(const char* name, ActionIcon icon,
									BMessage* message);
	virtual						~IconBarButton();

	virtual	void				Draw(BRect updateRect);

private:
			ActionIcon			fIcon;
			BBitmap*			fBitmap;
			float				fBitmapSize;
};


// A plain bar button showing the annotation colour as a dot.
class ColorDotButton : public BMobileKit::MetalButton {
public:
								ColorDotButton(const char* name, BMessage* message);

			void				SetColor(rgb_color color);
			void				SetOpen(bool open);
	virtual	void				Draw(BRect updateRect);

private:
			rgb_color			fColor;
			bool				fOpen;
};


// The tools as segments with airShot's icons. Each segment's message
// carries "tool".
class ToolSegments : public BMobileKit::SegmentedControl {
public:
								ToolSegments(const char* name, uint32 command);
	virtual						~ToolSegments();

			void				AddTool(Tool tool);
			void				SetSegmentTool(int32 index, Tool tool);
			int32				IndexOfTool(Tool tool) const;
	// An icon needs less room than a word: a touch target per tool, so
	// nine fit a phone at large fonts too.
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();
	virtual	void				Draw(BRect updateRect);

private:
			void				_ClearIcons();

			uint32				fCommand;
			std::vector<Tool>	fTools;
			std::vector<BBitmap*> fIcons;
			std::vector<BBitmap*> fSelectedIcons;
			float				fIconSize;
};


// The palette as finger-sized dots; the chosen one wears a ring. Sends
// its message with "index".
class SwatchRow : public BControl {
public:
								SwatchRow(const char* name, BMessage* message);

			void				SetSelected(int32 index);
			int32				Selected() const { return fSelected; }
	virtual	BSize				MinSize();
	virtual	BSize				MaxSize();
	virtual	BSize				PreferredSize();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseUp(BPoint where);

private:
			BPoint				_Center(int32 index) const;
			float				_Cell() const;

			int32				fSelected;
};

}  // namespace airshot
