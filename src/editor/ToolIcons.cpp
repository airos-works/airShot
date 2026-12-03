#include "ToolIcons.h"

#include <IconUtils.h>
#include <InterfaceDefs.h>

#include <math.h>
#include <string.h>

#include <vector>

#include "ToolIconData.h"

namespace airshot {

namespace {

static_assert(sizeof(kToolIcons) / sizeof(kToolIcons[0]) == kToolCount,
	"one vector icon per tool");
static_assert(sizeof(kActionIcons) / sizeof(kActionIcons[0]) == kIconCount,
	"one vector icon per action");

// HVIF style types (src/libs/icon/flat_icon/FlatIconFormat.h).
enum {
	kStyleSolid = 1,
	kStyleGradient = 2,
	kStyleSolidNoAlpha = 3,
	kStyleGray = 4,
	kStyleGrayNoAlpha = 5,
};


// The icon with every solid style recoloured to color, its alpha kept. All
// artwork is a monochrome mask, so this tints it without touching the pixels
// afterwards: air/OS remembers the vector data behind a bitmap that
// BIconUtils::GetVectorIcon() filled and rasterizes it again at the screen's
// density, as long as the bitmap's bits are left as they were. Empty when the
// icon has a style this cannot recolour.
std::vector<uint8> TintedIcon(const VectorIcon& icon, rgb_color color)
{
	std::vector<uint8> result;
	if (icon.size < 5 || memcmp(icon.data, "ncif", 4) != 0)
		return result;
	size_t offset = 5;
	result.assign(icon.data, icon.data + offset);
	for (uint8 i = 0; i < icon.data[4]; i++) {
		if (offset >= icon.size)
			return std::vector<uint8>();
		const uint8* source = icon.data + offset;
		size_t length;
		switch (source[0]) {
			case kStyleSolid: length = 5; break;
			case kStyleSolidNoAlpha: length = 4; break;
			case kStyleGray: length = 3; break;
			case kStyleGrayNoAlpha: length = 2; break;
			default: return std::vector<uint8>();
		}
		if (offset + length > icon.size)
			return std::vector<uint8>();
		uint8 alpha = source[0] == kStyleSolid || source[0] == kStyleGray
			? source[length - 1] : 255;
		offset += length;
		uint8 style[] = {kStyleSolid, color.red, color.green, color.blue, alpha};
		result.insert(result.end(), style, style + sizeof(style));
	}
	result.insert(result.end(), icon.data + offset, icon.data + icon.size);
	return result;
}


BBitmap* RenderIcon(const VectorIcon& icon, float size, const rgb_color* tint)
{
	if (!isfinite(size) || size < 1 || size > 1024)
		return NULL;
	int32 pixels = (int32)ceilf(size);
	BBitmap* bitmap = new BBitmap(BRect(0, 0, pixels - 1, pixels - 1), B_RGBA32);
	if (bitmap->InitCheck() != B_OK) {
		delete bitmap;
		return NULL;
	}
	memset(bitmap->Bits(), 0, bitmap->BitsLength());
	// The native vector rasterizer supplies coverage directly, avoiding the
	// app_server's offscreen drawing/alpha quirks and any font dependency.
	rgb_color color = tint != NULL ? *tint : ui_color(B_PANEL_TEXT_COLOR);
	std::vector<uint8> tinted = TintedIcon(icon, color);
	if (!tinted.empty()) {
		if (BIconUtils::GetVectorIcon(tinted.data(), tinted.size(), bitmap) == B_OK)
			return bitmap;
		memset(bitmap->Bits(), 0, bitmap->BitsLength());
	}
	if (BIconUtils::GetVectorIcon(icon.data, icon.size, bitmap) != B_OK) {
		delete bitmap;
		return NULL;
	}

	// Fallback: tint the mask's pixels, preserving its antialiased coverage
	// and transparent cut-outs. This one stays at 1x on a scaled screen.
	for (int32 y = 0; y < pixels; y++) {
		uint8* pixel = (uint8*)bitmap->Bits() + y * bitmap->BytesPerRow();
		for (int32 x = 0; x < pixels; x++, pixel += 4) {
			pixel[0] = color.blue;
			pixel[1] = color.green;
			pixel[2] = color.red;
		}
	}
	return bitmap;
}

}  // namespace


const char* ToolName(Tool tool)
{
	switch (tool) {
		case kToolSelect: return "Select";
		case kToolArrow: return "Arrow";
		case kToolLine: return "Line";
		case kToolRectangle: return "Rectangle";
		case kToolEllipse: return "Ellipse";
		case kToolPen: return "Pen";
		case kToolHighlighter: return "Highlighter";
		case kToolText: return "Text";
		case kToolCounter: return "Counter";
		case kToolBlur: return "Blur";
		case kToolCrop: return "Crop";
		default: return "";
	}
}


char ToolShortcut(Tool tool)
{
	switch (tool) {
		case kToolSelect: return 'V';
		case kToolArrow: return 'A';
		case kToolLine: return 'L';
		case kToolRectangle: return 'R';
		case kToolEllipse: return 'E';
		case kToolPen: return 'P';
		case kToolHighlighter: return 'H';
		case kToolText: return 'T';
		case kToolCounter: return 'N';
		case kToolBlur: return 'B';
		case kToolCrop: return 'C';
		default: return 0;
	}
}


BBitmap* MakeToolIcon(Tool tool, float size, const rgb_color* tint)
{
	if (tool < 0 || tool >= kToolCount)
		return NULL;
	return RenderIcon(kToolIcons[tool], size, tint);
}


BBitmap* MakeActionIcon(ActionIcon icon, float size, const rgb_color* tint)
{
	if (icon < 0 || icon >= kIconCount)
		return NULL;
	return RenderIcon(kActionIcons[icon], size, tint);
}

}  // namespace airshot
