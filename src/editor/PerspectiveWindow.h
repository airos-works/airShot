// Copyright 2026, air/OS contributors. Distributed under the MIT License.
#pragma once

#include <SceneView.h>
#include <cstring>

namespace airshot {

class PerspectiveView final : public BScene3D::SceneView {
public:
	explicit PerspectiveView(const BBitmap& picture)
		: SceneView("Perspective")
	{
		using namespace BScene3D;
		auto texture = std::make_shared<Texture>();
		texture->width = picture.Bounds().IntegerWidth() + 1;
		texture->height = picture.Bounds().IntegerHeight() + 1;
		texture->pixels.resize(size_t(texture->width)*texture->height);
		for (int y = 0; y < texture->height; y++) {
			memcpy(texture->pixels.data() + y*texture->width,
				(const uint8*)picture.Bits() + y*picture.BytesPerRow(), texture->width*4);
		}
		Scene& s = Graph();
		s.background = {.09f,.125f,.18f};
		float aspect = float(texture->width)/texture->height;
		float height = std::min(2.8f, 4.6f/aspect);
		float width = height * aspect;
		NodeID card = s.Add();
		Node& body = s[card];
		body.mesh = Mesh::Box(width+.09f, height+.09f, .09f);
		body.material.color = {.54f,.62f,.74f};
		Node& image = s[s.Add(card)];
		image.mesh = Mesh::Plane(width, height);
		image.pose.position.z = .046f;
		image.material.texture = texture;
		image.material.unlit = true;
		Node& light = s[s.Add()];
		light.light.kind = Light::Directional;
		light.pose.rotation = Quaternion::Look({.6f,-1,-.7f});
		Reset();
	}

	void Reset(bool flat = false)
	{
		Graph()[Graph().camera].camera.fieldOfView = .82f;
		fAngle = flat ? 0 : -.49f;
		fTilt = flat ? 0 : -.25f;
		SetOrbit({}, 4.85f, fAngle, fTilt);
	}

	void Orbit(float dx, float dy) override
	{
		fAngle = std::clamp(fAngle + dx, -1.3f, 1.3f);
		fTilt = std::clamp(fTilt + dy, -1.2f, 1.2f);
		SetOrbit({}, 4.85f, fAngle, fTilt);
	}

private:
	float fAngle = 0, fTilt = 0;
};


class PerspectiveWindow final : public BWindow {
public:
	PerspectiveWindow(const BBitmap& picture, BRect owner)
		: BWindow(BRect(0,0,719,489), "Perspective copy", B_TITLED_WINDOW,
			B_ASYNCHRONOUS_CONTROLS | B_CLOSE_ON_ESCAPE)
	{
		fScene = new PerspectiveView(picture);
		fStatus = new BStringView("Help", "Drag to rotate. Scroll to zoom.");
		fStatus->SetExplicitMinSize(BSize(0, B_SIZE_UNSET));
		fStatus->SetTruncation(B_TRUNCATE_END);
		BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
			.Add(fScene, 1)
			.AddGroup(B_HORIZONTAL).SetInsets(B_USE_HALF_ITEM_INSETS)
				.Add(fStatus, 1)
				.Add(new BButton("flat", "Front", new BMessage('flat')))
				.Add(new BButton("reset", "Reset", new BMessage('prst')))
				.Add(new BButton("copy", "Copy view", new BMessage('pcpy'))).End();
		AddShortcut('C', B_COMMAND_KEY, new BMessage('pcpy'));
		CenterIn(owner);
		MoveOnScreen(B_MOVE_IF_PARTIALLY_OFFSCREEN);
		fScene->MakeFocus();
	}

	void MessageReceived(BMessage* message) override
	{
		switch (message->what) {
			case 'pcpy':
			{
				const BBitmap* frame = fScene->FrameBitmap();
				bool copied = frame && Export::CopyToClipboard(frame) == B_OK;
				fStatus->SetText(copied ? "View copied to clipboard" : "Could not copy view");
				break;
			}
			case 'flat':
			case 'prst':
				fScene->Reset(message->what == 'flat');
				fStatus->SetText("Drag to rotate. Scroll to zoom.");
				break;
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	PerspectiveView* fScene;
	BStringView* fStatus;
};

} // namespace airshot
