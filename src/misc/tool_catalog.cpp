#include "tool_catalog.h"

#include <unordered_set>

#define TOOL_ICONS "res://addons/terrabrush/Assets/Icons/"

static std::unordered_set<int> _removeLastUsed = std::unordered_set<int>(); // Keyed by the add tool of the pair

const std::vector<ToolCatalogEntry> &ToolCatalog::getEntries() {
    static const std::vector<ToolCatalogEntry> entries = {
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINADD, TerrainToolType::TERRAINTOOLTYPE_TERRAINREMOVE, TOOL_ICONS "map_add.png", TOOL_ICONS "map_remove.png", "Raise terrain", "Lower terrain", TOOLCATEGORY_TERRAIN, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINSMOOTH, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_smooth.png", nullptr, "Smooth terrain", nullptr, TOOLCATEGORY_TERRAIN, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINFLATTEN, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_flatten.png", nullptr, "Flatten terrain", nullptr, TOOLCATEGORY_TERRAIN, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINSETHEIGHT, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_set_height.png", nullptr, "Set terrain height", nullptr, TOOLCATEGORY_TERRAIN, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINSETANGLE, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_set_angle.png", nullptr, "Set terrain angle", nullptr, TOOLCATEGORY_TERRAIN, false },
        { TerrainToolType::TERRAINTOOLTYPE_PAINT, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "paint.png", nullptr, "Paint texture", nullptr, TOOLCATEGORY_SURFACE, true },
        { TerrainToolType::TERRAINTOOLTYPE_COLORADD, TerrainToolType::TERRAINTOOLTYPE_COLORREMOVE, TOOL_ICONS "color_add.png", TOOL_ICONS "color_remove.png", "Add color", "Remove color", TOOLCATEGORY_SURFACE, false },
        { TerrainToolType::TERRAINTOOLTYPE_SNOWADD, TerrainToolType::TERRAINTOOLTYPE_SNOWREMOVE, TOOL_ICONS "snow_add.png", TOOL_ICONS "snow_remove.png", "Add snow", "Remove snow", TOOLCATEGORY_SURFACE, false },
        { TerrainToolType::TERRAINTOOLTYPE_WATERADD, TerrainToolType::TERRAINTOOLTYPE_WATERREMOVE, TOOL_ICONS "water_add.png", TOOL_ICONS "water_remove.png", "Add water", "Remove water", TOOLCATEGORY_SURFACE, false },
        { TerrainToolType::TERRAINTOOLTYPE_WATERFLOWADD, TerrainToolType::TERRAINTOOLTYPE_WATERFLOWREMOVE, TOOL_ICONS "flow_add.png", TOOL_ICONS "flow_remove.png", "Add water flow", "Remove water flow", TOOLCATEGORY_SURFACE, false },
        { TerrainToolType::TERRAINTOOLTYPE_FOLIAGEADD, TerrainToolType::TERRAINTOOLTYPE_FOLIAGEREMOVE, TOOL_ICONS "foliage_add.png", TOOL_ICONS "foliage_remove.png", "Add foliage", "Remove foliage", TOOLCATEGORY_OTHER, false },
        { TerrainToolType::TERRAINTOOLTYPE_OBJECTADD, TerrainToolType::TERRAINTOOLTYPE_OBJECTREMOVE, TOOL_ICONS "object_add.png", TOOL_ICONS "object_remove.png", "Add objects", "Remove objects", TOOLCATEGORY_OTHER, false },
        { TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTADD, TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTREMOVE, TOOL_ICONS "object_paint_add.png", TOOL_ICONS "object_paint_remove.png", "Paint objects up (density, size or set mix)", "Paint objects down (density, size or set mix)", TOOLCATEGORY_OTHER, false },
        { TerrainToolType::TERRAINTOOLTYPE_HOLEADD, TerrainToolType::TERRAINTOOLTYPE_HOLEREMOVE, TOOL_ICONS "holes_add.png", TOOL_ICONS "holes_remove.png", "Add hole", "Remove hole", TOOLCATEGORY_OTHER, false },
        { TerrainToolType::TERRAINTOOLTYPE_LOCKADD, TerrainToolType::TERRAINTOOLTYPE_LOCKREMOVE, TOOL_ICONS "lock_add.png", TOOL_ICONS "lock_remove.png", "Lock", "Unlock", TOOLCATEGORY_OTHER, false },
        { TerrainToolType::TERRAINTOOLTYPE_METAINFOADD, TerrainToolType::TERRAINTOOLTYPE_METAINFOREMOVE, TOOL_ICONS "tag_add.png", TOOL_ICONS "tag_remove.png", "Add meta info", "Remove meta info", TOOLCATEGORY_OTHER, false }
    };
    return entries;
}

godot::Color ToolCatalog::getAddColor() { return godot::Color(0.42f, 0.85f, 0.45f, 1.0f); }
godot::Color ToolCatalog::getRemoveColor() { return godot::Color(1.0f, 0.42f, 0.38f, 1.0f); }
godot::Color ToolCatalog::getNeutralColor() { return godot::Color(0.45f, 0.75f, 1.0f, 1.0f); }

godot::Color ToolCatalog::getToolColor(const TerrainToolType toolType) {
    const ToolCatalogEntry *entry = findEntry(toolType);
    if (entry == nullptr || !entry->isPaired()) {
        return getNeutralColor();
    }
    return entry->removeTool == toolType ? getRemoveColor() : getAddColor();
}

const ToolCatalogEntry *ToolCatalog::findEntry(const TerrainToolType toolType) {
    for (const ToolCatalogEntry &entry : getEntries()) {
        if (entry.addTool == toolType || (entry.isPaired() && entry.removeTool == toolType)) {
            return &entry;
        }
    }
    return nullptr;
}

bool ToolCatalog::isRemoveVariant(const TerrainToolType toolType) {
    const ToolCatalogEntry *entry = findEntry(toolType);
    return entry != nullptr && entry->isPaired() && entry->removeTool == toolType;
}

TerrainToolType ToolCatalog::getAlternateTool(const TerrainToolType toolType) {
    const ToolCatalogEntry *entry = findEntry(toolType);
    if (entry == nullptr || !entry->isPaired()) {
        return TerrainToolType::TERRAINTOOLTYPE_NONE;
    }
    return entry->addTool == toolType ? entry->removeTool : entry->addTool;
}

TerrainToolType ToolCatalog::getLastUsedTool(const ToolCatalogEntry &entry) {
    return entry.getTool(_removeLastUsed.count((int)entry.addTool) > 0);
}

void ToolCatalog::setLastUsedTool(const TerrainToolType toolType) {
    const ToolCatalogEntry *entry = findEntry(toolType);
    if (entry == nullptr || !entry->isPaired()) {
        return;
    }

    if (entry->removeTool == toolType) {
        _removeLastUsed.insert((int)entry->addTool);
    } else {
        _removeLastUsed.erase((int)entry->addTool);
    }
}
