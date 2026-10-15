#include "terrain_control_dock.h"

#include "tool_preview.h"
#include "responsive_grid.h"
#include "dock_preview_button.h"
#include "../terra_brush.h"
#include "../misc/custom_content_loader.h"
#include "../misc/enums.h"
#include "../misc/utils.h"
#include "../misc/tool_catalog.h"

#include <godot_cpp/classes/margin_container.hpp>
#include <godot_cpp/classes/option_button.hpp>
#include <godot_cpp/classes/check_button.hpp>
#include <godot_cpp/classes/v_box_container.hpp>
#include <godot_cpp/classes/tab_container.hpp>
#include <godot_cpp/classes/control.hpp>
#include <godot_cpp/classes/scroll_container.hpp>
#include <godot_cpp/classes/h_flow_container.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/classes/h_slider.hpp>
#include <godot_cpp/classes/v_split_container.hpp>

using namespace godot;

void TerrainControlDock::_bind_methods() {
    ClassDB::bind_method(D_METHOD("onBrushSizeValueChange", "value"), &TerrainControlDock::onBrushSizeValueChange);
    ClassDB::bind_method(D_METHOD("onBrushStrengthValueChange", "value"), &TerrainControlDock::onBrushStrengthValueChange);
    ClassDB::bind_method(D_METHOD("onSlopeAngleValueChange", "value"), &TerrainControlDock::onSlopeAngleValueChange);
    ClassDB::bind_method(D_METHOD("onSelectedBrushIndexChange", "index"), &TerrainControlDock::onSelectedBrushIndexChange);
    ClassDB::bind_method(D_METHOD("onSelectedToolTypeChange", "toolType"), &TerrainControlDock::onSelectedToolTypeChange);
    ClassDB::bind_method(D_METHOD("onToolPreviewPressed", "entryTool"), &TerrainControlDock::onToolPreviewPressed);
    ClassDB::bind_method(D_METHOD("onSelectedTextureIndexChange", "index"), &TerrainControlDock::onSelectedTextureIndexChange);
    ClassDB::bind_method(D_METHOD("onSelectedFoliageIndexChange", "index"), &TerrainControlDock::onSelectedFoliageIndexChange);
    ClassDB::bind_method(D_METHOD("onSelectedObjectIndexChange", "index"), &TerrainControlDock::onSelectedObjectIndexChange);
    ClassDB::bind_method(D_METHOD("onObjectPaintChannelSelected", "index"), &TerrainControlDock::onObjectPaintChannelSelected);
    ClassDB::bind_method(D_METHOD("onDebugViewChanged", "value"), &TerrainControlDock::onDebugViewChanged);
    ClassDB::bind_method(D_METHOD("onSelectedMetaInfoIndexChange", "index"), &TerrainControlDock::onSelectedMetaInfoIndexChange);
    ClassDB::bind_method(D_METHOD("onSelectedColorChange", "value"), &TerrainControlDock::onSelectedColorChange);

    ADD_SIGNAL(MethodInfo("toolTypeSelected", PropertyInfo(Variant::INT, "toolType")));
    ADD_SIGNAL(MethodInfo("brushSelected", PropertyInfo(Variant::INT, "index")));
    ADD_SIGNAL(MethodInfo("brushSizeChanged", PropertyInfo(Variant::INT, "value")));
    ADD_SIGNAL(MethodInfo("brushStrengthChanged", PropertyInfo(Variant::FLOAT, "value")));
    ADD_SIGNAL(MethodInfo("slopeValueChanged", PropertyInfo(Variant::VECTOR2, "value")));
    ADD_SIGNAL(MethodInfo("textureSelected", PropertyInfo(Variant::INT, "index")));
    ADD_SIGNAL(MethodInfo("foliageSelected", PropertyInfo(Variant::INT, "index")));
    ADD_SIGNAL(MethodInfo("objectSelected", PropertyInfo(Variant::INT, "index")));
    ADD_SIGNAL(MethodInfo("objectPaintChannelSelected", PropertyInfo(Variant::INT, "channel")));
    ADD_SIGNAL(MethodInfo("objectsDebugModeChanged", PropertyInfo(Variant::INT, "mode")));
    ADD_SIGNAL(MethodInfo("metaInfoSelected", PropertyInfo(Variant::INT, "index")));
    ADD_SIGNAL(MethodInfo("colorSelected", PropertyInfo(Variant::COLOR, "value")));
}

