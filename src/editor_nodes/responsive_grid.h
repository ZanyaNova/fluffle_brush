#ifndef RESPONSIVE_GRID_H
#define RESPONSIVE_GRID_H

#include <godot_cpp/classes/grid_container.hpp>
#include <godot_cpp/classes/control.hpp>

using namespace godot;

// Rows of "name + control". Two columns (right-aligned name, control filling the rest) when the grid is wide enough,
// otherwise a single column with the name above the control.
class ResponsiveGrid : public GridContainer {
    GDCLASS(ResponsiveGrid, GridContainer);

private:
    static constexpr float MinControlWidth = 140.0f; // Width the control column needs for the two columns layout

    bool _wide = true;

    void updateLayout();

protected:
    static void _bind_methods();
    void _notification(const int what);

public:
    ResponsiveGrid();
    ~ResponsiveGrid();

    void addRow(const String &name, Control *control, const bool expand = true);
    void clearRows();
};
#endif
