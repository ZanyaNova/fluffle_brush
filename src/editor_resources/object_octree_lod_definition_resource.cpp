#include "object_octree_lod_definition_resource.h"

using namespace godot;

void ObjectOctreeLODDefinitionResource::_bind_methods() {
    ClassDB::bind_method(D_METHOD("get_maxDistance"), &ObjectOctreeLODDefinitionResource::get_maxDistance);
    ClassDB::bind_method(D_METHOD("set_maxDistance", "value"), &ObjectOctreeLODDefinitionResource::set_maxDistance);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "maxDistance"), "set_maxDistance", "get_maxDistance");

    ClassDB::bind_method(D_METHOD("get_addCollision"), &ObjectOctreeLODDefinitionResource::get_addCollision);
    ClassDB::bind_method(D_METHOD("set_addCollision", "value"), &ObjectOctreeLODDefinitionResource::set_addCollision);
    ADD_PROPERTY(PropertyInfo(Variant::BOOL, "addCollision"), "set_addCollision", "get_addCollision");

    ClassDB::bind_method(D_METHOD("get_keepFraction"), &ObjectOctreeLODDefinitionResource::get_keepFraction);
    ClassDB::bind_method(D_METHOD("set_keepFraction", "value"), &ObjectOctreeLODDefinitionResource::set_keepFraction);
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "keepFraction", PROPERTY_HINT_RANGE, "0,1,0.01"), "set_keepFraction", "get_keepFraction");
}

ObjectOctreeLODDefinitionResource::ObjectOctreeLODDefinitionResource() {
    _maxDistance = 0;
    _keepFraction = 1;
    _addCollision = false;
}

ObjectOctreeLODDefinitionResource::~ObjectOctreeLODDefinitionResource() {}

float ObjectOctreeLODDefinitionResource::get_maxDistance() const {
    return _maxDistance;
}
void ObjectOctreeLODDefinitionResource::set_maxDistance(const float value) {
    _maxDistance = value;
    emit_changed();
}

bool ObjectOctreeLODDefinitionResource::get_addCollision() const {
    return _addCollision;
}
void ObjectOctreeLODDefinitionResource::set_addCollision(const bool value) {
    _addCollision = value;
    emit_changed();
}

float ObjectOctreeLODDefinitionResource::get_keepFraction() const {
    return _keepFraction;
}
void ObjectOctreeLODDefinitionResource::set_keepFraction(const float value) {
    _keepFraction = value;
    emit_changed();
}