TerrainControlDock::TerrainControlDock() {
    _selectedBrushIndex = 0;
    _selectedTool = TerrainToolType::TERRAINTOOLTYPE_TERRAINADD;
    _selectedTextureIndex = -1;
    _selectedFoliageIndex = -1;
    _selectedObjectIndex = -1;
    _selectedMetaInfoIndex = -1;
    _selectedColor = Color(0, 0, 0, 1.0);
}

TerrainControlDock::~TerrainControlDock() {}

void TerrainControlDock::_ready() {
    buildLayout();

    if (_terraBrush != nullptr) {
        initializeBrushes();
        initializeToolPreview();
        initializeTextures();
        initializeFoliages();
        initializeObjects();
        initializeMetaInfoLayers();
    }

    _brushSizeSlider->connect("value_changed", Callable(this, "onBrushSizeValueChange"));
    _brushStrengthSlider->connect("value_changed", Callable(this, "onBrushStrengthValueChange"));
    _slopeValueAngleRangeSelector->connect("rangeValueChanged", Callable(this, "onSlopeAngleValueChange"));
    _colorPickerButton->connect("color_changed", Callable(this, "onSelectedColorChange"));
}

void TerrainControlDock::set_terraBrush(TerraBrush *value) {
    _terraBrush = value;
}

void TerrainControlDock::set_editorResourcePreview(EditorResourcePreview *value) {
    _editorResourcePreview = value;
}

void TerrainControlDock::initializeBrushes() {
    CustomContentLoader::addBrushesPreviewToParent(_brushesContainer, Callable(this, "onSelectedBrushIndexChange"));

    updateSelectedBrush();
}

void TerrainControlDock::initializeToolPreview() {
    for (ToolPreview *toolPreview : _toolPreviews) {
        toolPreview->set_onSelect(Callable(this, "onToolPreviewPressed").bind(toolPreview->get_toolEntry()->addTool));
    }

    updateSelectedTerrainTool();
    updateToolOptions();
}

void TerrainControlDock::initializeTextures() {
    CustomContentLoader::addTexturesPreviewToParent(_terraBrush, _texturesContainer, Callable(this, "onSelectedTextureIndexChange"));
}

void TerrainControlDock::initializeFoliages() {
    CustomContentLoader::addFoliagesPreviewToParent(_terraBrush, _foliagesContainer, Callable(this, "onSelectedFoliageIndexChange"));
}

void TerrainControlDock::initializeObjects() {
    CustomContentLoader::addObjectsPreviewToParent(_terraBrush, _objectsContainer, Callable(this, "onSelectedObjectIndexChange"));
}

void TerrainControlDock::initializeMetaInfoLayers() {
    CustomContentLoader::addMetaInfoLayersPreviewToParent(_terraBrush, _metaInfoLayersContainer, Callable(this, "onSelectedMetaInfoIndexChange"));
}

void TerrainControlDock::updateSelectedBrush() {
    for (int i = 0; i < _brushesContainer->get_child_count(); i++) {
        Node *childNode = _brushesContainer->get_child(i);
        DockPreviewButton *brushPreview = Object::cast_to<DockPreviewButton>(childNode);

        brushPreview->set_pressed(i == _selectedBrushIndex);
    }
}

void TerrainControlDock::updateSelectedTerrainTool() {
    for (ToolPreview *toolPreview : _toolPreviews) {
        const ToolCatalogEntry *entry = toolPreview->get_toolEntry();

        if (entry != nullptr && ToolCatalog::findEntry(_selectedTool) == entry) {
            // The button shows the selected variant (also while a temporary tool is active)
            toolPreview->showTool(_selectedTool);
            toolPreview->set_pressed(true);
        } else {
            if (entry != nullptr) {
                toolPreview->showTool(ToolCatalog::getLastUsedTool(*entry));
            }
            toolPreview->set_pressed(false);
        }
    }
}

