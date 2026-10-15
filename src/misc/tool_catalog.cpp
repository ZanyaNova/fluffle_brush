#include "tool_catalog.h"

#include <unordered_set>

#define TOOL_ICONS "res://addons/terrabrush/Assets/Icons/"

static std::unordered_set<int> _removeLastUsed = std::unordered_set<int>(); // Keyed by the add tool of the pair

const std::vector<ToolCatalogEntry> &ToolCatalog::getEntries() {
    static const std::vector<ToolCatalogEntry> entries = {
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINADD, TerrainToolType::TERRAINTOOLTYPE_TERRAINREMOVE, TOOL_ICONS "map_add.png", TOOL_ICONS "map_remove.png", "Raise terrain", "Lower terrain", 0, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINSMOOTH, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_smooth.png", nullptr, "Smooth terrain", nullptr, 0, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINFLATTEN, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_flatten.png", nullptr, "Flatten terrain", nullptr, 0, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINSETHEIGHT, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_set_height.png", nullptr, "Set terrain height", nullptr, 0, false },
        { TerrainToolType::TERRAINTOOLTYPE_TERRAINSETANGLE, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "map_set_angle.png", nullptr, "Set terrain angle", nullptr, 0, false },
        { TerrainToolType::TERRAINTOOLTYPE_COLORADD, TerrainToolType::TERRAINTOOLTYPE_COLORREMOVE, TOOL_ICONS "color_add.png", TOOL_ICONS "color_remove.png", "Add color", "Remove color", 1, false },
        { TerrainToolType::TERRAINTOOLTYPE_PAINT, TerrainToolType::TERRAINTOOLTYPE_NONE, TOOL_ICONS "paint.png", nullptr, "Paint texture", nullptr, 1, true },
        { TerrainToolType::TERRAINTOOLTYPE_FOLIAGEADD, TerrainToolType::TERRAINTOOLTYPE_FOLIAGEREMOVE, TOOL_ICONS "foliage_add.png", TOOL_ICONS "foliage_remove.png", "Add foliage", "Remove foliage", 2, false },
        { TerrainToolType::TERRAINTOOLTYPE_OBJECTADD, TerrainToolType::TERRAINTOOLTYPE_OBJECTREMOVE, TOOL_ICONS "object_add.png", TOOL_ICONS "object_remove.png", "Add objects", "Remove objects", 3, false },
        { TerrainToolType::TERRAINTOOLTYPE_WATERADD, TerrainToolType::TERRAINTOOLTYPE_WATERREMOVE, TOOL_ICONS "water_add.png", TOOL_ICONS "water_remove.png", "Add water", "Remove water", 4, false },
        { TerrainToolType::TERRAINTOOLTYPE_WATERFLOWADD, TerrainToolType::TERRAINTOOLTYPE_WATERFLOWREMOVE, TOOL_ICONS "flow_add.png", TOOL_ICONS "flow_remove.png", "Add water flow", "Remove water flow", 4, false },
        { TerrainToolType::TERRAINTOOLTYPE_SNOWADD, TerrainToolType::TERRAINTOOLTYPE_SNOWREMOVE, TOOL_ICONS "snow_add.png", TOOL_ICONS "snow_remove.png", "Add snow", "Remove snow", 5, false },
        { TerrainToolType::TERRAINTOOLTYPE_HOLEADD, TerrainToolType::TERRAINTOOLTYPE_HOLEREMOVE, TOOL_ICONS "holes_add.png", TOOL_ICONS "holes_remove.png", "Add hole", "Remove hole", 6, false },
        { TerrainToolType::TERRAINTOOLTYPE_LOCKADD, TerrainToolType::TERRAINTOOLTYPE_LOCKREMOVE, TOOL_ICONS "lock_add.png", TOOL_ICONS "lock_remove.png", "Lock", "Unlock", 7, false },
        { TerrainToolType::TERRAINTOOLTYPE_METAINFOADD, TerrainToolType::TERRAINTOOLTYPE_METAINFOREMOVE, TOOL_ICONS "tag_add.png", TOOL_ICONS "tag_remove.png", "Add meta info", "Remove meta info", 8, false }
    };
    return entries;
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
