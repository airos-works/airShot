// Capturing in air/OS Mobile (docs/mobile.md). The shell shows one
// application at a time between its status and navigation bars, so every
// airShot window hides before the screen is read: then the picture is of
// what was under airShot (another application, or the home screen). "App"
// is the shell's work area, where airShot's window was; "Region" opens the
// editor with the crop tool, as a finger cannot hover over the overlay. Copy
// and Save bring the capture screen back with a toast.
#include "App.h"

#include <Path.h>

#include "editor/EditorWindow.h"
#include "ui/MainWindow.h"
#include "ui/Mobile.h"

namespace airshot {

void App::_HideMobileWindows()
{
	fHiddenEditors.clear();
	fMobileArea = BRect();
	for (int32 i = 0; BWindow* window = WindowAt(i); i++) {
		if (!window->Lock())
			continue;
		if (!window->IsHidden()) {
			// Every application window has the work area; the capture
			// screen's is the one to trust.
			if (!fMobileArea.IsValid() || window == fMainWindow)
				fMobileArea = window->Frame();
			if (dynamic_cast<EditorWindow*>(window) != NULL)
				fHiddenEditors.push_back(BMessenger(window));
			window->Hide();
		}
		window->Unlock();
	}
}


void App::_ShowHiddenEditors()
{
	for (BMessenger& messenger : fHiddenEditors) {
		BLooper* looper;
		BWindow* window = dynamic_cast<BWindow*>(messenger.Target(&looper));
		if (window != NULL && window->Lock()) {
			if (window->IsHidden())
				window->Show();
			window->Unlock();
		}
	}
	fHiddenEditors.clear();
}


BBitmap* App::_MobileCrop(BBitmap* screen, float scale)
{
	if (!fMobileArea.IsValid())
		return screen;
	BRect pixels = ScreenCapture::ToPixels(fMobileArea, scale) & screen->Bounds();
	if (!pixels.IsValid())
		return screen;
	BBitmap* cropped = ScreenCapture::Crop(screen, pixels, false);
	return cropped != NULL ? cropped : screen;
}


void App::_MobileDone(const char* text)
{
	_ShowHiddenEditors();
	_ShowMainWindow();
	if (text != NULL && fMainWindow != NULL && fMainWindow->Lock()) {
		BMobileKit::ShowToast(fMainWindow, text);
		fMainWindow->Unlock();
	}
}


void App::_OpenImage()
{
	if (fOpenPanel == NULL) {
		BMessenger target(this);
		fOpenPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE, true);
	}
	fOpenPanel->Show();
}

}  // namespace airshot