// The options of the selected tool are rebuilt only when the selected tool changes, not when switching between its + and - variants
void TerrainControlDock::updateToolOptions() {
    const ToolCatalogEntry *entry = ToolCatalog::findEntry(_selectedTool);
    if (entry == _toolOptionsEntry) {
        return;
    }
    _toolOptionsEntry = entry;

    _toolOptionsContainer->clearRows();

    if (entry != nullptr) {
        buildToolOptions(*entry);
    }

    _toolOptionsContainer->set_visible(_toolOptionsContainer->get_child_count() > 0);
}

// Adds the settings and debug view controls of a tool to _toolOptionsContainer.
// To give a tool options add a case here (identified by entry.addTool) that adds rows to the container with _toolOptionsContainer->addRow(name, control).
// Toggles are added with expand = false.
void TerrainControlDock::buildToolOptions(const ToolCatalogEntry &entry) {
    switch (entry.addTool) {
        case TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTADD: {
            OptionButton *channelSelector = memnew(OptionButton);
            channelSelector->add_item("Density", ObjectPaintChannel::OBJECTPAINTCHANNEL_DENSITY);
            channelSelector->add_item("Size", ObjectPaintChannel::OBJECTPAINTCHANNEL_SIZE);
            channelSelector->add_item("Set mix", ObjectPaintChannel::OBJECTPAINTCHANNEL_SETMIX);
            channelSelector->select(_objectPaintChannel);
            channelSelector->set_tooltip_text("Density: how many objects. Size: small to large within the size range. Set mix: share of objects from the second set.");
            channelSelector->connect("item_selected", Callable(this, "onObjectPaintChannelSelected"));
            _toolOptionsContainer->addRow("Paint", channelSelector);
            break;
        }
        default:
            break;
    }
}

void TerrainControlDock::upateSelectedTextureSet() {
    for (int i = 0; i < _texturesContainer->get_child_count(); i++) {
        Node *childNode = _texturesContainer->get_child(i);
        DockPreviewButton *previewButton = Object::cast_to<DockPreviewButton>(childNode);

        previewButton->set_pressed(i == _selectedTextureIndex);
    }
}

void TerrainControlDock::updateSelectedFoliage() {
    for (int i = 0; i < _foliagesContainer->get_child_count(); i++) {
        Node *childNode = _foliagesContainer->get_child(i);
        DockPreviewButton *previewButton = Object::cast_to<DockPreviewButton>(childNode);

        previewButton->set_pressed(i == _selectedFoliageIndex);
    }
}

void TerrainControlDock::updateSelectedObject() {
    for (int i = 0; i < _objectsContainer->get_child_count(); i++) {
        Node *childNode = _objectsContainer->get_child(i);
        DockPreviewButton *previewButton = Object::cast_to<DockPreviewButton>(childNode);

        previewButton->set_pressed(i == _selectedObjectIndex);
    }
}

void TerrainControlDock::updateSelectedMetaInfo() {
    for (int i = 0; i < _metaInfoLayersContainer->get_child_count(); i++) {
        Node *childNode = _metaInfoLayersContainer->get_child(i);
        DockPreviewButton *previewButton = Object::cast_to<DockPreviewButton>(childNode);

        previewButton->set_pressed(i == _selectedMetaInfoIndex);
    }
}

void TerrainControlDock::updateSelectedColor() {
    _colorPickerButton->set_pick_color(_selectedColor);
}

void TerrainControlDock::onBrushSizeValueChange(const float value) {
    setBrushSize((int)value);
    emit_signal("brushSizeChanged", value);
}

void TerrainControlDock::onBrushStrengthValueChange(const float value) {
    setBrushStrength((float)value);
    emit_signal("brushStrengthChanged", value);
}

void TerrainControlDock::onSlopeAngleValueChange(const Vector2 value) {
    Vector2 slopeValue = Vector2(Utils::degreeAngleToSlopeFactor(value.x), Utils::degreeAngleToSlopeFactor(value.y));
    setSlopeValue(slopeValue);
    emit_signal("slopeValueChanged", slopeValue);
}

void TerrainControlDock::onSelectedBrushIndexChange(const int index) {
    setSelectedBrushIndex(index);
    emit_signal("brushSelected", index);
}

