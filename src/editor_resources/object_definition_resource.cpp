#include "object_definition_resource.h"

using namespace godot;

void ObjectDefinitionResource::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_strategy"), &ObjectDefinitionResource::get_strategy);
    ClassDB::bind_method(D_METHOD("set_strategy", "value"), &ObjectDefinitionResource::set_strategy);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "strategy", PROPERTY_HINT_ENUM, "PackedScenes:1,OctreeMultiMeshes:2"), "set_strategy", "get_strategy");

    ClassDB::bind_method(D_METHOD("get_objectFrequency"), &ObjectDefinitionResource::get_objectFrequency);
    ClassDB::bind_method(D_METHOD("set_objectFrequency", "value"), &ObjectDefinitionResource::set_objectFrequency);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "objectFrequency"), "set_objectFrequency", "get_objectFrequency");

    ClassDB::bind_method(D_METHOD("get_randomRange"), &ObjectDefinitionResource::get_randomRange);
    ClassDB::bind_method(D_METHOD("set_randomRange", "value"), &ObjectDefinitionResource::set_randomRange);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "randomRange"), "set_randomRange", "get_randomRange");

    ClassDB::bind_method(D_METHOD("get_noiseTexture"), &ObjectDefinitionResource::get_noiseTexture);
    ClassDB::bind_method(D_METHOD("set_noiseTexture", "value"), &ObjectDefinitionResource::set_noiseTexture);
    ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "noiseTexture", PROPERTY_HINT_RESOURCE_TYPE, "Texture2D"), "set_noiseTexture", "get_noiseTexture");

    ClassDB::bind_method(D_METHOD("get_randomRotation"), &ObjectDefinitionResource::get_randomRotation);
    ClassDB::bind_method(D_METHOD("set_randomRotation", "value"), &ObjectDefinitionResource::set_randomRotation);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "randomRotation"), "set_randomRotation", "get_randomRotation");

    ClassDB::bind_method(D_METHOD("get_randomRotationMin"), &ObjectDefinitionResource::get_randomRotationMin);
    ClassDB::bind_method(D_METHOD("set_randomRotationMin", "value"), &ObjectDefinitionResource::set_randomRotationMin);
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "randomRotationMin"), "set_randomRotationMin", "get_randomRotationMin");

    ClassDB::bind_method(D_METHOD("get_randomRotationMax"), &ObjectDefinitionResource::get_randomRotationMax);
    ClassDB::bind_method(D_METHOD("set_randomRotationMax", "value"), &ObjectDefinitionResource::set_randomRotationMax);
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "randomRotationMax"), "set_randomRotationMax", "get_randomRotationMax");

    ClassDB::bind_method(D_METHOD("get_randomSize"), &ObjectDefinitionResource::get_randomSize);
    ClassDB::bind_method(D_METHOD("set_randomSize", "value"), &ObjectDefinitionResource::set_randomSize);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "randomSize"), "set_randomSize", "get_randomSize");

    ClassDB::bind_method(D_METHOD("get_randomSizeFactorMin"), &ObjectDefinitionResource::get_randomSizeFactorMin);
    ClassDB::bind_method(D_METHOD("set_randomSizeFactorMin", "value"), &ObjectDefinitionResource::set_randomSizeFactorMin);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "randomSizeFactorMin"), "set_randomSizeFactorMin", "get_randomSizeFactorMin");

    ClassDB::bind_method(D_METHOD("get_randomSizeFactorMax"), &ObjectDefinitionResource::get_randomSizeFactorMax);
    ClassDB::bind_method(D_METHOD("set_randomSizeFactorMax", "value"), &ObjectDefinitionResource::set_randomSizeFactorMax);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "randomSizeFactorMax"), "set_randomSizeFactorMax", "get_randomSizeFactorMax");
   
    ClassDB::bind_method(D_METHOD("get_objectScenes"), &ObjectDefinitionResource::get_objectScenes);
    ClassDB::bind_method(D_METHOD("set_objectScenes", "value"), &ObjectDefinitionResource::set_objectScenes);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "objectScenes", PROPERTY_HINT_TYPE_STRING, "24/17:PackedScene"), "set_objectScenes", "get_objectScenes");

    ClassDB::bind_method(D_METHOD("get_lodList"), &ObjectDefinitionResource::get_lodList);
    ClassDB::bind_method(D_METHOD("set_lodList", "value"), &ObjectDefinitionResource::set_lodList);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "lodList", PROPERTY_HINT_TYPE_STRING, "24/17:ObjectOctreeLODDefinitionResource"), "set_lodList", "get_lodList");

    ClassDB::bind_method(D_METHOD("get_lodMeshes"), &ObjectDefinitionResource::get_lodMeshes);
    ClassDB::bind_method(D_METHOD("set_lodMeshes", "value"), &ObjectDefinitionResource::set_lodMeshes);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "lodMeshes", PROPERTY_HINT_TYPE_STRING, "24/17:ObjectOctreeLODMeshesDefinitionResource"), "set_lodMeshes", "get_lodMeshes");

    ClassDB::bind_method(D_METHOD("get_updateDistanceThreshold"), &ObjectDefinitionResource::get_updateDistanceThreshold);
    ClassDB::bind_method(D_METHOD("set_updateDistanceThreshold", "value"), &ObjectDefinitionResource::set_updateDistanceThreshold);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "updateDistanceThreshold"), "set_updateDistanceThreshold", "get_updateDistanceThreshold");

    ClassDB::bind_method(D_METHOD("get_updateTimeFrequency"), &ObjectDefinitionResource::get_updateTimeFrequency);
    ClassDB::bind_method(D_METHOD("set_updateTimeFrequency", "value"), &ObjectDefinitionResource::set_updateTimeFrequency);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "updateTimeFrequency"), "set_updateTimeFrequency", "get_updateTimeFrequency");

    ClassDB::bind_method(D_METHOD("get_visualInstanceLayers"), &ObjectDefinitionResource::get_visualInstanceLayers);
    ClassDB::bind_method(D_METHOD("set_visualInstanceLayers", "value"), &ObjectDefinitionResource::set_visualInstanceLayers);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "visualInstanceLayers", PROPERTY_HINT_LAYERS_3D_RENDER), "set_visualInstanceLayers", "get_visualInstanceLayers");

    ClassDB::bind_method(D_METHOD("get_placementSeed"), &ObjectDefinitionResource::get_placementSeed);
    ClassDB::bind_method(D_METHOD("set_placementSeed", "value"), &ObjectDefinitionResource::set_placementSeed);
    ADD_PROPERTY(PropertyInfo(Variant::INT, "placementSeed"), "set_placementSeed", "get_placementSeed");

    // Objects per 100 m² where the painted density is full. A texel holds at most one object, so 100 is the ceiling.
    ClassDB::bind_method(D_METHOD("get_maxDensity"), &ObjectDefinitionResource::get_maxDensity);
    ClassDB::bind_method(D_METHOD("set_maxDensity", "value"), &ObjectDefinitionResource::set_maxDensity);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "maxDensity", PROPERTY_HINT_RANGE, "0,100,0.1"), "set_maxDensity", "get_maxDensity");

    // How far each object's size strays from the painted size: 0 = exactly the painted size, 1 = fully random within the size range
    ClassDB::bind_method(D_METHOD("get_sizeSpread"), &ObjectDefinitionResource::get_sizeSpread);
    ClassDB::bind_method(D_METHOD("set_sizeSpread", "value"), &ObjectDefinitionResource::set_sizeSpread);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sizeSpread", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_sizeSpread", "get_sizeSpread");

    // Second set of objects; the painted set mix picks between the two sets per object
    ClassDB::bind_method(D_METHOD("get_objectScenesSet2"), &ObjectDefinitionResource::get_objectScenesSet2);
    ClassDB::bind_method(D_METHOD("set_objectScenesSet2", "value"), &ObjectDefinitionResource::set_objectScenesSet2);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "objectScenesSet2", PROPERTY_HINT_TYPE_STRING, "24/17:PackedScene"), "set_objectScenesSet2", "get_objectScenesSet2");

    ClassDB::bind_method(D_METHOD("get_lodMeshesSet2"), &ObjectDefinitionResource::get_lodMeshesSet2);
    ClassDB::bind_method(D_METHOD("set_lodMeshesSet2", "value"), &ObjectDefinitionResource::set_lodMeshesSet2);
    ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "lodMeshesSet2", PROPERTY_HINT_TYPE_STRING, "24/17:ObjectOctreeLODMeshesDefinitionResource"), "set_lodMeshesSet2", "get_lodMeshesSet2");
}

