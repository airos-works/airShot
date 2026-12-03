#include "MobileControls.h"

#include <LayoutUtils.h>
#include <Window.h>

#include <math.h>

#include "editor/Palette.h"

namespace airshot {

namespace mk = BMobileKit;


namespace {

void DrawIcon(BView* view, const BBitmap* icon, BRect box, bool enabled)
{
	if (icon == NULL)
		return;
	view->PushState();
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(enabled ? B_PIXEL_ALPHA : B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	if (!enabled)
		view->SetHighColor(0, 0, 0, 90);
	BRect bounds = icon->Bounds();
	BPoint where(floorf((box.left + box.right - bounds.Width()) / 2),
		floorf((box.top + box.bottom - bounds.Height()) / 2));
	view->DrawBitmap(icon, where);
	view->PopState();
}

}  // namespace


void SetPageColors(BView* view, bool secondary)
{
	// The panel colours, which the kit's controls also draw behind
	// themselves outside a bar.
	view->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	view->SetLowUIColor(B_PANEL_BACKGROUND_COLOR);
	view->SetHighUIColor(B_PANEL_TEXT_COLOR, secondary ? B_DISABLED_LABEL_TINT : B_NO_TINT);
}


//	#pragma mark - ShutterButton


ShutterButton::ShutterButton(const char* name, BMessage* message)
	:
	BControl(name, NULL, message, B_WILL_DRAW | B_NAVIGABLE | B_FULL_UPDATE_ON_RESIZE),
	fPressed(false),
	fInside(false)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


float ShutterButton::_Diameter() const
{
	return ceilf(mk::TargetSize() * 3);
}


BSize ShutterButton::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(), BSize(_Diameter(), _Diameter()));
}


BSize ShutterButton::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(), BSize(_Diameter(), _Diameter()));
}


BSize ShutterButton::PreferredSize()
{
	return MinSize();
}


void ShutterButton::Draw(BRect updateRect)
{
	const mk::Skin& skin = mk::CurrentSkin();
	SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	FillRect(updateRect);
	BRect bounds = Bounds();
	float size = fminf(bounds.Width(), bounds.Height()) - 2;
	BRect ring(0, 0, size, size);
	ring.OffsetTo(floorf((bounds.left + bounds.right - size) / 2),
		floorf((bounds.top + bounds.bottom - size) / 2));
	SetDrawingMode(B_OP_ALPHA);
	// A metal ring pressed into the page, then the button in it.
	BRect face = mk::DrawPlate(this, ring, size / 2, skin.controlTop, skin.controlBottom);
	BRect button = face.InsetByCopy(floorf(size * 0.09f), floorf(size * 0.09f));
	bool down = fPressed && fInside;
	SetHighColor(skin.controlBorder);
	FillEllipse(button);
	button.InsetBy(1, 1);
	mk::FillGradient(this, button, down ? skin.pressedTop : skin.selectedTop,
		down ? skin.pressedBottom : skin.selectedBottom, button.Width() / 2);
	// The camera: airShot's full screen icon, in the selected text colour.
	rgb_color text = skin.selectedText;
	if (!IsEnabled())
		text.alpha = 90;
	BBitmap* icon = MakeActionIcon(kIconFullScreen, floorf(button.Width() * 0.42f), &text);
	DrawIcon(this, icon, button, IsEnabled());
	delete icon;
	if (IsFocus() && Window() != NULL && Window()->IsActive()) {
		SetHighColor(ui_color(B_KEYBOARD_NAVIGATION_COLOR));
		StrokeEllipse(ring.InsetByCopy(-1, -1));
	}
}


void ShutterButton::MouseDown(BPoint where)
{
	if (!IsEnabled())
		return;
	fPressed = true;
	fInside = true;
	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS | B_NO_POINTER_HISTORY);
	Invalidate();
}


void ShutterButton::MouseMoved(BPoint where, uint32 transit, const BMessage* drag)
{
	if (!fPressed)
		return;
	bool inside = Bounds().Contains(where);
	if (inside != fInside) {
		fInside = inside;
		Invalidate();
	}
}