// Pressing a button selects the last used variant of its tool. Pressing the selected button toggles between + and -.
void TerrainControlDock::onToolPreviewPressed(const TerrainToolType entryTool) {
    const ToolCatalogEntry *entry = ToolCatalog::findEntry(entryTool);
    if (entry == nullptr) {
        return;
    }

    TerrainToolType toolType = ToolCatalog::getLastUsedTool(*entry);
    if (entry->isPaired() && ToolCatalog::findEntry(_selectedTool) == entry) {
        toolType = ToolCatalog::getAlternateTool(_selectedTool);
    }

    onSelectedToolTypeChange(toolType);
}

void TerrainControlDock::onSelectedToolTypeChange(const TerrainToolType toolType) {
    selectToolType(toolType);
    emit_signal("toolTypeSelected", toolType);
}

void TerrainControlDock::onSelectedTextureIndexChange(const int index) {
    setSelectedTextureIndex(index);
    emit_signal("textureSelected", index);
}

void TerrainControlDock::onSelectedFoliageIndexChange(const int index) {
    setSelectedFoliageIndex(index);
    emit_signal("foliageSelected", index);
}

void TerrainControlDock::onObjectPaintChannelSelected(const int index) {
    _objectPaintChannel = index;
    emit_signal("objectPaintChannelSelected", index);
}

// Both the selector and the switch land here; the mode is 0 when the switch is off, otherwise the selected view + 1
void TerrainControlDock::onDebugViewChanged(const Variant value) {
    int mode = _debugViewToggle->is_pressed() ? _debugViewSelector->get_selected() + 1 : 0;
    emit_signal("objectsDebugModeChanged", mode);
}

void TerrainControlDock::setObjectsDebugMode(const int value) {
    _debugViewToggle->set_pressed_no_signal(value > 0);
    if (value > 0) {
        _debugViewSelector->select(value - 1);
    }
}

void TerrainControlDock::onSelectedObjectIndexChange(const int index) {
    setSelectedObjectIndex(index);
    emit_signal("objectSelected", index);
}

void TerrainControlDock::onSelectedMetaInfoIndexChange(const int index) {
    setSelectedMetaInfoIndex(index);
    emit_signal("metaInfoSelected", index);
}

void TerrainControlDock::onSelectedColorChange(const Color value) {
    setSelectedColor(value);
    emit_signal("colorSelected", value);
}

void TerrainControlDock::setBrushSize(const int value) {
    _brushSizeSlider->set_value(value);
}

void TerrainControlDock::setBrushStrength(const float value) {
    _brushStrengthSlider->set_value(value);
}

void TerrainControlDock::setSlopeValue(const Vector2 value) {
    Vector2 angleValue = Vector2(Utils::slopeFactorToDegreeAngle(value.x), Utils::slopeFactorToDegreeAngle(value.y));
    _slopeValueAngleRangeSelector->set_rangeValue(angleValue);
}

void TerrainControlDock::setSelectedBrushIndex(const int index) {
    _selectedBrushIndex = index;

    updateSelectedBrush();
}

void TerrainControlDock::selectToolType(const TerrainToolType toolType) {
    _selectedTool = toolType;
    updateSelectedTerrainTool();
    updateToolOptions();
}

void TerrainControlDock::setSelectedTextureIndex(const int index) {
    _selectedTextureIndex = index;

    upateSelectedTextureSet();
}

void TerrainControlDock::setSelectedFoliageIndex(const int index) {
    _selectedFoliageIndex = index;

    updateSelectedFoliage();
}

void TerrainControlDock::setSelectedObjectIndex(const int index) {
    _selectedObjectIndex = index;

    updateSelectedObject();
}

void TerrainControlDock::setSelectedMetaInfoIndex(const int index) {
    _selectedMetaInfoIndex = index;

    updateSelectedMetaInfo();
}

void TerrainControlDock::setSelectedColor(const Color value) {
    _selectedColor = value;

    updateSelectedColor();
}

