#include "object_tool.h"
#include "../nodes/objects_base.h"
#include "../editor_resources/object_resource.h"
#include "../editor_resources/object_definition_resource.h"

using namespace godot;

void ObjectTool::_bind_methods() {}

ObjectTool::ObjectTool() {}

ObjectTool::~ObjectTool() {}

Ref<Image> ObjectTool::getToolCurrentImage(Ref<ZoneResource> zone) {
    return zone->get_objectsImage()[_selectedObjectIndex];
}

void ObjectTool::beginPaint() {
    ToolBase::beginPaint();

    _sculptedZones = std::unordered_set<Ref<ZoneResource>>();
}

void ObjectTool::endPaint() {
    ToolBase::endPaint();

    _sculptedZones = std::unordered_set<Ref<ZoneResource>>();
}

void ObjectTool::paint(TerrainToolType toolType, Ref<Image> brushImage, int brushSize, float brushStrength, Vector2 slopeValue, Vector2 imagePosition) {
    if (_selectedObjectIndex < 0) {
        return;
    }

    Ref<ObjectResource> currentObject = _terraBrush->get_objects()[_selectedObjectIndex];
    if (
        (currentObject->get_definition()->get_strategy() == ObjectStrategy::OBJECTSTRATEGY_PACKEDSCENES && currentObject->get_definition()->get_objectScenes().size() == 0) ||
        (currentObject->get_definition()->get_strategy() == ObjectStrategy::OBJECTSTRATEGY_OCTREEMULTIMESHES && currentObject->get_definition()->get_lodMeshes().size() == 0 && currentObject->get_definition()->get_objectScenes().size() == 0) ||
        // Only octree layers read density, size and set mix
        (currentObject->get_definition()->get_strategy() != ObjectStrategy::OBJECTSTRATEGY_OCTREEMULTIMESHES && (toolType == TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTADD || toolType == TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTREMOVE)) ||
        currentObject->get_hide()
    ) {
        return;
    }

    ObjectsBase *objectsNode = Object::cast_to<ObjectsBase>(_terraBrush->get_objectsContainer()->get_node_or_null(String::num_int64(_selectedObjectIndex)));

    forEachBrushPixel(brushImage, brushSize, slopeValue, imagePosition, ([&](ImageZoneInfo &imageZoneInfo, float pixelBrushStrength) {
        Ref<Image> heightmapImage = imageZoneInfo.zone->get_heightMapImage();
        Ref<Image> waterImage = nullptr;
        if (!_terraBrush->get_waterDefinition().is_null()) {
            waterImage = imageZoneInfo.zone->get_waterImage();
        }

        int xPosition = imageZoneInfo.zoneInfo.imagePosition.x;
        int yPosition = imageZoneInfo.zoneInfo.imagePosition.y;

        Color currentPixel = imageZoneInfo.image->get_pixel(xPosition, yPosition);
        Color newColor = currentPixel;

        if (pixelBrushStrength > 0) {
            newColor = getPaintedColor(toolType, currentPixel, pixelBrushStrength, brushStrength);

            if (newColor != currentPixel) {
                imageZoneInfo.image->set_pixel(xPosition, yPosition, newColor);
                objectsNode->refreshObjectAtPixel(xPosition, yPosition, imageZoneInfo.zone, heightmapImage, waterImage);
            }

            _sculptedZones.insert(imageZoneInfo.zone);
        }
    }));

    objectsNode->updateMeshesFromTool();

    if (_terraBrush->get_terrainZones()->get_objectsTexturesLayer() == _selectedObjectIndex) {
        for (Ref<ZoneResource> zone : _sculptedZones) {
            _terraBrush->get_terrainZones()->updateZoneObjectsTexture(zone);
        }
    }
}

void ObjectTool::updateSelectedObjectIndex(int value) {
    _selectedObjectIndex = value;
}

void ObjectTool::updatePaintChannel(ObjectPaintChannel value) {
    _paintChannel = value;
}

// Add and remove only set the density (alpha), so painted size and set mix survive. Painting moves the selected channel up or down.
Color ObjectTool::getPaintedColor(TerrainToolType toolType, Color currentPixel, float pixelBrushStrength, float brushStrength) const {
    Color newColor = currentPixel;
    switch (toolType) {
        case TerrainToolType::TERRAINTOOLTYPE_OBJECTADD:
            newColor.a = 1.0f;
            break;
        case TerrainToolType::TERRAINTOOLTYPE_OBJECTREMOVE:
            newColor.a = 0.0f;
            break;
        case TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTADD:
        case TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTREMOVE: {
            // The image stores 8 bits per channel, so work in whole levels. Every dab moves at least one level,
            // otherwise soft brush edges would never change anything.
            int levelStep = MAX((int) Math::round(PaintRate * brushStrength * pixelBrushStrength * 255.0f), 1);
            if (toolType == TerrainToolType::TERRAINTOOLTYPE_OBJECTPAINTREMOVE) {
                levelStep = -levelStep;
            }

            float &channel = _paintChannel == ObjectPaintChannel::OBJECTPAINTCHANNEL_SIZE ? newColor.r : _paintChannel == ObjectPaintChannel::OBJECTPAINTCHANNEL_SETMIX ? newColor.b : newColor.a;
            int currentLevel = (int) Math::round(channel * 255.0f);
            int newLevel = CLAMP(currentLevel + levelStep, 0, 255);
            if (newLevel == currentLevel) {
                return currentPixel;
            }

            // Image::set_pixel truncates when converting to 8 bits, so aim for the middle of the level
            channel = MIN((newLevel + 0.5f) / 255.0f, 1.0f);
            break;
        }
        default:
            break;
    }

    return newColor;
}