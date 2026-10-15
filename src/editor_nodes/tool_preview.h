#ifndef TOOL_PREVIEW_H
#define TOOL_PREVIEW_H

#include "../terra_brush.h"
#include "dock_preview_button.h"
#include "../misc/enums.h"
#include "../misc/tool_catalog.h"

using namespace godot;

class ToolPreview : public DockPreviewButton {
    GDCLASS(ToolPreview, DockPreviewButton);

private:
    TerrainToolType _toolType = TerrainToolType::TERRAINTOOLTYPE_NONE;
    const ToolCatalogEntry *_entry = nullptr;

    void updateVariant();

protected:
    static void _bind_methods();

public:
    ToolPreview();
    ~ToolPreview();

    void _ready() override;

    TerrainToolType get_toolType() const;
    void set_toolType(const TerrainToolType value);

    // The catalog entry this button represents (a single tool or a +/- pair)
    const ToolCatalogEntry *get_toolEntry() const;
    void set_toolEntry(const ToolCatalogEntry *value);

    // Shows the given tool of the entry: icon, tint, tooltip. Does nothing for tools that are not part of the entry.
    void showTool(const TerrainToolType toolType);
};
#endif