// This component has some complexe ui so I create a kinda of structure using {} for better visualization
void TerrainControlDock::buildLayout() {
    set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);

    MarginContainer *marginContainer = memnew(MarginContainer);
    marginContainer->set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);
    marginContainer->set((StringName)"theme_override_constants/margin_left", 5);
    marginContainer->set((StringName)"theme_override_constants/margin_top", 5);
    marginContainer->set((StringName)"theme_override_constants/margin_right", 5);
    marginContainer->set((StringName)"theme_override_constants/margin_bottom", 5);
    add_child(marginContainer);
    { // MarginContainer
        VSplitContainer *splitterContainer = memnew(VSplitContainer);
        marginContainer->add_child(splitterContainer);
        { // VBoxContainer
            TabContainer *tabContainer1 = memnew(TabContainer);
            tabContainer1->set_current_tab(0);
            tabContainer1->set_v_size_flags(SizeFlags::SIZE_EXPAND_FILL);
            splitterContainer->add_child(tabContainer1);
            { // TabContainer
                Control *toolsTab = memnew(Control);
                toolsTab->set_name("Tools");
                tabContainer1->add_child(toolsTab);
                { //Tab
                    MarginContainer *toolsMarginContainer = memnew(MarginContainer);
                    toolsMarginContainer->set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);
                    toolsMarginContainer->set((StringName)"theme_override_constants/margin_left", 10);
                    toolsMarginContainer->set((StringName)"theme_override_constants/margin_top", 10);
                    toolsMarginContainer->set((StringName)"theme_override_constants/margin_right", 10);
                    toolsMarginContainer->set((StringName)"theme_override_constants/margin_bottom", 10);
                    toolsTab->add_child(toolsMarginContainer);
                    { // MarginContainer
                        ScrollContainer *toolsScrollContainer = memnew(ScrollContainer);
                        toolsMarginContainer->add_child(toolsScrollContainer);
                        { // ScrollContainer
                            VBoxContainer *toolsVBoxContainer = memnew(VBoxContainer);
                            toolsVBoxContainer->set_h_size_flags(SizeFlags::SIZE_EXPAND_FILL);
                            toolsVBoxContainer->set_v_size_flags(SizeFlags::SIZE_EXPAND_FILL);
                            toolsScrollContainer->add_child(toolsVBoxContainer);
                            { // VBoxContainer
                                // One grid per tool category
                                for (int category = 0; category < ToolCategory::TOOLCATEGORY_COUNT; category++) {
                                    HFlowContainer *toolsGridContainer = memnew(HFlowContainer);
                                    toolsGridContainer->set_alignment(FlowContainer::AlignmentMode::ALIGNMENT_CENTER);
                                    toolsVBoxContainer->add_child(toolsGridContainer);
                                    { // HFlowContainer
                                        for (const ToolCatalogEntry &entry : ToolCatalog::getEntries()) {
                                            if (entry.category != category) continue;

                                            ToolPreview *toolPreview = memnew(ToolPreview);
                                            toolPreview->set_toolEntry(&entry);
                                            toolPreview->set_dimWhenInactive(true);
                                            toolsGridContainer->add_child(toolPreview);
                                            _toolPreviews.push_back(toolPreview);
                                        }
                                    }
                                }

                                ResponsiveGrid *brushSettingsGrid = memnew(ResponsiveGrid);
                                toolsVBoxContainer->add_child(brushSettingsGrid);
                                { // ResponsiveGrid
                                    _brushSizeSlider = memnew(HSlider);
                                    _brushSizeSlider->set_min(1.0);
                                    _brushSizeSlider->set_max(200.0);
                                    _brushSizeSlider->set_value(1.0);
                                    brushSettingsGrid->addRow("Brush size", _brushSizeSlider);

                                    _brushStrengthSlider = memnew(HSlider);
                                    _brushStrengthSlider->set_min(0.01);
                                    _brushStrengthSlider->set_max(1.0);
                                    _brushStrengthSlider->set_value(0.01);
                                    _brushStrengthSlider->set_step(0.01);
                                    brushSettingsGrid->addRow("Brush strength", _brushStrengthSlider);

                                    _slopeValueAngleRangeSelector = memnew(AngleRangeSelector);
                                    brushSettingsGrid->addRow("Slope angle limit", _slopeValueAngleRangeSelector);
                                }

                                _toolOptionsContainer = memnew(ResponsiveGrid);
                                _toolOptionsContainer->set_visible(false); // Only visible when the selected tool has options
                                toolsVBoxContainer->add_child(_toolOptionsContainer);

                                VBoxContainer *colorVBoxContainer = memnew(VBoxContainer);
                                toolsVBoxContainer->add_child(colorVBoxContainer);
                                { // VBoxContainer
                                    Label *label = memnew(Label);
                                    label->set_text("Color");
                                    colorVBoxContainer->add_child(label);

                                    _colorPickerButton = memnew(ColorPickerButton);
                                    _colorPickerButton->set_custom_minimum_size(Vector2(48, 48));
                                    _colorPickerButton->set_h_size_flags(Control::SizeFlags::SIZE_SHRINK_BEGIN);
                                    colorVBoxContainer->add_child(_colorPickerButton);
                                }

                                VBoxContainer *toolsBrushesVBoxContainer = memnew(VBoxContainer);
                                toolsVBoxContainer->add_child(toolsBrushesVBoxContainer);
                                { // VBoxContainer
                                    Label *label = memnew(Label);
                                    label->set_text("Brushes");
                                    toolsBrushesVBoxContainer->add_child(label);

                                    _brushesContainer = memnew(HFlowContainer);
                                    toolsBrushesVBoxContainer->add_child(_brushesContainer);
                                }

                                // Only one debug view can show at a time, so a single selector picks it and a switch turns it on
                                ResponsiveGrid *debugViewGrid = memnew(ResponsiveGrid);
                                toolsVBoxContainer->add_child(debugViewGrid);
                                { // ResponsiveGrid
                                    _debugViewSelector = memnew(OptionButton);
                                    _debugViewSelector->add_item("Object density");
                                    _debugViewSelector->add_item("Object size");
                                    _debugViewSelector->add_item("Object set mix");
                                    _debugViewSelector->set_tooltip_text("Shown for the selected object layer");
                                    _debugViewSelector->connect("item_selected", Callable(this, "onDebugViewChanged"));
                                    debugViewGrid->addRow("Debug view", _debugViewSelector);

                                    _debugViewToggle = memnew(CheckButton);
                                    _debugViewToggle->connect("toggled", Callable(this, "onDebugViewChanged"));
                                    debugViewGrid->addRow("Show debug view", _debugViewToggle, false);
                                }
                            }
                        }
                    }
                }
            }

            TabContainer *tabContainer2 = memnew(TabContainer);
            tabContainer2->set_current_tab(0);
            tabContainer2->set_custom_minimum_size(Vector2(0, 100));
            splitterContainer->add_child(tabContainer2);
            { // TabContainer
                Control *texturesTab = memnew(Control);
                texturesTab->set_name("Textures");
                tabContainer2->add_child(texturesTab);
                { // Tab
                    MarginContainer *texturesMarginContainer = memnew(MarginContainer);
                    texturesMarginContainer->set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);
                    texturesTab->add_child(texturesMarginContainer);
                    { // MarginContainer
                        _texturesContainer = memnew(HFlowContainer);
                        texturesMarginContainer->add_child(_texturesContainer);
                    }
                }

                Control *foliagesTab = memnew(Control);
                foliagesTab->set_name("Foliages");
                tabContainer2->add_child(foliagesTab);
                { // Tab
                    MarginContainer *foliagesMarginContainer = memnew(MarginContainer);
                    foliagesMarginContainer->set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);
                    foliagesTab->add_child(foliagesMarginContainer);
                    { // MarginContainer
                        _foliagesContainer = memnew(HFlowContainer);
                        foliagesMarginContainer->add_child(_foliagesContainer);
                    }
                }

                Control *objectsTab = memnew(Control);
                objectsTab->set_name("Objects");
                tabContainer2->add_child(objectsTab);
                { // Tab
                    MarginContainer *objectsMarginContainer = memnew(MarginContainer);
                    objectsMarginContainer->set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);
                    objectsTab->add_child(objectsMarginContainer);
                    { // MarginContainer
                        _objectsContainer = memnew(HFlowContainer);
                        objectsMarginContainer->add_child(_objectsContainer);
                    }
                }

                Control *metaInfoTab = memnew(Control);
                metaInfoTab->set_name("MetaInfo");
                tabContainer2->add_child(metaInfoTab);
                { // Tab
                    MarginContainer *metaInfoMarginContainer = memnew(MarginContainer);
                    metaInfoMarginContainer->set_anchors_and_offsets_preset(LayoutPreset::PRESET_FULL_RECT);
                    metaInfoTab->add_child(metaInfoMarginContainer);
                    { // MarginContainer
                        _metaInfoLayersContainer = memnew(HFlowContainer);
                        metaInfoMarginContainer->add_child(_metaInfoLayersContainer);
                    }
                }
            }
        }
    }
}