ObjectDefinitionResource::ObjectDefinitionResource() {
    _strategy = ObjectStrategy::OBJECTSTRATEGY_PACKEDSCENES;
    _objectFrequency = -1;
    _randomRange = 1;
    _randomSize = false;
    _randomSizeFactorMin = 0.2;
    _randomSizeFactorMax = 1.2;
    _updateDistanceThreshold = 1;
    _updateTimeFrequency = 0.1;
    _visualInstanceLayers = 1;
    _maxDensity = 4;
    _sizeSpread = 0.3;
    _randomRotation = false;
    _randomRotationMin = Vector3(0, 0, 0); 
    _randomRotationMax = Vector3(0, 360.0, 0);
    _noiseTexture = Ref<Texture2D>(nullptr);
    _objectScenes = TypedArray<Ref<PackedScene>>();
    _lodList = TypedArray<Ref<ObjectOctreeLODDefinitionResource>>();
    _lodMeshes = TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>>();
}

ObjectDefinitionResource::~ObjectDefinitionResource() {}

void ObjectDefinitionResource::_validate_property(PropertyInfo &property) const {
    static const TypedArray<StringName> PackedScenesProperties = {
        "objectFrequency",
        "randomRange",
        "noiseTexture",
    };

    static const TypedArray<StringName> OctreeMultiMeshesProperties = {
        "placementSeed",
        "maxDensity",
        "objectScenesSet2",
        "lodMeshesSet2",
        "lodList",
        "lodMeshes",
        "updateDistanceThreshold",
        "updateTimeFrequency",
        "visualInstanceLayers",
    };

    if (_strategy == ObjectStrategy::OBJECTSTRATEGY_PACKEDSCENES) {
        if (OctreeMultiMeshesProperties.has(property.name)) {
            property.usage = PROPERTY_USAGE_NO_EDITOR;
        } else if (PackedScenesProperties.has(property.name)) {
            property.usage = PROPERTY_USAGE_DEFAULT;
        }
    } else if (_strategy == ObjectStrategy::OBJECTSTRATEGY_OCTREEMULTIMESHES) {
        if (OctreeMultiMeshesProperties.has(property.name)) {
            property.usage = PROPERTY_USAGE_DEFAULT;
        } else if (PackedScenesProperties.has(property.name)) {
            property.usage = PROPERTY_USAGE_NO_EDITOR;
        }
    } 

    if (property.name == StringName("randomRotationMin") || property.name == StringName("randomRotationMax")) {
        property.usage = (_randomRotation ? PROPERTY_USAGE_DEFAULT : PROPERTY_USAGE_NO_EDITOR);
    } 

    if (property.name == StringName("randomSizeFactorMin") || property.name == StringName("randomSizeFactorMax") || property.name == StringName("sizeSpread")) {
        property.usage = (_randomSize ? PROPERTY_USAGE_DEFAULT : PROPERTY_USAGE_NO_EDITOR);
    } 
}

