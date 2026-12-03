// The editor's touch presentation in air/OS Mobile: the screenshot fitted
// to the screen under a metal bar (Capture, the size or file name,
// Undo/Redo, the colour and the share sheet), the tools as segments (at the
// bottom on a phone, under the bar on a tablet) and a style panel with the
// colours, the line width, the text size, Fill and Pixelate.
// docs/mobile.md has the details.
#include "EditorWindow.h"

#include <Application.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <ScrollView.h>
#include <ToolBar.h>

#include <math.h>

#include "EditorMessages.h"
#include "Messages.h"
#include "Palette.h"
#include "ui/Mobile.h"
#include "ui/MobileControls.h"

namespace airshot {

namespace mk = BMobileKit;

namespace {

constexpr uint32 kMsgMobileBack = 'MeBk';
constexpr uint32 kMsgMobileTool = 'MeTl';
constexpr uint32 kMsgMobileShape = 'MeSh';
constexpr uint32 kMsgMobileStyle = 'MeSt';
constexpr uint32 kMsgMobileShare = 'MeSr';
constexpr uint32 kMsgMobileWidth = 'MeWd';
constexpr uint32 kMsgMobileFont = 'MeFn';
constexpr uint32 kMsgMobileActual = 'MeAc';
constexpr uint32 kMsgMobileFit = 'MeFt';
constexpr uint32 kMsgMobileSaveClose = 'MeSC';
constexpr uint32 kMsgMobileDiscard = 'MeDc';

const char* kWidthNames[] = {"Thin", "Normal", "Thick", "Heavy"};

// The tool bar: the shapes share one segment, which shows the last one.
const Tool kMobileTools[] = {kToolSelect, kToolArrow, kToolRectangle, kToolPen,
	kToolHighlighter, kToolText, kToolCounter, kToolBlur, kToolCrop};
const int32 kMobileToolCount = sizeof(kMobileTools) / sizeof(kMobileTools[0]);
const int32 kShapeSegment = 2;


// Show() and Hide() nest; this only changes the view's own state.
void SetVisible(BView* view, bool visible)
{
	if (visible == view->IsHidden(view)) {
		if (visible)
			view->Show();
		else
			view->Hide();
	}
}


bool IsShape(Tool tool)
{
	return tool == kToolRectangle || tool == kToolEllipse || tool == kToolLine;
}


// A phone's width: under 18 touch targets, as the brief says (a
// 720-pixel portrait screen), with the tools at the bottom.
bool PhoneWidth(float width)
{
	return width < mk::TargetSize() * 18;
}


mk::MetalBar* Row(const char* name)
{
	mk::MetalBar* bar = new mk::MetalBar(name, mk::B_MOBILE_BOTTOM_BAR);
	return bar;
}


mk::TitleView* RowLabel(const char* name, const char* text)
{
	mk::TitleView* label = new mk::TitleView(name, text);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size());
	float width = ceilf(font.StringWidth(text) + be_plain_font->Size() * 1.5f);
	label->SetExplicitSize(BSize(width, mk::TargetSize()));
	return label;
}

}  // namespace


