// The annotation editor: toolbar, canvas, menus, saving and copying.
#pragma once
#include <FilePanel.h>
#include <LayoutItem.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Path.h>
#include <StringView.h>
#include <Window.h>

#include "CanvasView.h"
#include "Settings.h"

namespace BPrivate {
	class BToolBar;
}

namespace BMobileKit {
	class MetalButton;
	class SegmentedControl;
	class TitleView;
}

namespace airshot {

class ColorSwatchView;
class ColorDotButton;
class IconBarButton;
class SwatchRow;
class ToolSegments;

class EditorWindow : public BWindow {
public:
	// pixelScale: image pixels per screen coordinate unit (see CanvasView).
								EditorWindow(BBitmap* bitmap, const Settings& settings,
									float pixelScale = 1);
	virtual						~EditorWindow();

	virtual	void				MessageReceived(BMessage* message);
	virtual	bool				QuitRequested();
	virtual	void				MenusBeginning();
	virtual	void				FrameResized(float width, float height);

private:
			void				_BuildMenu();
			void				_BuildToolBar();
			void				_SetTool(Tool tool);
			void				_UpdateControls();
			void				_UpdateStatus();
			void				_UpdateTitle();
			void				_ApplyStyle();
			status_t			_SaveTo(const char* path, bool notify);
			void				_QuickSave();
			void				_Copy();
			void				_ReportState();
			BRect				_InitialFrame(const Settings& settings, BRect imageBounds) const;

			// The touch editor in air/OS Mobile (EditorWindowMobile.cpp).
			void				_BuildMobile();
			void				_SetMobileView(bool mobile);
			void				_LayoutMobile();
			void				_UpdateMobile();
			bool				_MobileMessage(BMessage* message);
			void				_MobileNotify(const char* text);
			void				_MobileAskToSave();


			Settings			fSettings;
			CanvasView*			fCanvas;
			BMenuBar*			fMenuBar;
			BPrivate::BToolBar*	fToolBar;
			BPrivate::BToolBar*	fStyleBar;
			ColorSwatchView*	fSwatches;
			BMenuField*			fWidthField;
			BMenuField*			fFontField;
			BStringView*		fStatus;
			BMenuItem*			fToolItems[kToolCount];
			BMenuItem*			fUndoItem;
			BMenuItem*			fRedoItem;
			BMenuItem*			fFillItem;
			BMenuItem*			fPixelateItem;
			BFilePanel*			fSavePanel;
			BPath				fSavedPath;
			int32				fColorIndex;
			int32				fCursorX;
			int32				fCursorY;
			bool				fReported;

			bool				fMobile;
			bool				fMobileCompact;
			bool				fMobileFitted;
			bool				fMobileStyleOpen;
			BSize				fDesktopCanvasMin;
			BSize				fDesktopCanvasPreferred;
			Tool				fMobileShape;
			BLayoutItem*		fStatusItem;
			BView*				fMobileTop;
			BView*				fMobileToolBar;
			BView*				fMobileStyle;
			BMobileKit::TitleView* fMobileTitle;
			IconBarButton*		fMobileUndo;
			IconBarButton*		fMobileRedo;
			ColorDotButton*		fMobileColor;
			ToolSegments*		fMobileTools;
			SwatchRow*			fMobileSwatches;
			BMobileKit::SegmentedControl* fMobileWidth;
			BMobileKit::SegmentedControl* fMobileFont;
			BMobileKit::MetalButton* fMobileFill;
			BMobileKit::MetalButton* fMobilePixelate;
};

}  // namespace airshot