ObjectStrategy ObjectDefinitionResource::get_strategy() const {
    return _strategy;
}
void ObjectDefinitionResource::set_strategy(const ObjectStrategy value) {
    _strategy = value;
    notify_property_list_changed();
}

int ObjectDefinitionResource::get_objectFrequency() const {
    return _objectFrequency;
}
void ObjectDefinitionResource::set_objectFrequency(const int value) {
    _objectFrequency = value;
}

float ObjectDefinitionResource::get_randomRange() const {
    return _randomRange;
}
void ObjectDefinitionResource::set_randomRange(const float value) {
    _randomRange = value;
}

Ref<Texture2D> ObjectDefinitionResource::get_noiseTexture() const {
    return _noiseTexture;
}
void ObjectDefinitionResource::set_noiseTexture(const Ref<Texture2D> &value) {
    _noiseTexture = value;
}

bool ObjectDefinitionResource::get_randomRotation() const {
    return _randomRotation;
}
void ObjectDefinitionResource::set_randomRotation(const bool value) {
    _randomRotation = value;
    emit_changed();
    notify_property_list_changed();
}

Vector3 ObjectDefinitionResource::get_randomRotationMin() const {
    return _randomRotationMin;
}
void ObjectDefinitionResource::set_randomRotationMin(const Vector3 value) {
    _randomRotationMin = value;
    emit_changed();
}

