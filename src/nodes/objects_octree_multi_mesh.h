#ifndef OBJECTS_OCTREE_MULTI_MESH_H
#define OBJECTS_OCTREE_MULTI_MESH_H

#include "../editor_resources/object_octree_lod_definition_resource.h"
#include "../editor_resources/zone_resource.h"
#include "../misc/thread_utils.h"
#include "octree/point_octree.h"
#include "objects_base.h"

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/static_body3d.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/collision_shape3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/shape3d.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/thread.hpp>
#include <godot_cpp/variant/typed_dictionary.hpp>

#include <unordered_set>
#include <unordered_map>
#include <vector>

using namespace godot;

class ObjectsOctreeNodeInfo : public RefCounted {
    GDCLASS(ObjectsOctreeNodeInfo, RefCounted);

private:
    int64_t _id;
    Vector2i _imagePosition = Vector2i();
    Vector3 _position = Vector3();
    int _meshIndex = 0;
    Vector3 _meshRotation = Vector3();
    float _meshSizeFactor = 0;
    CollisionShape3D* _collisionShape = nullptr;
    int _previousLodIndex = 0;
    bool _hidden = false;
    float _densityRank = 0; // Blue noise threshold over spawn chance, in [0, 1); low ranks survive lod thinning first

protected:
    static void _bind_methods();

public:
    ObjectsOctreeNodeInfo();
    ~ObjectsOctreeNodeInfo();

    int64_t get_id() const;
    void set_id(const int64_t value);

    Vector2i get_imagePosition() const;
    void set_imagePosition(const Vector2i value);

    Vector3 get_position() const;
    void set_position(const Vector3 value);

    int get_meshIndex() const;
    void set_meshIndex(const int value);

    Vector3 get_meshRotation() const;
    void set_meshRotation(const Vector3 value);

    float get_meshSizeFactor() const;
    void set_meshSizeFactor(const float value);

    CollisionShape3D* get_collisionShape() const;
    void set_collisionShape(const CollisionShape3D *value);

    int get_previousLodIndex() const;
    void set_previousLodIndex(const int value);

    bool get_hidden() const;
    void set_hidden(const bool value);

    float get_densityRank() const;
    void set_densityRank(const float value);
};

class ObjectsOctreeMultiMesh : public ObjectsBase {
    GDCLASS(ObjectsOctreeMultiMesh, ObjectsBase);

private:
    const int DecimateFactor = 5;

    // Each random property of an object draws from its own stream, so they don't correlate
    enum class RandomStream : uint32_t {
        JitterX = 0,
        JitterZ = 1,
        Variant = 2,
        Size = 3,
        RotationX = 4,
        RotationY = 5,
        RotationZ = 6,
        BlueNoiseOffsetX = 7,
        BlueNoiseOffsetY = 8,
        SetMix = 9,
    };

    // One MultiMeshInstance3D per mesh and lod level
    struct LODMeshInstance {
        Vector3 scale = Vector3(1, 1, 1);
        MultiMeshInstance3D *multiMeshInstance = nullptr;
    };

    struct CollisionShapeInfo {
        Ref<Shape3D> shape = nullptr;
        Vector3 offset = Vector3();
    };

    // Copied out of the lod resources so updates don't call into them for every object
    struct LODInfo {
        float maxDistance = 0;
        float keepFraction = 1;
        bool addCollision = false;
    };

    StaticBody3D *_staticBodyContainer = nullptr;
    Vector3 _lastUpdatedPosition = Vector3();
    float _updateTime = 0;
    Ref<PointOctree> _octree = nullptr;
    float _maxDistance = 0;
    std::vector<LODInfo> _sortedLODs = std::vector<LODInfo>();
    std::vector<CollisionShapeInfo> _collisionShapes = std::vector<CollisionShapeInfo>(); // Indexed by mesh index; a null shape means no collision
    std::vector<std::vector<LODMeshInstance>> _meshInstances = std::vector<std::vector<LODMeshInstance>>(); // Indexed by mesh index, then lod index
    int _set2MeshStart = 0; // Meshes of the first set come first; the second set's start at this index
    std::unordered_set<Ref<ObjectsOctreeNodeInfo>> _actualNodesWithCollision = std::unordered_set<Ref<ObjectsOctreeNodeInfo>>();
    Ref<CancellationSource> _cancellationTokenSource = nullptr;
    Ref<Thread> _objectsThread = nullptr;
    bool _initialized = false;
    int64_t _lastId = 0;
    std::unordered_map<uint64_t, Ref<ObjectsOctreeNodeInfo>> _nodesByTexel = std::unordered_map<uint64_t, Ref<ObjectsOctreeNodeInfo>>();
    bool _toolUpdatePending = false;
    bool _lodsChanged = false; // A lod definition changed; re-sort the lods on the next physics frame
    bool _placementChanged = false; // A placement setting changed; place the objects again on the next physics frame
    bool _placementsChangedQueued = false; // placements_changed is already deferred to the end of this frame
    std::vector<Ref<ObjectOctreeLODDefinitionResource>> _watchedLODs = std::vector<Ref<ObjectOctreeLODDefinitionResource>>();

    void initialize();
    void initializeSortedLODs();
    void initializeMeshesAndCollision();
    void initializeOctree();
    void clearMeshesAndCollision();
    void waitForObjectsThread();
    void watchDefinitionChanges();
    void onDefinitionChanged();
    void onLODDefinitionChanged();
    int getLODIndexForDistance(float distance) const;
    MultiMeshInstance3D *createMultiMeshInstance(Ref<Mesh> mesh, Ref<Material> materialOverride);
    void addMeshesFromLODMeshes(const TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>> &lodMeshes);
    void addMeshesFromScenes(const TypedArray<Ref<PackedScene>> &objectScenes);
    int getMeshIndexForPixel(int64_t globalX, int64_t globalY, float setMix) const;
    void updateMeshes(Vector3 sortPosition);
    void updateMeshesAsync();
    void assignMultiMesheInstances(const Ref<MultiMesh> &multiMesh, const PackedFloat32Array instances);
    MeshInstance3D* getMeshForSceneNode(Node *node);
    CollisionShape3D* getCollisionForSceneNode(Node *node);
    void calculateObjectPresenceForPixel(Ref<ZoneResource> zone, Ref<Image> heightmapImage, Ref<Image> waterImage, int x, int y, Color pixelValue);
    uint64_t getTexelKey(Vector2i zonePosition, int x, int y) const;
    float getRandomForPixel(int64_t globalX, int64_t globalY, RandomStream stream) const;
    float getBlueNoiseThreshold(int64_t globalX, int64_t globalY) const;
    bool isImagePositionInRange(float x, float y);
    float getObjectHeight(Ref<Image> heightmapImage, Ref<Image> waterImage, float imageX, float imageY);
    void queuePlacementsChanged();
    void emitPlacementsChanged();

protected:
    static void _bind_methods();
    void _notification(int what);

public:
    ObjectsOctreeMultiMesh();
    ~ObjectsOctreeMultiMesh();

    void _ready() override;
    void _physics_process(double delta) override;

    void updateMeshesFromTool() override;
    void updateObjectsHeight(TypedArray<Ref<ZoneResource>> zones) override;
    void refreshObjectAtPixel(int x, int y, Ref<ZoneResource> zone, Ref<Image> heightmapImage, Ref<Image> waterImage) override;
    Vector2 getHeightPositionForResolution(Vector2 position, int resolutionZoneSize);
    void hideObject(int64_t objectId);
    void showObject(int64_t objectId);
    Dictionary get_placements() const;
};
#endif