void ShutterButton::MouseUp(BPoint where)
{
	bool invoke = fPressed && Bounds().Contains(where);
	fPressed = false;
	Invalidate();
	if (invoke)
		Invoke();
}


//	#pragma mark - IconBarButton


IconBarButton::IconBarButton(const char* name, ActionIcon icon, BMessage* message)
	:
	mk::MetalButton(name, NULL, message, mk::B_PLAIN_BUTTON),
	fIcon(icon),
	fBitmap(NULL),
	fBitmapSize(0)
{
}


IconBarButton::~IconBarButton()
{
	delete fBitmap;
}


void IconBarButton::Draw(BRect updateRect)
{
	mk::MetalButton::Draw(updateRect);
	const mk::Skin& skin = mk::CurrentSkin();
	float size = floorf(mk::ControlHeight() * 0.6f);
	if (fBitmap == NULL || fBitmapSize != size) {
		delete fBitmap;
		rgb_color color = skin.controlText;
		fBitmap = MakeActionIcon(fIcon, size, &color);
		fBitmapSize = size;
	}
	DrawIcon(this, fBitmap, Bounds(), IsEnabled());
}


//	#pragma mark - ColorDotButton


ColorDotButton::ColorDotButton(const char* name, BMessage* message)
	:
	mk::MetalButton(name, NULL, message, mk::B_PLAIN_BUTTON),
	fColor(kPalette[0]),
	fOpen(false)
{
}


void ColorDotButton::SetOpen(bool open)
{
	fOpen = open;
	SetHighlighted(open);
}


void ColorDotButton::SetColor(rgb_color color)
{
	fColor = color;
	Invalidate();
}


void ColorDotButton::Draw(BRect updateRect)
{
	mk::MetalButton::Draw(updateRect);
	const mk::Skin& skin = mk::CurrentSkin();
	BRect bounds = Bounds();
	float radius = floorf(mk::ControlHeight() * 0.27f);
	BPoint center(floorf((bounds.left + bounds.right) / 2) + 0.5f,
		floorf((bounds.top + bounds.bottom) / 2) + 0.5f);
	PushState();
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	SetHighColor(skin.controlEmboss);
	FillEllipse(center + BPoint(0, 1), radius + 2, radius + 2);
	SetHighColor(fOpen ? skin.displayActive : skin.controlText);
	SetPenSize(2);
	StrokeEllipse(center, radius + 1, radius + 1);
	SetHighColor(fColor);
	FillEllipse(center, radius - 1, radius - 1);
	PopState();
}


//	#pragma mark - ToolSegments


ToolSegments::ToolSegments(const char* name, uint32 command)
	:
	mk::SegmentedControl(name, NULL),
	fCommand(command),
	fIconSize(0)
{
}


ToolSegments::~ToolSegments()
{
	_ClearIcons();
}


void ToolSegments::_ClearIcons()
{
	for (BBitmap* icon : fIcons)
		delete icon;
	for (BBitmap* icon : fSelectedIcons)
		delete icon;
	fIcons.clear();
	fSelectedIcons.clear();
}


void ToolSegments::AddTool(Tool tool)
{
	BMessage* message = new BMessage(fCommand);
	message->AddInt32("tool", tool);
	AddSegment("", mk::B_GLYPH_NONE, message);
	fTools.push_back(tool);
	_ClearIcons();
}


void ToolSegments::SetSegmentTool(int32 index, Tool tool)
{
	if (index < 0 || index >= (int32)fTools.size())
		return;
	fTools[index] = tool;
	_ClearIcons();
	Invalidate();
}


int32 ToolSegments::IndexOfTool(Tool tool) const
{
	for (size_t i = 0; i < fTools.size(); i++) {
		if (fTools[i] == tool)
			return (int32)i;
	}
	return -1;
}


BSize ToolSegments::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(ceilf(mk::TargetSize()) * fTools.size(), mk::TargetSize()));
}


BSize ToolSegments::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(ceilf(mk::TargetSize() * 1.5f) * fTools.size(), mk::TargetSize()));
}


