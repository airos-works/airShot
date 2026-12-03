// Drawing with a finger in air/OS Mobile (docs/mobile.md).
//
// The canvas asks for direct touch (Mobile Kit 4): a shell that has it sends
// a finger on the canvas as a mouse, so the tools need nothing more, and a
// drag with Select on nothing scrolls the screenshot (kDragPan in
// CanvasView.cpp). Older shells don't know the request; for them:
//
// The shell's touch filter turns a finger that moves into a scroll gesture:
// it holds the press back, and once the finger has moved sends wheel events
// with the distance in pixels ("be:wheel_pixel_delta_*") and the gesture's
// phase (began, changed, ended) instead of the moves. The pointer stays
// where the finger came down (the touch screen moves it there first).
// So the canvas puts the press there, follows the steps and lifts at the end:
// the tools run as with a mouse.
//
// Two things of the filter's show through. A gesture that starts mostly
// along one axis scrolls only along that axis, so such a stroke stays on it
// (a second stroke can adjust a shape's handles the other way). And a
// finger that lifts while moving fast flings: the steps go on, slowing down
// by the glide's decay, until it stops. Glide steps are parallel and each is
// shorter than the last by exactly what the decay over their times predicts;
// three such in a row are a glide, and the canvas, which applies the steps
// three behind, drops them.
#include "CanvasView.h"

#include <Window.h>

#include <math.h>

#include "ui/Mobile.h"

namespace airshot {

namespace {

namespace detail = BMobileKit::Detail;

// The filter's glide: velocity falls by e every 350 ms.
const float kGlideDecay = 350000;


bool Parallel(BPoint a, BPoint b)
{
	float lengths = sqrtf(a.x * a.x + a.y * a.y) * sqrtf(b.x * b.x + b.y * b.y);
	if (lengths <= 0)
		return false;
	float cross = fabsf(a.x * b.y - a.y * b.x);
	float dot = a.x * b.x + a.y * b.y;
	return dot > 0 && cross <= lengths * 0.01f;
}

}  // namespace


void CanvasView::SetTouch(bool touch)
{
	fTouch = touch;
	fTouchActive = false;
	if (Window() != NULL && (touch || fDirectTouch)) {
		BMobileKit::SetDirectTouch(this, touch);
		fDirectTouch = touch;
	}
}


void CanvasView::_PanBy(BPoint delta)
{
	BRect bounds = Bounds();
	float width = (ImageBounds().Width() + 1) * fZoom;
	float height = (ImageBounds().Height() + 1) * fZoom;
	BPoint scroll = bounds.LeftTop() + delta;
	scroll.x = fmaxf(0, fminf(scroll.x, width - (bounds.Width() + 1)));
	scroll.y = fmaxf(0, fminf(scroll.y, height - (bounds.Height() + 1)));
	if (scroll != bounds.LeftTop())
		ScrollTo(scroll);
}


bool CanvasView::_TouchWheel(BMessage* message)
{
	if (!fTouch)
		return false;
	int32 phase;
	float x, y;
	if (message->FindInt32("be:wheel_phase", &phase) != B_OK
		|| message->FindFloat("be:wheel_pixel_delta_x", &x) != B_OK
		|| message->FindFloat("be:wheel_pixel_delta_y", &y) != B_OK) {
		return false;
	}
	bigtime_t when = message->GetInt64("when", system_time());
	// The page goes against the finger: the finger moved by minus the step.
	BPoint step(-x, -y);

	if (phase == detail::kWheelPhaseBegan) {
		BPoint origin;
		uint32 buttons;
		GetMouse(&origin, &buttons, false);
		fTouchActive = true;
		fTouchGliding = false;
		fTouchPoint = origin;
		fTouchPendingCount = 0;
		fTouchMatches = 0;
		fTouchStep = BPoint(0, 0);
		fTouchTimes[0] = fTouchTimes[1] = when;
		// Select on nothing: the screenshot scrolls (when it is bigger
		// than the window).
		fTouchPan = fTool == kToolSelect && _HandleAt(origin) < 0
			&& _ItemAt(_ToImage(origin)) < 0;
		if (fTouchPan)
			return false;
		MouseDown(origin);
		// The first step is the finger's (it moved past the tap slop).
		fTouchPoint += step;
		fTouchStep = step;
		MouseMoved(fTouchPoint, B_INSIDE_VIEW, NULL);
		return true;
	}
	if (!fTouchActive)
		return false;
	if (fTouchPan) {
		if (phase == detail::kWheelPhaseEnded)
			fTouchActive = fTouchPan = false;
		return false;
	}

	if (phase == detail::kWheelPhaseChanged) {
		if (fTouchGliding || (step.x == 0 && step.y == 0))
			return true;
		bigtime_t first = fTouchTimes[1] - fTouchTimes[0];
		bigtime_t second = when - fTouchTimes[1];
		bool glides = false;
		if (first > 0 && second > 0 && Parallel(fTouchStep, step)) {
			float expected = expf(-first / kGlideDecay)
				* (1 - expf(-second / kGlideDecay)) / (1 - expf(-first / kGlideDecay));
			float last = sqrtf(fTouchStep.x * fTouchStep.x + fTouchStep.y * fTouchStep.y);
			float length = sqrtf(step.x * step.x + step.y * step.y);
			glides = last > 0 && length < last
				&& fabsf(length / last - expected) <= expected * 0.01f;
		}
		fTouchMatches = glides ? fTouchMatches + 1 : 0;
		fTouchTimes[0] = fTouchTimes[1];
		fTouchTimes[1] = when;
		fTouchStep = step;
		if (fTouchMatches >= 3) {
			// The pending steps and this one glide: the finger lifted
			// where the applied steps end.
			fTouchGliding = true;
			fTouchPendingCount = 0;
			return true;
		}
		if (fTouchPendingCount == 3) {
			fTouchPoint += fTouchPending[0];
			fTouchPending[0] = fTouchPending[1];
			fTouchPending[1] = fTouchPending[2];
			fTouchPendingCount = 2;
			MouseMoved(fTouchPoint, B_INSIDE_VIEW, NULL);
		}
		fTouchPending[fTouchPendingCount++] = step;
		return true;
	}

	if (phase == detail::kWheelPhaseEnded) {
		fTouchActive = false;
		for (int32 i = 0; i < fTouchPendingCount; i++)
			fTouchPoint += fTouchPending[i];
		fTouchPendingCount = 0;
		MouseMoved(fTouchPoint, B_INSIDE_VIEW, NULL);
		MouseUp(fTouchPoint);
		return true;
	}
	return true;
}

}  // namespace airshot
