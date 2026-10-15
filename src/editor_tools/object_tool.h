#ifndef OBJECT_TOOL_H
#define OBJECT_TOOL_H

#include "tool_base.h"
#include "../misc/hash_utils.h"

using namespace godot;

class ObjectTool : public ToolBase{
    GDCLASS(ObjectTool, ToolBase);

private:
    // Share of the full range a dab moves at full brush strength
    static constexpr float PaintRate = 0.1f;

    int _selectedObjectIndex = -1;
    ObjectPaintChannel _paintChannel = ObjectPaintChannel::OBJECTPAINTCHANNEL_DENSITY;
    std::unordered_set<Ref<ZoneResource>> _sculptedZones = std::unordered_set<Ref<ZoneResource>>();

protected:
    static void _bind_methods();

    Ref<Image> getToolCurrentImage(Ref<ZoneResource> zone) override;
    void beginPaint() override;
    void endPaint() override;

    Color getPaintedColor(TerrainToolType toolType, Color currentPixel, float pixelBrushStrength, float brushStrength) const;

public:
    ObjectTool();
    ~ObjectTool();

    void paint(TerrainToolType toolType, Ref<Image> brushImage, int brushSize, float brushStrength, Vector2 slopeValue, Vector2 imagePosition) override;

    void updateSelectedObjectIndex(int value);
    void updatePaintChannel(ObjectPaintChannel value);
};
#endif