#ifndef TOOL_CATALOG_H
#define TOOL_CATALOG_H

#include "enums.h"

#include <vector>

// One row of the tools table. A row is either a single tool (removeTool == NONE) or a +/- pair that share one button.
// Both the dock and the tools pie menu are built from this table, so adding a new paired tool is one new row in tool_catalog.cpp.
struct ToolCatalogEntry {
    TerrainToolType addTool;
    TerrainToolType removeTool;
    const char *addIcon;
    const char *removeIcon;
    const char *addTooltip;
    const char *removeTooltip;
    int pieGroup; // The pie menu puts a splitter between groups
    bool plainPieIcon; // Use the circle without sign in the pie menu

    bool isPaired() const { return removeTool != TerrainToolType::TERRAINTOOLTYPE_NONE; }
    TerrainToolType getTool(const bool remove) const { return remove && isPaired() ? removeTool : addTool; }
};

class ToolCatalog {
public:
    static const std::vector<ToolCatalogEntry> &getEntries();
    static const ToolCatalogEntry *findEntry(const TerrainToolType toolType);

    // True if the tool is the "-" variant of a pair
    static bool isRemoveVariant(const TerrainToolType toolType);
    // The other variant of a pair, NONE if the tool is not paired
    static TerrainToolType getAlternateTool(const TerrainToolType toolType);
    // The variant of a pair that was last selected by the user (+ by default)
    static TerrainToolType getLastUsedTool(const ToolCatalogEntry &entry);
    // Remember the variant (no-op for unpaired tools). Only call this for user selections, not for temporary tools.
    static void setLastUsedTool(const TerrainToolType toolType);
};
#endif
