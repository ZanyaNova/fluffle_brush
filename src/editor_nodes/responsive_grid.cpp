#include "responsive_grid.h"

#include <godot_cpp/classes/label.hpp>
#include <godot_cpp/core/math.hpp>

using namespace godot;

void ResponsiveGrid::_bind_methods() {}

void ResponsiveGrid::_notification(const int what) {
    if (what == NOTIFICATION_RESIZED || what == NOTIFICATION_THEME_CHANGED) {
        updateLayout();
    }
}

ResponsiveGrid::ResponsiveGrid() {
    set_columns(2);
    set_h_size_flags(SizeFlags::SIZE_EXPAND_FILL);
}

ResponsiveGrid::~ResponsiveGrid() {}

void ResponsiveGrid::addRow(const String &name, Control *control, const bool expand) {
    Label *label = memnew(Label);
    label->set_text(name);
    label->set_v_size_flags(SizeFlags::SIZE_SHRINK_CENTER);
    add_child(label);

    control->set_h_size_flags(expand ? SizeFlags::SIZE_EXPAND_FILL : SizeFlags::SIZE_SHRINK_BEGIN);
    add_child(control);

    updateLayout();
}

void ResponsiveGrid::clearRows() {
    while (get_child_count() > 0) {
        Node *child = get_child(0);
        remove_child(child);
        child->queue_free();
    }
}

// Switches to one column when the longest name plus the minimum control width does not fit in the grid width
void ResponsiveGrid::updateLayout() {
    float labelsWidth = 0;
    float controlsWidth = MinControlWidth;
    for (int i = 0; i < get_child_count(); i += 2) {
        Control *label = Object::cast_to<Control>(get_child(i));
        if (label != nullptr) {
            labelsWidth = Math::max(labelsWidth, label->get_combined_minimum_size().x);
        }

        Control *control = i + 1 < get_child_count() ? Object::cast_to<Control>(get_child(i + 1)) : nullptr;
        if (control != nullptr) {
            controlsWidth = Math::max(controlsWidth, control->get_combined_minimum_size().x);
        }
    }

    float width = get_size().x;
    if (width > 0) {
        _wide = width >= labelsWidth + controlsWidth + get_theme_constant("h_separation", "GridContainer");
    }

    set_columns(_wide ? 2 : 1);

    for (int i = 0; i < get_child_count(); i += 2) {
        Label *label = Object::cast_to<Label>(get_child(i));
        if (label != nullptr) {
            label->set_h_size_flags(_wide ? SizeFlags::SIZE_SHRINK_END : SizeFlags::SIZE_FILL);
            label->set_horizontal_alignment(_wide ? HorizontalAlignment::HORIZONTAL_ALIGNMENT_RIGHT : HorizontalAlignment::HORIZONTAL_ALIGNMENT_LEFT);
        }
    }
}