Vector3 ObjectDefinitionResource::get_randomRotationMax() const {
    return _randomRotationMax;
}
void ObjectDefinitionResource::set_randomRotationMax(const Vector3 value) {
    _randomRotationMax = value;
    emit_changed();
}

bool ObjectDefinitionResource::get_randomSize() const {
    return _randomSize;
}
void ObjectDefinitionResource::set_randomSize(const bool value) {
    _randomSize = value;
    emit_changed();
    notify_property_list_changed();
}

float ObjectDefinitionResource::get_randomSizeFactorMin() const {
    return _randomSizeFactorMin;
}
void ObjectDefinitionResource::set_randomSizeFactorMin(const float value) {
    _randomSizeFactorMin = value;
    emit_changed();
}

float ObjectDefinitionResource::get_randomSizeFactorMax() const {
    return _randomSizeFactorMax;
}
void ObjectDefinitionResource::set_randomSizeFactorMax(const float value) {
    _randomSizeFactorMax = value;
    emit_changed();
}

TypedArray<Ref<PackedScene>> ObjectDefinitionResource::get_objectScenes() const {
    return _objectScenes;
}
void ObjectDefinitionResource::set_objectScenes(const TypedArray<Ref<PackedScene>> &value) {
    _objectScenes = value;
}

TypedArray<Ref<ObjectOctreeLODDefinitionResource>> ObjectDefinitionResource::get_lodList() const {
    return _lodList;
}
void ObjectDefinitionResource::set_lodList(const TypedArray<Ref<ObjectOctreeLODDefinitionResource>> &value) {
    _lodList = value;
}

TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>> ObjectDefinitionResource::get_lodMeshes() const {
    return _lodMeshes;
}
void ObjectDefinitionResource::set_lodMeshes(const TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>> &value) {
    _lodMeshes = value;
}

float ObjectDefinitionResource::get_updateDistanceThreshold() const {
    return _updateDistanceThreshold;
}
void ObjectDefinitionResource::set_updateDistanceThreshold(const float value) {
    _updateDistanceThreshold = value;
}

float ObjectDefinitionResource::get_updateTimeFrequency() const {
    return _updateTimeFrequency;
}
void ObjectDefinitionResource::set_updateTimeFrequency(const float value) {
    _updateTimeFrequency = value;
}

int ObjectDefinitionResource::get_visualInstanceLayers() const {
    return _visualInstanceLayers;
}
void ObjectDefinitionResource::set_visualInstanceLayers(const int value) {
    _visualInstanceLayers = value;
}


int ObjectDefinitionResource::get_placementSeed() const {
    return _placementSeed;
}
void ObjectDefinitionResource::set_placementSeed(const int value) {
    _placementSeed = value;
    emit_changed();
}

float ObjectDefinitionResource::get_maxDensity() const {
    return _maxDensity;
}
void ObjectDefinitionResource::set_maxDensity(const float value) {
    _maxDensity = value;
    emit_changed();
}

float ObjectDefinitionResource::get_sizeSpread() const {
    return _sizeSpread;
}
void ObjectDefinitionResource::set_sizeSpread(const float value) {
    _sizeSpread = value;
    emit_changed();
}

TypedArray<Ref<PackedScene>> ObjectDefinitionResource::get_objectScenesSet2() const {
    return _objectScenesSet2;
}
void ObjectDefinitionResource::set_objectScenesSet2(const TypedArray<Ref<PackedScene>> &value) {
    _objectScenesSet2 = value;
}

TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>> ObjectDefinitionResource::get_lodMeshesSet2() const {
    return _lodMeshesSet2;
}
void ObjectDefinitionResource::set_lodMeshesSet2(const TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>> &value) {
    _lodMeshesSet2 = value;
}