void EditorWindow::_BuildMobile()
{
	BGroupLayout* root = dynamic_cast<BGroupLayout*>(GetLayout());
	if (root == NULL)
		return;
	fStatusItem = root->ItemAt(root->CountItems() - 1);

	// The top bar.
	mk::MetalBar* top = new mk::MetalBar("mobile-top", mk::B_MOBILE_TOP_BAR);
	mk::MetalButton* back = new mk::MetalButton("mobile-back", "Capture",
		new BMessage(kMsgMobileBack), mk::B_BACK_BUTTON);
	fMobileTitle = new mk::TitleView("mobile-title", "airShot");
	fMobileUndo = new IconBarButton("mobile-undo", kIconUndo, new BMessage(kMsgUndo));
	fMobileRedo = new IconBarButton("mobile-redo", kIconRedo, new BMessage(kMsgRedo));
	fMobileColor = new ColorDotButton("mobile-color", new BMessage(kMsgMobileStyle));
	mk::MetalButton* share = new mk::MetalButton("mobile-share", NULL,
		new BMessage(kMsgMobileShare), mk::B_PLAIN_BUTTON, mk::B_GLYPH_ACTION);
	BLayoutBuilder::Group<>(top->GroupLayout())
		.Add(back)
		.Add(fMobileTitle, 1)
		.Add(fMobileUndo)
		.Add(fMobileRedo)
		.Add(fMobileColor)
		.Add(share);
	fMobileTop = top;

	// The tools.
	mk::MetalBar* tools = new mk::MetalBar("mobile-tools", mk::B_MOBILE_BOTTOM_BAR);
	fMobileTools = new ToolSegments("mobile-tool-segments", kMsgMobileTool);
	for (int32 i = 0; i < kMobileToolCount; i++)
		fMobileTools->AddTool(kMobileTools[i]);
	fMobileTools->SetExplicitAlignment(BAlignment(B_ALIGN_HORIZONTAL_CENTER,
		B_ALIGN_VERTICAL_CENTER));
	tools->GroupLayout()->AddView(fMobileTools);
	fMobileToolBar = tools;

	// The style panel: rows of the colours, the width, the text size and
	// the options.
	fMobileSwatches = new SwatchRow("mobile-swatches", new BMessage(kMsgColor));
	fMobileWidth = new mk::SegmentedControl("mobile-width", new BMessage(kMsgMobileWidth));
	for (int32 i = 0; i < kStrokeWidthCount; i++)
		fMobileWidth->AddSegment(kWidthNames[i]);
	fMobileFont = new mk::SegmentedControl("mobile-font", new BMessage(kMsgMobileFont));
	for (int32 i = 0; i < kFontSizeCount; i++) {
		BString label;
		label << (int)kFontSizes[i];
		fMobileFont->AddSegment(label.String());
	}
	fMobileWidth->SetExplicitMaxSize(BSize(mk::TargetSize() * 10, B_SIZE_UNSET));
	fMobileFont->SetExplicitMaxSize(BSize(mk::TargetSize() * 10, B_SIZE_UNSET));
	fMobileFill = new mk::MetalButton("mobile-fill", "Fill Shapes",
		new BMessage(kMsgToggleFill));
	fMobilePixelate = new mk::MetalButton("mobile-pixelate", "Pixelate Blur",
		new BMessage(kMsgTogglePixelate));

	mk::MetalBar* colors = Row("mobile-colors-row");
	BLayoutBuilder::Group<>(colors->GroupLayout())
		.AddGlue()
		.Add(fMobileSwatches, 100)
		.AddGlue();
	mk::MetalBar* width = Row("mobile-width-row");
	BLayoutBuilder::Group<>(width->GroupLayout())
		.AddGlue(0)
		.Add(RowLabel("mobile-width-label", "Width"))
		.Add(fMobileWidth, 100)
		.AddGlue(0);
	mk::MetalBar* font = Row("mobile-font-row");
	BLayoutBuilder::Group<>(font->GroupLayout())
		.AddGlue(0)
		.Add(RowLabel("mobile-font-label", "Text"))
		.Add(fMobileFont, 100)
		.AddGlue(0);
	mk::MetalBar* options = Row("mobile-options-row");
	BLayoutBuilder::Group<>(options->GroupLayout())
		.AddGlue()
		.Add(fMobileFill)
		.Add(fMobilePixelate)
		.AddGlue();
	BGroupView* style = new BGroupView("mobile-style", B_VERTICAL, 0);
	BLayoutBuilder::Group<>(style)
		.Add(colors)
		.Add(width)
		.Add(font)
		.Add(options);
	fMobileStyle = style;

	root->AddView(0, fMobileTop);
	root->AddView(fMobileStyle);
	root->AddView(fMobileToolBar);
	fMobileTop->Hide();
	fMobileStyle->Hide();
	fMobileToolBar->Hide();
}


