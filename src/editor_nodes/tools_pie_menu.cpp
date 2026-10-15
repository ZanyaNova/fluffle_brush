 #include "tools_pie_menu.h"
 #include "tool_preview.h"
 #include "../terra_brush.h"
 #include "../misc/enums.h"

 #include <godot_cpp/classes/resource_loader.hpp>
 #include <godot_cpp/classes/node.hpp>

 using namespace godot;

void ToolsPieMenu::_bind_methods() {
    ClassDB::bind_method(D_METHOD("onToolSelected", "toolType"), &ToolsPieMenu::onToolSelected);
}

ToolsPieMenu::ToolsPieMenu() {

}

ToolsPieMenu::~ToolsPieMenu() {}

void ToolsPieMenu::_ready() {
    _pieMenu = memnew(PieMenu);
    _pieMenu->set_label("Tools");
    _pieMenu->set_anchors_and_offsets_preset(LayoutPreset::PRESET_TOP_LEFT);

    int previousCategory = -1;
    for (const ToolCatalogEntry &entry : ToolCatalog::getEntries()) {
        if (previousCategory != -1 && entry.category != previousCategory) {
            _pieMenu->add_child(memnew(Control)); // Splitter
        }
        previousCategory = entry.category;

        ToolPreview *toolPreview = memnew(ToolPreview);
        toolPreview->set_toolEntry(&entry);
        toolPreview->set_iconType(entry.plainPieIcon ? DockPreviewButton::IconType::Circle : DockPreviewButton::IconType::CircleWithSign);
        _pieMenu->add_child(toolPreview);
    }

    _pieMenu->add_child(memnew(Control)); // Splitter

    add_child(_pieMenu); // This is done at the end so the menu calculates the content in the _ready function

    for (int i = 0; i < _pieMenu->get_child_count(); i++) {
        Node *childNode = _pieMenu->get_child(i);

        ToolPreview *toolPreview = Object::cast_to<ToolPreview>(childNode);
        if (toolPreview != nullptr) {
            toolPreview->set_onSelect(Callable(this, "onToolSelected").bind(toolPreview->get_toolEntry()->addTool));
        }
    }
}

void ToolsPieMenu::set_onToolSelected(const Callable value) {
    _onToolSelected = value;
}

void ToolsPieMenu::set_selectedTool(const TerrainToolType value) {
    _selectedTool = value;
}

// Selects the last used variant of the tool, or toggles between + and - if the tool is already the selected one
void ToolsPieMenu::onToolSelected(const TerrainToolType entryTool) {
    const ToolCatalogEntry *entry = ToolCatalog::findEntry(entryTool);
    if (entry == nullptr) {
        return;
    }

    TerrainToolType toolType = ToolCatalog::getLastUsedTool(*entry);
    if (entry->isPaired() && ToolCatalog::findEntry(_selectedTool) == entry) {
        toolType = ToolCatalog::getAlternateTool(_selectedTool);
    }

    if (!_onToolSelected.is_null()) {
        _onToolSelected.call(toolType);
    }
}