BSize ToolSegments::PreferredSize()
{
	return BLayoutUtils::ComposeSize(ExplicitPreferredSize(),
		BSize(ceilf(mk::TargetSize() * 1.4f) * fTools.size(), mk::TargetSize()));
}


void ToolSegments::Draw(BRect updateRect)
{
	mk::SegmentedControl::Draw(updateRect);
	if (fTools.empty())
		return;
	const mk::Skin& skin = mk::CurrentSkin();
	float size = floorf(mk::ControlHeight() * 0.6f);
	if (fIcons.size() != fTools.size() || fIconSize != size) {
		_ClearIcons();
		rgb_color normal = skin.controlText;
		rgb_color selected = skin.selectedText;
		for (Tool tool : fTools) {
			fIcons.push_back(MakeToolIcon(tool, size, &normal));
			fSelectedIcons.push_back(MakeToolIcon(tool, size, &selected));
		}
		fIconSize = size;
	}
	// The segments share the face equally, as the kit lays them out.
	BRect face = mk::VisibleRect(Bounds()).InsetByCopy(1, 1);
	float width = (face.Width() + 1) / fTools.size();
	for (size_t i = 0; i < fTools.size(); i++) {
		BRect segment(face.left + width * i, face.top, face.left + width * (i + 1) - 1,
			face.bottom);
		bool chosen = (int32)i == Value();
		DrawIcon(this, chosen ? fSelectedIcons[i] : fIcons[i], segment, IsEnabled());
	}
}


//	#pragma mark - SwatchRow


SwatchRow::SwatchRow(const char* name, BMessage* message)
	:
	BControl(name, NULL, message, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSelected(0)
{
	SetViewColor(B_TRANSPARENT_COLOR);
}


float SwatchRow::_Cell() const
{
	return ceilf(mk::TargetSize());
}


void SwatchRow::SetSelected(int32 index)
{
	fSelected = index;
	Invalidate();
}


BSize SwatchRow::MinSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMinSize(),
		BSize(_Cell() * kPaletteSize, _Cell()));
}


BSize SwatchRow::MaxSize()
{
	return BLayoutUtils::ComposeSize(ExplicitMaxSize(),
		BSize(_Cell() * kPaletteSize * 1.6f, _Cell()));
}


BSize SwatchRow::PreferredSize()
{
	return MinSize();
}


BPoint SwatchRow::_Center(int32 index) const
{
	BRect bounds = Bounds();
	float cell = (bounds.Width() + 1) / kPaletteSize;
	return BPoint(floorf(bounds.left + cell * index + cell / 2) + 0.5f,
		floorf((bounds.top + bounds.bottom) / 2) + 0.5f);
}


void SwatchRow::Draw(BRect updateRect)
{
	const mk::Skin& skin = mk::CurrentSkin();
	mk::FillBarBehind(this, updateRect);
	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	float radius = floorf(_Cell() * 0.3f);
	for (int32 i = 0; i < kPaletteSize; i++) {
		BPoint center = _Center(i);
		if (i == fSelected) {
			SetPenSize(3);
			SetHighColor(skin.displayActive);
			StrokeEllipse(center, radius + 4, radius + 4);
			SetPenSize(1);
		}
		SetHighColor(skin.controlEmboss);
		FillEllipse(center + BPoint(0, 1), radius + 1, radius + 1);
		SetHighColor(skin.controlBorder);
		FillEllipse(center, radius + 1, radius + 1);
		SetHighColor(kPalette[i]);
		FillEllipse(center, radius, radius);
	}
}


void SwatchRow::MouseUp(BPoint where)
{
	BRect bounds = Bounds();
	if (!bounds.Contains(where))
		return;
	float cell = (bounds.Width() + 1) / kPaletteSize;
	int32 index = (int32)((where.x - bounds.left) / cell);
	if (index < 0 || index >= kPaletteSize)
		return;
	SetSelected(index);
	BMessage message(*Message());
	message.AddInt32("index", index);
	Invoke(&message);
}

}  // namespace airshot