void EditorWindow::_SetMobileView(bool mobile)
{
	if (fMobileTop == NULL || mobile == fMobile)
		return;
	fMobile = mobile;
	SetVisible(fMenuBar, !mobile);
	SetVisible(fToolBar, !mobile);
	SetVisible(fStyleBar, !mobile);
	if (fStatusItem != NULL)
		fStatusItem->SetVisible(!mobile);
	SetVisible(fMobileTop, mobile);
	SetVisible(fMobileToolBar, mobile);
	SetVisible(fMobileStyle, mobile && fMobileStyleOpen);
	fCanvas->SetTouch(mobile);
	// The canvas has no size of its own: a view without one asks for its
	// frame, which in the shell is the whole screen and would keep the
	// window from shrinking above the keyboard (and, back on the desktop,
	// below the screen). Touch sizes while mobile, the desktop's after.
	if (mobile) {
		fDesktopCanvasMin = fCanvas->MinSize();
		fDesktopCanvasPreferred = fCanvas->PreferredSize();
		fCanvas->SetExplicitMinSize(BSize(mk::TargetSize() * 3, mk::TargetSize() * 3));
		fCanvas->SetExplicitPreferredSize(BSize(mk::TargetSize() * 6, mk::TargetSize() * 6));
	} else {
		fCanvas->SetExplicitMinSize(fDesktopCanvasMin);
		fCanvas->SetExplicitPreferredSize(fDesktopCanvasPreferred);
	}
	if (mobile) {
		// The shell sizes the window to its work area.
		SetFlags(Flags() & ~B_AUTO_UPDATE_SIZE_LIMITS);
		SetSizeLimits(mk::TargetSize() * 6, 100000, mk::TargetSize() * 6, 100000);
		fMobileCompact = !PhoneWidth(Bounds().Width());
		_LayoutMobile();
		fMobileFitted = true;
		PostMessage(kMsgZoomFit);
	} else {
		SetFlags(Flags() | B_AUTO_UPDATE_SIZE_LIMITS);
		SetSizeLimits(0, 100000, 0, 100000);
		GetLayout()->InvalidateLayout(true);
		PostMessage(kMsgZoomFit);
	}
	_UpdateMobile();
}


void EditorWindow::_LayoutMobile()
{
	if (!fMobile)
		return;
	bool compact = PhoneWidth(Bounds().Width());
	BGroupLayout* root = dynamic_cast<BGroupLayout*>(GetLayout());
	if (root == NULL)
		return;
	if (compact != fMobileCompact) {
		fMobileCompact = compact;
		// Phone: the canvas, the style panel, the tools at the bottom.
		// Tablet: the tools under the top bar, then the style panel.
		root->RemoveView(fMobileToolBar);
		root->RemoveView(fMobileStyle);
		BView* scroll = fCanvas->Parent();
		int32 canvas = root->IndexOfView(scroll);
		if (compact) {
			root->AddView(canvas + 1, fMobileStyle);
			root->AddView(canvas + 2, fMobileToolBar);
		} else {
			root->AddView(canvas, fMobileToolBar);
			root->AddView(canvas + 1, fMobileStyle);
		}
	}
	SetVisible(fMobileStyle, fMobileStyleOpen);
	fMobileColor->SetOpen(fMobileStyleOpen);
}


void EditorWindow::_UpdateMobile()
{
	if (fMobileTop == NULL || !fMobile)
		return;
	BRect bounds = fCanvas->ImageBounds();
	BString title;
	if (fSavedPath.InitCheck() == B_OK)
		title = fSavedPath.Leaf();
	else
		title << (int)bounds.Width() + 1 << " \xc3\x97 " << (int)bounds.Height() + 1;
	if (fCanvas->IsDirty() && fCanvas->CountAnnotations() > 0)
		title << " \xe2\x80\xa2";
	fMobileTitle->SetTitle(title.String());
	fMobileUndo->SetEnabled(fCanvas->CanUndo());
	fMobileRedo->SetEnabled(fCanvas->CanRedo());
	fMobileColor->SetColor(kPalette[fColorIndex]);
	fMobileSwatches->SetSelected(fColorIndex);

	Tool tool = fCanvas->CurrentTool();
	if (IsShape(tool) && tool != fMobileShape) {
		fMobileShape = tool;
		fMobileTools->SetSegmentTool(kShapeSegment, tool);
	}
	fMobileTools->Select(IsShape(tool) ? kShapeSegment
		: fMobileTools->IndexOfTool(tool));

	const Style& style = fCanvas->CurrentStyle();
	int32 width = -1;
	for (int32 i = 0; i < kStrokeWidthCount; i++) {
		if (fabsf(kStrokeWidths[i] - style.strokeWidth) < 0.5f)
			width = i;
	}
	fMobileWidth->Select(width);
	int32 font = -1;
	for (int32 i = 0; i < kFontSizeCount; i++) {
		if (fabsf(kFontSizes[i] - style.fontSize) < 0.5f)
			font = i;
	}
	fMobileFont->Select(font);
	fMobileFill->SetHighlighted(style.filled);
	fMobilePixelate->SetHighlighted(style.pixelate);
}


void EditorWindow::FrameResized(float width, float height)
{
	BWindow::FrameResized(width, height);
	if (!fMobile)
		return;
	_LayoutMobile();
	// The keyboard, a turn or the style panel changed the room: the
	// screenshot fits it again, unless it was zoomed to its actual size.
	// Not while typing: the keyboard came up for the text, and zooming
	// would end it.
	if (fMobileFitted && !fCanvas->IsEditingText())
		PostMessage(kMsgZoomFit);
}


