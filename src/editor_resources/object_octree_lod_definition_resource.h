#ifndef OBJECT_OCTREE_LOD_DEFINITION_RESOURCE
#define OBJECT_OCTREE_LOD_DEFINITION_RESOURCE

#include <godot_cpp/classes/resource.hpp>

using namespace godot;

class ObjectOctreeLODDefinitionResource : public Resource {
    GDCLASS(ObjectOctreeLODDefinitionResource, Resource);

private:
    float _maxDistance = 0;
    bool _addCollision = false;
    float _keepFraction = 1;

protected:
    static void _bind_methods();

public:
    ObjectOctreeLODDefinitionResource();
    ~ObjectOctreeLODDefinitionResource();

    float get_maxDistance() const;
    void set_maxDistance(const float value);

    bool get_addCollision() const;
    void set_addCollision(const bool value);

    float get_keepFraction() const;
    void set_keepFraction(const float value);
};
#endif