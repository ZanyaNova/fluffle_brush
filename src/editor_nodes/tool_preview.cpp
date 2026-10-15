#include "tool_preview.h"
#include "../misc/enums.h"

#include <godot_cpp/classes/resource_loader.hpp>

using namespace godot;

void ToolPreview::_bind_methods() {

}

ToolPreview::ToolPreview() {

}

ToolPreview::~ToolPreview() {}

void ToolPreview::_ready() {
    DockPreviewButton::_ready();

    updateVariant();
}

TerrainToolType ToolPreview::get_toolType() const {
    return _toolType;
}
void ToolPreview::set_toolType(const TerrainToolType value) {
    _toolType = value;
}

const ToolCatalogEntry *ToolPreview::get_toolEntry() const {
    return _entry;
}
void ToolPreview::set_toolEntry(const ToolCatalogEntry *value) {
    _entry = value;
    if (_entry != nullptr) {
        showTool(ToolCatalog::getLastUsedTool(*_entry));
    }
}

void ToolPreview::showTool(const TerrainToolType toolType) {
    if (_entry == nullptr || (toolType != _entry->addTool && toolType != _entry->removeTool)) {
        return;
    }

    _toolType = toolType;
    updateVariant();
}

void ToolPreview::updateVariant() {
    if (_entry == nullptr) {
        return;
    }

    bool remove = _entry->isPaired() && _toolType == _entry->removeTool;

    set_buttonImage(ResourceLoader::get_singleton()->load(remove ? _entry->removeIcon : _entry->addIcon));
    set_tooltip_text(remove ? _entry->removeTooltip : _entry->addTooltip);

    if (!get_buttonImage().is_null() && is_node_ready()) {
        setTextureImage(get_buttonImage());
    }

    set_iconTint(ToolCatalog::getToolColor(_toolType));
}