void EditorWindow::_MobileAskToSave()
{
	// The desktop's alert, as a sheet: closing asked first.
	mk::ActionSheet* sheet = new mk::ActionSheet(this,
		"Close without saving the annotated screenshot?");
	sheet->AddAction("Save", BMessage(kMsgMobileSaveClose));
	sheet->AddAction("Don't Save", BMessage(kMsgMobileDiscard), mk::B_ACTION_DESTRUCTIVE);
	sheet->Open();
}


void EditorWindow::_MobileNotify(const char* text)
{
	mk::ShowToast(this, text);
}


bool EditorWindow::_MobileMessage(BMessage* message)
{
	switch (message->what) {
		case mk::B_MOBILE_VIEW_CHANGED:
			_SetMobileView(message->GetBool("mobile", false));
			return true;

		case kMsgMobileBack:
			PostMessage(B_QUIT_REQUESTED);
			return true;

		case kMsgMobileTool:
		{
			Tool tool = (Tool)message->GetInt32("tool", kToolSelect);
			if (IsShape(tool)) {
				if (IsShape(fCanvas->CurrentTool())) {
					// The shape segment again: which shape.
					mk::ActionSheet* sheet = new mk::ActionSheet(this, "Shape");
					const Tool shapes[] = {kToolRectangle, kToolEllipse, kToolLine};
					for (Tool shape : shapes) {
						BMessage choose(kMsgMobileShape);
						choose.AddInt32("tool", shape);
						BString label(ToolName(shape));
						if (shape == fCanvas->CurrentTool())
							label.Prepend("\xe2\x9c\x93 ");
						sheet->AddAction(label.String(), choose);
					}
					sheet->Open();
					_UpdateMobile();
					return true;
				}
				tool = fMobileShape;
			}
			_SetTool(tool);
			return true;
		}

		case kMsgMobileShape:
			_SetTool((Tool)message->GetInt32("tool", kToolRectangle));
			return true;

		case kMsgMobileStyle:
			fMobileStyleOpen = !fMobileStyleOpen;
			_LayoutMobile();
			if (fMobileFitted) {
				// The panel takes room from the screenshot.
				Layout(false);
				fCanvas->ZoomToFit();
				_UpdateStatus();
			}
			return true;

		case kMsgMobileWidth:
		case kMsgMobileFont:
		{
			// The desktop pop-up menus hold the choice; the touch segments
			// mark it there.
			BMenuField* field = message->what == kMsgMobileWidth ? fWidthField : fFontField;
			BMenuItem* item = field->Menu()->ItemAt(message->GetInt32("index", -1));
			if (item != NULL) {
				item->SetMarked(true);
				_ApplyStyle();
			}
			return true;
		}

		case kMsgMobileShare:
		{
			fCanvas->CommitText();
			mk::ActionSheet* sheet = new mk::ActionSheet(this, NULL);
			sheet->AddActivity("Copy", mk::B_GLYPH_PAGES, BMessage(kMsgCopy));
			sheet->AddActivity("Save", mk::B_GLYPH_DOWNLOAD, BMessage(kMsgSave));
			sheet->AddActivity("Save As", mk::B_GLYPH_FOLDER, BMessage(kMsgSaveAs));
			if (fCanvas->HasSelection()) {
				sheet->AddAction("Delete Annotation", BMessage(kMsgDelete),
					mk::B_ACTION_DESTRUCTIVE);
			}
			if (fMobileFitted)
				sheet->AddAction("Actual Size", BMessage(kMsgMobileActual));
			else
				sheet->AddAction("Fit to Screen", BMessage(kMsgMobileFit));
			sheet->AddAction("New Capture", BMessage(kMsgMobileBack));
			sheet->Open();
			return true;
		}

		case kMsgMobileSaveClose:
			_QuickSave();
			if (!fCanvas->IsDirty())
				PostMessage(B_QUIT_REQUESTED);
			return true;

		case kMsgMobileDiscard:
			fCanvas->SetClean();
			PostMessage(B_QUIT_REQUESTED);
			return true;

		case kMsgMobileActual:
			fMobileFitted = false;
			fCanvas->SetZoom(fCanvas->ActualZoom());
			_UpdateStatus();
			return true;

		case kMsgMobileFit:
			fMobileFitted = true;
			fCanvas->ZoomToFit();
			_UpdateStatus();
			return true;

		default:
			return false;
	}
}

}  // namespace airshot
