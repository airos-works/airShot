// The editor window's commands, shared by its desktop and touch layouts.
#pragma once
#include <SupportDefs.h>

namespace airshot {

constexpr uint32 kMsgToolBase = 'Tl00';
constexpr uint32 kMsgColor = 'Colr';
constexpr uint32 kMsgWidth = 'Wdth';
constexpr uint32 kMsgFontSize = 'FnSz';
constexpr uint32 kMsgUndo = 'Undo';
constexpr uint32 kMsgRedo = 'Redo';
constexpr uint32 kMsgDelete = 'Dele';
constexpr uint32 kMsgSave = 'Save';
constexpr uint32 kMsgSaveAs = 'SvAs';
constexpr uint32 kMsgCopy = 'Copy';
constexpr uint32 kMsgZoomIn = 'ZmIn';
constexpr uint32 kMsgZoomOut = 'ZmOu';
constexpr uint32 kMsgZoomActual = 'ZmAc';
constexpr uint32 kMsgZoomFit = 'ZmFt';
constexpr uint32 kMsgToggleFill = 'TgFl';
constexpr uint32 kMsgTogglePixelate = 'TgPx';
constexpr uint32 kMsgInitialZoom = 'InZm';

}  // namespace airshot
