// The launcher window's touch presentation in air/OS Mobile: the capture
// screen. A metal bar with the title and ⋯ (Open Image, Settings, About),
// the big Capture button, and segments for what to capture, the timer and
// what happens next. docs/mobile.md has the details.
#include "MainWindow.h"

#include <Application.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <StringView.h>

#include <math.h>

#include "Messages.h"
#include "ui/Mobile.h"
#include "ui/MobileControls.h"

namespace airshot {

namespace mk = BMobileKit;

namespace {

constexpr uint32 kMsgMobileMore = 'MbMr';
constexpr uint32 kMsgMobileKind = 'MbKn';
constexpr uint32 kMsgMobileDelay = 'MbDl';
constexpr uint32 kMsgMobileAfter = 'MbAf';
constexpr uint32 kMsgMobileShutter = 'MbSh';

const int32 kMobileDelays[] = {0, 3, 5, 10};
const char* kMobileDelayLabels[] = {"Off", "3 s", "5 s", "10 s"};
const int32 kMobileDelayCount = 4;


BStringView* SectionLabel(const char* name, const char* text)
{
	BStringView* label = new BStringView(name, text);
	BFont font(be_bold_font);
	font.SetSize(be_plain_font->Size());
	label->SetFont(&font);
	SetPageColors(label, true);
	label->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return label;
}


// The page: the panel colour, its column of controls no wider than a
// phone's.
class CapturePage : public BGroupView {
public:
	CapturePage()
		:
		BGroupView("mobile-capture", B_VERTICAL, 0)
	{
		SetPageColors(this);
	}
};

}  // namespace


void MainWindow::_BuildMobile()
{
	mk::MetalBar* top = new mk::MetalBar("mobile-top", mk::B_MOBILE_TOP_BAR);
	mk::MetalButton* more = new mk::MetalButton("mobile-more", NULL,
		new BMessage(kMsgMobileMore), mk::B_PLAIN_BUTTON, mk::B_GLYPH_MORE);
	// The title stays centred: an empty button's width on the left.
	BView* balance = new BView("mobile-balance", 0);
	balance->SetExplicitSize(BSize(more->MinSize().width, 1));
	balance->SetViewColor(B_TRANSPARENT_COLOR);
	BLayoutBuilder::Group<>(top->GroupLayout())
		.Add(balance)
		.Add(new mk::TitleView("mobile-title", "airShot"), 1)
		.Add(more);

	ShutterButton* shutter = new ShutterButton("mobile-shutter",
		new BMessage(kMsgMobileShutter));
	BStringView* caption = new BStringView("mobile-caption", "Capture");
	BFont big(be_bold_font);
	big.SetSize(roundf(be_plain_font->Size() * 1.5f));
	caption->SetFont(&big);
	caption->SetAlignment(B_ALIGN_CENTER);
	caption->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	SetPageColors(caption);

	fMobileKindControl = new mk::SegmentedControl("mobile-kind", new BMessage(kMsgMobileKind));
	fMobileKindControl->AddSegment("Screen");
	fMobileKindControl->AddSegment("App");
	fMobileKindControl->AddSegment("Region");
	fMobileDelay = new mk::SegmentedControl("mobile-delay", new BMessage(kMsgMobileDelay));
	for (int32 i = 0; i < kMobileDelayCount; i++)
		fMobileDelay->AddSegment(kMobileDelayLabels[i]);
	fMobileAfter = new mk::SegmentedControl("mobile-after", new BMessage(kMsgMobileAfter));
	fMobileAfter->AddSegment("Edit");
	fMobileAfter->AddSegment("Copy");
	fMobileAfter->AddSegment("Save");
	for (BView* control : {(BView*)fMobileKindControl, (BView*)fMobileDelay, (BView*)fMobileAfter})
		control->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fMobileHint = new BStringView("mobile-hint", "");
	fMobileHint->SetAlignment(B_ALIGN_CENTER);
	fMobileHint->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	SetPageColors(fMobileHint, true);

	float spacing = ceilf(mk::TargetSize() * 0.3f);
	BGroupView* column = new BGroupView("mobile-column", B_VERTICAL, ceilf(spacing / 2));
	SetPageColors(column);
	column->SetExplicitMaxSize(BSize(ceilf(mk::TargetSize() * 13), B_SIZE_UNSET));
	BLayoutBuilder::Group<>(column)
		.Add(SectionLabel("mobile-kind-label", "Capture"))
		.Add(fMobileKindControl)
		.AddStrut(spacing)
		.Add(SectionLabel("mobile-delay-label", "Timer"))
		.Add(fMobileDelay)
		.AddStrut(spacing)
		.Add(SectionLabel("mobile-after-label", "Then"))
		.Add(fMobileAfter)
		.AddStrut(spacing)
		.Add(fMobileHint);

	CapturePage* page = new CapturePage();
	BLayoutBuilder::Group<>(page)
		.SetInsets(spacing, spacing * 2, spacing, spacing * 2)
		.AddGlue(1)
		.AddGroup(B_HORIZONTAL, 0)
			.AddGlue()
			.Add(shutter)
			.AddGlue()
		.End()
		.AddStrut(spacing / 2)
		.Add(caption)
		.AddStrut(spacing * 3)
		.AddGroup(B_HORIZONTAL, 0)
			.AddGlue()
			.Add(column, 100)
			.AddGlue()
		.End()
		.AddGlue(2);

	fMobileBody = new BGroupView("mobile-body", B_VERTICAL, 0);
	BLayoutBuilder::Group<>(static_cast<BGroupView*>(fMobileBody))
		.Add(top)
		.Add(page, 1);
	GetLayout()->AddView(fMobileBody);
	fMobileBody->Hide();
}


void MainWindow::_SetMobileView(bool mobile)
{
	if (fMobileBody == NULL || mobile == fMobile)
		return;
	fMobile = mobile;
	BLayout* layout = GetLayout();
	// The menu bar and the desktop launcher (the first two items) or the
	// capture screen.
	for (int32 i = 0; i < 2 && i < layout->CountItems(); i++)
		layout->ItemAt(i)->SetVisible(!mobile);
	if (mobile) {
		fMobileBody->Show();
		// The shell sizes the window to its work area.
		SetFlags(Flags() & ~(B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_RESIZABLE | B_NOT_ZOOMABLE));
		SetSizeLimits(mk::TargetSize() * 6, 100000, mk::TargetSize() * 6, 100000);
	} else {
		fMobileBody->Hide();
		SetFlags(Flags() | B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_RESIZABLE | B_NOT_ZOOMABLE);
		SetSizeLimits(0, 100000, 0, 100000);
		layout->InvalidateLayout(true);
		// Back to the size the launcher's layout asks for.
		BSize size = layout->PreferredSize();
		ResizeTo(size.width, size.height);
	}
	_UpdateMobile();
	BMessage state(kMsgMobileState);
	state.AddBool("mobile", mobile);
	be_app->PostMessage(&state);
}


void MainWindow::_UpdateMobile()
{
	if (fMobileBody == NULL)
		return;
	fMobileKindControl->Select(fMobileKind);
	int32 delay = -1;
	for (int32 i = 0; i < kMobileDelayCount; i++) {
		if (kMobileDelays[i] == fSettings.delaySeconds
			|| (i == 0 && fSettings.delaySeconds <= 0))
			delay = i;
	}
	fMobileDelay->Select(delay);
	int32 after = fSettings.afterCapture;
	fMobileAfter->Select(after >= kAfterOpenEditor && after <= kAfterSave ? after : 0);
	const char* hint;
	switch (fMobileKind) {
		case kCaptureWindow:
			hint = "The app under airShot, without the shell's bars.";
			break;
		case kCaptureRegion:
			hint = "The screen, then crop the part you want.";
			break;
		default:
			hint = "The whole screen, with the shell's bars.";
			break;
	}
	BString text(hint);
	if (fSettings.delaySeconds > 0)
		text << " airShot hides for " << fSettings.delaySeconds << " s first.";
	fMobileHint->SetText(text.String());
}


bool MainWindow::_MobileMessage(BMessage* message)
{
	switch (message->what) {
		case mk::B_MOBILE_VIEW_CHANGED:
			_SetMobileView(message->GetBool("mobile", false));
			return true;

		case kMsgMobileKind:
			fMobileKind = message->GetInt32("index", kCaptureFull);
			if (fMobileKind == kCaptureRegion && fSettings.afterCapture != kAfterOpenEditor) {
				// A region is cropped in the editor.
				BMessage changed(kMsgSettingsChanged);
				changed.AddInt32("after_capture", kAfterOpenEditor);
				be_app->PostMessage(&changed);
				fSettings.afterCapture = kAfterOpenEditor;
			}
			_UpdateMobile();
			return true;

		case kMsgMobileDelay:
		{
			int32 index = message->GetInt32("index", 0);
			if (index < 0 || index >= kMobileDelayCount)
				return true;
			fSettings.delaySeconds = kMobileDelays[index];
			BMessage changed(kMsgSettingsChanged);
			changed.AddInt32("delay_seconds", fSettings.delaySeconds);
			be_app->PostMessage(&changed);
			_UpdateMobile();
			return true;
		}

		case kMsgMobileAfter:
		{
			int32 index = message->GetInt32("index", 0);
			fSettings.afterCapture = index;
			if (index != kAfterOpenEditor && fMobileKind == kCaptureRegion)
				fMobileKind = kCaptureFull;
			BMessage changed(kMsgSettingsChanged);
			changed.AddInt32("after_capture", index);
			be_app->PostMessage(&changed);
			_UpdateMobile();
			return true;
		}

		case kMsgMobileShutter:
		{
			BMessage capture(kMsgMobileCapture);
			capture.AddInt32("kind", fMobileKind);
			be_app->PostMessage(&capture);
			return true;
		}

		case kMsgMobileMore:
		{
			mk::ActionSheet* sheet = new mk::ActionSheet(this, NULL);
			sheet->AddActivity("Open Image", mk::B_GLYPH_FOLDER, BMessage(kMsgOpenImage));
			sheet->AddActivity("Settings", mk::B_GLYPH_MORE, BMessage(kMsgShowSettings));
			sheet->AddAction("About airShot", BMessage(B_ABOUT_REQUESTED));
			sheet->Open();
			return true;
		}

		case kMsgOpenImage:
			be_app->PostMessage(message);
			return true;

		default:
			return false;
	}
}

}  // namespace airshot
