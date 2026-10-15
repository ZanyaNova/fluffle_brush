#ifndef TOOL_CATALOG_H
#define TOOL_CATALOG_H

#include "enums.h"

#include <godot_cpp/variant/color.hpp>

#include <vector>

enum ToolCategory {
    TOOLCATEGORY_TERRAIN = 0,
    TOOLCATEGORY_SURFACE = 1,
    TOOLCATEGORY_OTHER = 2,
    TOOLCATEGORY_COUNT = 3
};

// One row of the tools table. A row is either a single tool (removeTool == NONE) or a +/- pair that share one button.
// Both the dock and the tools pie menu are built from this table, so adding a new paired tool is one new row in tool_catalog.cpp.
struct ToolCatalogEntry {
    TerrainToolType addTool;
    TerrainToolType removeTool;
    const char *addIcon;
    const char *removeIcon;
    const char *addTooltip;
    const char *removeTooltip;
    ToolCategory category; // Rows of a category must be next to each other. The dock has a grid per category and the pie menu a splitter.
    bool plainPieIcon; // Use the circle without sign in the pie menu

    bool isPaired() const { return removeTool != TerrainToolType::TERRAINTOOLTYPE_NONE; }
    TerrainToolType getTool(const bool remove) const { return remove && isPaired() ? removeTool : addTool; }
};

class ToolCatalog {
public:
    static const std::vector<ToolCatalogEntry> &getEntries();
    // Colors shared by the buttons, the pie menu and the brush cursor
    static godot::Color getAddColor();
    static godot::Color getRemoveColor();
    static godot::Color getNeutralColor(); // Unpaired tools
    static godot::Color getToolColor(const TerrainToolType toolType);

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
