#ifndef TERRAIN_CONTROL_DOCK_H
#define TERRAIN_CONTROL_DOCK_H

#include "../terra_brush.h"
#include "../misc/enums.h"
#include "angle_range_selector.h"
#include "tool_preview.h"
#include "responsive_grid.h"
#include "../misc/tool_catalog.h"

#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/flow_container.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/slider.hpp>
#include <godot_cpp/classes/color_picker_button.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/check_button.hpp>
#include <godot_cpp/classes/editor_resource_preview.hpp>
#include <godot_cpp/classes/input_event.hpp>

#include <vector>

using namespace godot;

class TerrainControlDock : public Control {
    GDCLASS(TerrainControlDock, Control);

private:
    int _selectedBrushIndex = 0;
    TerrainToolType _selectedTool = TerrainToolType::TERRAINTOOLTYPE_NONE;
    int _selectedTextureIndex = 0;
    int _selectedFoliageIndex = 0;
    int _selectedObjectIndex = 0;
    int _objectPaintChannel = 0;
    OptionButton *_debugViewSelector = nullptr;
    CheckButton *_debugViewToggle = nullptr;
    int _selectedMetaInfoIndex = 0;
    Color _selectedColor = Color(0, 0, 0, 1.0);

    FlowContainer *_brushesContainer = nullptr;
    std::vector<ToolPreview *> _toolPreviews = std::vector<ToolPreview *>();
    FlowContainer *_texturesContainer = nullptr;
    FlowContainer *_foliagesContainer = nullptr;
    FlowContainer *_objectsContainer = nullptr;
    FlowContainer *_metaInfoLayersContainer = nullptr;
    ResponsiveGrid *_toolOptionsContainer = nullptr;
    const ToolCatalogEntry *_toolOptionsEntry = nullptr;
    Slider *_brushSizeSlider = nullptr;
    Slider *_brushStrengthSlider = nullptr;
    AngleRangeSelector *_slopeValueAngleRangeSelector = nullptr;
    ColorPickerButton *_colorPickerButton = nullptr;

    TerraBrush *_terraBrush = nullptr;
    EditorResourcePreview *_editorResourcePreview = nullptr;

    void buildLayout();
    void initializeBrushes();
    void initializeToolPreview();
    void initializeTextures();
    void initializeFoliages();
    void initializeObjects();
    void initializeMetaInfoLayers();
    void onBrushSizeValueChange(const float value);
    void onBrushStrengthValueChange(const float value);
    void onSlopeAngleValueChange(const Vector2 value);
    void onSelectedBrushIndexChange(const int index);
    void onToolPreviewPressed(const TerrainToolType entryTool);
    void onSelectedToolTypeChange(const TerrainToolType toolType);
    void onSelectedTextureIndexChange(const int index);
    void onSelectedFoliageIndexChange(const int index);
    void onSelectedObjectIndexChange(const int index);
    void onObjectPaintChannelSelected(const int index);
    void onDebugViewChanged(const Variant value);
    void onSelectedMetaInfoIndexChange(const int index);
    void onSelectedColorChange(const Color value);
    void updateSelectedBrush();
    void updateSelectedTerrainTool();
    void updateToolOptions();
    void buildToolOptions(const ToolCatalogEntry &entry);
    void upateSelectedTextureSet();
    void updateSelectedFoliage();
    void updateSelectedObject();
    void updateSelectedMetaInfo();
    void updateSelectedColor();

protected:
    static void _bind_methods();

public:
    TerrainControlDock();
    ~TerrainControlDock();

    void _ready() override;

    void set_terraBrush(TerraBrush *value);
    void set_editorResourcePreview(EditorResourcePreview *value);

    void setBrushSize(const int value);
    void setObjectsDebugMode(const int value);
    void setBrushStrength(const float value);
    void setSlopeValue(const Vector2 value);
    void setSelectedBrushIndex(const int index);
    void selectToolType(const TerrainToolType toolType);
    void setSelectedTextureIndex(const int index);
    void setSelectedFoliageIndex(const int index);
    void setSelectedObjectIndex(const int index);
    void setSelectedMetaInfoIndex(const int index);
    void setSelectedColor(const Color value);
};
#endif