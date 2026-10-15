#include "objects_octree_multi_mesh.h"
#include "../misc/zone_utils.h"
#include "../misc/utils.h"
#include "../misc/blue_noise.h"

#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/editor_interface.hpp>
#include <godot_cpp/classes/sub_viewport.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>

#include <algorithm>

using namespace godot;

void ObjectsOctreeMultiMesh::_bind_methods() {
    ClassDB::bind_method(D_METHOD("initialize"), &ObjectsOctreeMultiMesh::initialize);
    ClassDB::bind_method(D_METHOD("updateMeshesAsync"), &ObjectsOctreeMultiMesh::updateMeshesAsync);
    ClassDB::bind_method(D_METHOD("assignMultiMesheInstances", "multiMesh", "instances"), &ObjectsOctreeMultiMesh::assignMultiMesheInstances);
    ClassDB::bind_method(D_METHOD("onDefinitionChanged"), &ObjectsOctreeMultiMesh::onDefinitionChanged);
    ClassDB::bind_method(D_METHOD("onLODDefinitionChanged"), &ObjectsOctreeMultiMesh::onLODDefinitionChanged);
    ClassDB::bind_method(D_METHOD("get_placements"), &ObjectsOctreeMultiMesh::get_placements);

    ADD_SIGNAL(MethodInfo("placements_changed"));
}

void ObjectsOctreeMultiMesh::_notification(int what) {
    switch (what) {
        case NOTIFICATION_EXIT_TREE: {
            if (_objectsThread.is_valid()) {
                if (_cancellationTokenSource.is_valid()) {
                    _cancellationTokenSource->cancel();
                }
                _objectsThread->wait_to_finish();
            }

            _objectsThread.unref();
        } break;
    }
}

ObjectsOctreeMultiMesh::ObjectsOctreeMultiMesh() {
    _lastUpdatedPosition = Vector3(0, 0, 0);
    _updateTime = 0;
    _actualNodesWithCollision = std::unordered_set<Ref<ObjectsOctreeNodeInfo>>();
    _initialized = false;
}

ObjectsOctreeMultiMesh::~ObjectsOctreeMultiMesh() {}

void ObjectsOctreeMultiMesh::_ready() {
    if (_definition.is_null()) {
        return;
    }

    call_deferred("initialize");
}

void ObjectsOctreeMultiMesh::_physics_process(double delta) {
    if (!_initialized) {
        return;
    }

    // Paint calls only flag the update, so a stroke rebuilds the meshes at most once per physics frame
    if (_toolUpdatePending) {
        _toolUpdatePending = false;
        waitForObjectsThread();
        updateMeshesAsync();
    }

    // Settings edited in the inspector apply live; distances only re-sort, placement settings place everything again
    if (_lodsChanged || _placementChanged) {
        waitForObjectsThread();

        if (_lodsChanged) {
            _lodsChanged = false;
            initializeSortedLODs();
            _maxDistance = _sortedLODs.back().maxDistance;
        }

        if (_placementChanged) {
            _placementChanged = false;
            initializeOctree();
        }

        updateMeshesAsync();
    }

    _updateTime += (float) delta;
    if (_updateTime >= _definition->get_updateTimeFrequency()) {
        Camera3D *camera = nullptr;
        if (Engine::get_singleton()->is_editor_hint()) {
            camera = EditorInterface::get_singleton()->get_editor_viewport_3d()->get_camera_3d();
        }

        if (camera == nullptr && get_viewport() != nullptr) {
            camera = get_viewport()->get_camera_3d();
        }

        if (camera == nullptr) {
            return;
        }

        Vector3 currentPosition = to_local(camera->get_global_position());
        if (currentPosition.distance_to(_lastUpdatedPosition) > _definition->get_updateDistanceThreshold()) {
            updateMeshes(currentPosition);
        }

        _updateTime = 0;
    }
}

void ObjectsOctreeMultiMesh::initialize() {
    for (int i = 0; i < _definition->get_lodList().size(); i++) {
        if (Ref<ObjectOctreeLODDefinitionResource>(_definition->get_lodList()[i]).is_null()) {
            return;
        }
    }

    for (int i = 0; i < _definition->get_lodMeshes().size(); i++) {
        if (Ref<ObjectOctreeLODMeshesDefinitionResource>(_definition->get_lodMeshes()[i]).is_null()) {
            return;
        }
    }

    for (int i = 0; i < _definition->get_objectScenes().size(); i++) {
        if (Ref<PackedScene>(_definition->get_objectScenes()[i]).is_null()) {
            return;
        }
    }

    for (int i = 0; i < _definition->get_lodMeshesSet2().size(); i++) {
        if (Ref<ObjectOctreeLODMeshesDefinitionResource>(_definition->get_lodMeshesSet2()[i]).is_null()) {
            return;
        }
    }

    for (int i = 0; i < _definition->get_objectScenesSet2().size(); i++) {
        if (Ref<PackedScene>(_definition->get_objectScenesSet2()[i]).is_null()) {
            return;
        }
    }

    waitForObjectsThread();
    clearMeshesAndCollision();
    watchDefinitionChanges();

    initializeSortedLODs();
    initializeMeshesAndCollision();
    initializeOctree();
    _maxDistance = _sortedLODs.back().maxDistance;

    _staticBodyContainer = Object::cast_to<StaticBody3D>(get_node_or_null("StaticBody"));
    if (_staticBodyContainer != nullptr) {
        _staticBodyContainer->queue_free();
    }

    _staticBodyContainer = memnew(StaticBody3D);
    _staticBodyContainer->set_name("StaticBody");
    add_child(_staticBodyContainer);

    updateMeshes(_lastUpdatedPosition);

    _initialized = true;
}

void ObjectsOctreeMultiMesh::clearMeshesAndCollision() {
    for (std::vector<LODMeshInstance> &lodMeshInstances : _meshInstances) {
        for (LODMeshInstance &lodMeshInstance : lodMeshInstances) {
            if (lodMeshInstance.multiMeshInstance != nullptr) {
                lodMeshInstance.multiMeshInstance->queue_free();
            }
        }
    }

    _meshInstances.clear();
    _collisionShapes.clear();
    _set2MeshStart = 0;
    // The collision shapes themselves live under the StaticBody, which initialize() frees
    _actualNodesWithCollision.clear();
}

void ObjectsOctreeMultiMesh::watchDefinitionChanges() {
    Callable onDefinitionChangedCallable = Callable(this, "onDefinitionChanged");
    if (!_definition->is_connected("changed", onDefinitionChangedCallable)) {
        _definition->connect("changed", onDefinitionChangedCallable);
    }

    Callable onLODChangedCallable = Callable(this, "onLODDefinitionChanged");
    for (Ref<ObjectOctreeLODDefinitionResource> watchedLOD : _watchedLODs) {
        if (watchedLOD.is_valid() && watchedLOD->is_connected("changed", onLODChangedCallable)) {
            watchedLOD->disconnect("changed", onLODChangedCallable);
        }
    }

    _watchedLODs.clear();
    for (int i = 0; i < _definition->get_lodList().size(); i++) {
        Ref<ObjectOctreeLODDefinitionResource> lodDefinition = _definition->get_lodList()[i];
        lodDefinition->connect("changed", onLODChangedCallable);
        _watchedLODs.push_back(lodDefinition);
    }
}

void ObjectsOctreeMultiMesh::onDefinitionChanged() {
    _placementChanged = true;
}

void ObjectsOctreeMultiMesh::onLODDefinitionChanged() {
    _lodsChanged = true;
}

void ObjectsOctreeMultiMesh::waitForObjectsThread() {
    if (_objectsThread.is_valid() && _objectsThread->is_started()) {
        _objectsThread->wait_to_finish();
    }
}

void ObjectsOctreeMultiMesh::initializeSortedLODs() {
    _sortedLODs.clear();
    for (int i = 0; i < _definition->get_lodList().size(); i++) {
        Ref<ObjectOctreeLODDefinitionResource> lodDefinition = _definition->get_lodList()[i];

        LODInfo lodInfo = LODInfo();
        lodInfo.maxDistance = lodDefinition->get_maxDistance();
        lodInfo.keepFraction = lodDefinition->get_keepFraction();
        lodInfo.addCollision = lodDefinition->get_addCollision();
        _sortedLODs.push_back(lodInfo);
    }

    if (_sortedLODs.empty()) {
        LODInfo lodInfo = LODInfo();
        lodInfo.maxDistance = _zonesSize;
        lodInfo.addCollision = true;
        _sortedLODs.push_back(lodInfo);
    }

    std::stable_sort(_sortedLODs.begin(), _sortedLODs.end(), [](const LODInfo &lodA, const LODInfo &lodB) {
        return lodA.maxDistance < lodB.maxDistance;
    });
}

MultiMeshInstance3D *ObjectsOctreeMultiMesh::createMultiMeshInstance(Ref<Mesh> mesh, Ref<Material> materialOverride) {
    Ref<MultiMesh> multiMesh = memnew(MultiMesh);
    multiMesh->set_transform_format(MultiMesh::TransformFormat::TRANSFORM_3D);
    multiMesh->set_mesh(mesh);

    MultiMeshInstance3D *multiMeshInstance = memnew(MultiMeshInstance3D);
    multiMeshInstance->set_multimesh(multiMesh);
    multiMeshInstance->set_material_override(materialOverride);
    multiMeshInstance->set_layer_mask(_definition->get_visualInstanceLayers());

    add_child(multiMeshInstance);

    return multiMeshInstance;
}

void ObjectsOctreeMultiMesh::initializeMeshesAndCollision() {
    if (_definition->get_lodMeshes().size() > 0) {
        addMeshesFromLODMeshes(_definition->get_lodMeshes());
        _set2MeshStart = (int) _meshInstances.size();
        addMeshesFromLODMeshes(_definition->get_lodMeshesSet2());
    } else if (_definition->get_objectScenes().size() > 0) {
        addMeshesFromScenes(_definition->get_objectScenes());
        _set2MeshStart = (int) _meshInstances.size();
        addMeshesFromScenes(_definition->get_objectScenesSet2());
    } else {
        ERR_FAIL_MSG("You must define either the ObjectScenes or the LODMeshes");
    }
}

void ObjectsOctreeMultiMesh::addMeshesFromLODMeshes(const TypedArray<Ref<ObjectOctreeLODMeshesDefinitionResource>> &lodMeshes) {
    for (int i = 0; i < lodMeshes.size(); i++) {
        Ref<ObjectOctreeLODMeshesDefinitionResource> lodMeshDefinition = lodMeshes[i];

        std::vector<LODMeshInstance> lodMeshInstances = std::vector<LODMeshInstance>();
        for (Ref<ObjectOctreeLODMeshDefinitionResource> lodMesh : lodMeshDefinition->get_meshes()) {
            MultiMeshInstance3D *multiMeshInstance = createMultiMeshInstance(lodMesh->get_mesh(), lodMesh->get_materialOverride());
            multiMeshInstance->set_cast_shadows_setting(lodMesh->get_castShadow());

            LODMeshInstance lodMeshInstance = LODMeshInstance();
            lodMeshInstance.scale = lodMesh->get_scale();
            lodMeshInstance.multiMeshInstance = multiMeshInstance;
            lodMeshInstances.push_back(lodMeshInstance);
        }
        _meshInstances.push_back(lodMeshInstances);

        CollisionShapeInfo collisionShapeInfo = CollisionShapeInfo();
        if (!lodMeshDefinition->get_collisionShape().is_null()) {
            collisionShapeInfo.shape = lodMeshDefinition->get_collisionShape();
            collisionShapeInfo.offset = lodMeshDefinition->get_collisionOffset();
        }
        _collisionShapes.push_back(collisionShapeInfo);
    }
}

void ObjectsOctreeMultiMesh::addMeshesFromScenes(const TypedArray<Ref<PackedScene>> &objectScenes) {
    // Without lod definitions there is a single level
    int lodCount = _definition->get_lodList().size() == 0 ? 1 : _definition->get_lodList().size();

    for (int i = 0; i < objectScenes.size(); i++) {
        Ref<PackedScene> packedScene = objectScenes[i];
        Node3D *scene = Object::cast_to<Node3D>(packedScene->instantiate());

        CollisionShapeInfo collisionShapeInfo = CollisionShapeInfo();
        CollisionShape3D *collisionShape = getCollisionForSceneNode(scene);
        if (collisionShape != nullptr) {
            collisionShapeInfo.shape = collisionShape->get_shape();
            collisionShapeInfo.offset = collisionShape->get_position();
        }
        _collisionShapes.push_back(collisionShapeInfo);

        // Every lod level shows the scene's own mesh
        std::vector<LODMeshInstance> lodMeshInstances = std::vector<LODMeshInstance>();
        MeshInstance3D *meshInstance = getMeshForSceneNode(scene);
        if (meshInstance != nullptr) {
            for (int lodIndex = 0; lodIndex < lodCount; lodIndex++) {
                LODMeshInstance lodMeshInstance = LODMeshInstance();
                lodMeshInstance.scale = meshInstance->get_scale();
                lodMeshInstance.multiMeshInstance = createMultiMeshInstance(meshInstance->get_mesh(), meshInstance->get_material_override());
                lodMeshInstances.push_back(lodMeshInstance);
            }
        }
        _meshInstances.push_back(lodMeshInstances);

        // Only the mesh and shape resources are kept
        if (scene != nullptr) {
            memdelete(scene);
        }
    }
}

int ObjectsOctreeMultiMesh::getMeshIndexForPixel(int64_t globalX, int64_t globalY, float setMix) const {
    int set1Count = _set2MeshStart;
    int set2Count = (int) _meshInstances.size() - _set2MeshStart;

    // The set mix is the share of objects taken from the second set; an empty set is never picked
    bool useSet2 = set2Count > 0 && (set1Count == 0 || getRandomForPixel(globalX, globalY, RandomStream::SetMix) < setMix);
    int setStart = useSet2 ? _set2MeshStart : 0;
    int setCount = useSet2 ? set2Count : set1Count;

    return setStart + MIN((int) (getRandomForPixel(globalX, globalY, RandomStream::Variant) * setCount), setCount - 1);
}

void ObjectsOctreeMultiMesh::initializeOctree() {
    _octree = Ref<PointOctree>(memnew(PointOctree));
    _octree->init(15, Vector3(0, 0, 0), 1);
    _nodesByTexel.clear();

    for (int zoneIndex = 0; zoneIndex < _terrainZones->get_zones().size(); zoneIndex++) {
        Ref<ZoneResource> zone = _terrainZones->get_zones()[zoneIndex];

        Ref<Image> heightmapImage = zone->get_heightMapImage();
        Ref<Image> waterImage;

        if (!zone->get_waterImage().is_null()) {
            waterImage = zone->get_waterImage();
        }

        Ref<Image> imageTexture = zone->get_objectsImage()[_objectsIndex];

        // Load all the objects from the image
        Ref<Image> objectsImage = imageTexture;

        for (int x = 0; x < objectsImage->get_width(); x++) {
            for (int y = 0; y < objectsImage->get_height(); y++) {
                Color objectPixel = objectsImage->get_pixel(x, y);
                calculateObjectPresenceForPixel(
                    zone,
                    heightmapImage,
                    waterImage,
                    x,
                    y,
                    objectPixel
                );
            }
        }
    }

    queuePlacementsChanged();
}

// Sorts LODs from sortPosition; it is stored only once the previous update has stopped reading it
void ObjectsOctreeMultiMesh::updateMeshes(Vector3 sortPosition) {
    if (_loadInThread) {
        if (_objectsThread.is_valid()) {
            if (_cancellationTokenSource.is_valid()) {
                _cancellationTokenSource->cancel();
            }
            _objectsThread->wait_to_finish();
        }

        _lastUpdatedPosition = sortPosition;

        _cancellationTokenSource = memnew(CancellationSource);

        _objectsThread.instantiate();
        _objectsThread->start(Callable(this, "updateMeshesAsync"));
    } else {
        _lastUpdatedPosition = sortPosition;
        updateMeshesAsync();
    }
}

int ObjectsOctreeMultiMesh::getLODIndexForDistance(float distance) const {
    for (int i = 0; i < (int) _sortedLODs.size(); i++) {
        if (_sortedLODs[i].maxDistance >= distance) {
            return i;
        }
    }

    return -1;
}

void ObjectsOctreeMultiMesh::updateMeshesAsync() {
    Ref<CancellationToken> cancellationToken = nullptr;
    if (!_cancellationTokenSource.is_null()) {
        cancellationToken = _cancellationTokenSource->getToken();
    }

    if (!cancellationToken.is_null() && cancellationToken->isCancellationRequested()) return;

    if (_sortedLODs.empty() || _meshInstances.empty()) {
        return;
    }

    // One transform buffer per mesh and lod level, 12 floats per object
    std::vector<std::vector<std::vector<float>>> buffers = std::vector<std::vector<std::vector<float>>>(_meshInstances.size());
    for (size_t meshIndex = 0; meshIndex < _meshInstances.size(); meshIndex++) {
        buffers[meshIndex].resize(_meshInstances[meshIndex].size());
    }

    std::vector<Ref<RefCounted>> nodes = _octree->getNearby(_lastUpdatedPosition, _maxDistance);
    std::unordered_set<ObjectsOctreeNodeInfo*> nodesKeepingCollision = std::unordered_set<ObjectsOctreeNodeInfo*>();
    for (Ref<ObjectsOctreeNodeInfo> nodeInfo : nodes) {
        if (!cancellationToken.is_null() && cancellationToken->isCancellationRequested()) return;

        if (nodeInfo->get_hidden()) {
            continue;
        }

        int lodIndex = getLODIndexForDistance(nodeInfo->get_position().distance_to(_lastUpdatedPosition));
        int meshIndex = nodeInfo->get_meshIndex();
        // A missing lod index or lod mesh means nothing is shown at this distance
        if (lodIndex < 0 || meshIndex >= (int) _meshInstances.size() || lodIndex >= (int) _meshInstances[meshIndex].size()) {
            continue;
        }

        const LODInfo &lodInfo = _sortedLODs[lodIndex];
        // A lod level can keep only a share of the objects; thinning by rank keeps the survivors evenly spread
        if (nodeInfo->get_densityRank() >= lodInfo.keepFraction) {
            continue;
        }

        Vector3 scale = _meshInstances[meshIndex][lodIndex].scale * nodeInfo->get_meshSizeFactor();
        Basis basis = Basis(Quaternion::from_euler(nodeInfo->get_meshRotation())).scaled(scale);
        Vector3 position = nodeInfo->get_position();
        buffers[meshIndex][lodIndex].insert(buffers[meshIndex][lodIndex].end(), {
            basis.rows[0].x, basis.rows[0].y, basis.rows[0].z, position.x,
            basis.rows[1].x, basis.rows[1].y, basis.rows[1].z, position.y,
            basis.rows[2].x, basis.rows[2].y, basis.rows[2].z, position.z
        });

        if (lodInfo.addCollision && !_collisionShapes[meshIndex].shape.is_null()) {
            if (nodeInfo->get_collisionShape() == nullptr) {
                CollisionShape3D *collisionShape = memnew(CollisionShape3D);
                collisionShape->set_shape(_collisionShapes[meshIndex].shape);
                collisionShape->set_position(position + _collisionShapes[meshIndex].offset);
                collisionShape->set_rotation(nodeInfo->get_meshRotation());
                collisionShape->set_scale(scale);
                nodeInfo->set_collisionShape(collisionShape);
                collisionShape->set_meta("TerraBrush_OctreeNodeInfo_Id", nodeInfo->get_id());
                _staticBodyContainer->call_deferred("add_child", collisionShape);
            }

            nodesKeepingCollision.insert(nodeInfo.ptr());
            _actualNodesWithCollision.insert(nodeInfo);
        }
    }

    // Objects that left the collision range (or got hidden) drop their shape
    for (auto actualNode = _actualNodesWithCollision.begin(); actualNode != _actualNodesWithCollision.end();) {
        if (!cancellationToken.is_null() && cancellationToken->isCancellationRequested()) return;

        if (nodesKeepingCollision.count(actualNode->ptr()) == 0) {
            (*actualNode)->get_collisionShape()->call_deferred("queue_free");
            (*actualNode)->set_collisionShape(nullptr);
            actualNode = _actualNodesWithCollision.erase(actualNode);
        } else {
            actualNode++;
        }
    }

    for (size_t meshIndex = 0; meshIndex < _meshInstances.size(); meshIndex++) {
        for (size_t lodIndex = 0; lodIndex < _meshInstances[meshIndex].size(); lodIndex++) {
            const std::vector<float> &buffer = buffers[meshIndex][lodIndex];
            Ref<MultiMesh> multiMesh = _meshInstances[meshIndex][lodIndex].multiMeshInstance->get_multimesh();
            if (buffer.empty()) {
                multiMesh->call_deferred("set_instance_count", 0);
            } else {
                PackedFloat32Array instances = PackedFloat32Array();
                instances.resize(buffer.size());
                std::copy(buffer.begin(), buffer.end(), instances.ptrw());
                call_deferred("assignMultiMesheInstances", multiMesh, instances);
            }
        }
    }
}

void ObjectsOctreeMultiMesh::assignMultiMesheInstances(const Ref<MultiMesh> &multiMesh, const PackedFloat32Array instances) {
    multiMesh->set_instance_count(instances.size() / 12);
    multiMesh->set_buffer(instances);
}

MeshInstance3D* ObjectsOctreeMultiMesh::getMeshForSceneNode(Node *node) {
    if (node == nullptr) {
        return nullptr;
    }

    if (Object::cast_to<MeshInstance3D>(node) != nullptr) {
        return Object::cast_to<MeshInstance3D>(node);
    }

    for (int i = 0; i < node->get_child_count(); i++) {
        Node *childNode = node->get_child(i);
        MeshInstance3D *childMesh = getMeshForSceneNode(childNode);

        if (childMesh != nullptr) {
            return childMesh;
        }
    }

    return nullptr;
}

CollisionShape3D* ObjectsOctreeMultiMesh::getCollisionForSceneNode(Node *node) {
    if (node == nullptr) {
        return nullptr;
    }

    if (Object::cast_to<CollisionShape3D>(node) != nullptr) {
        return Object::cast_to<CollisionShape3D>(node);
    }

    for (int i = 0; i < node->get_child_count(); i++) {
        Node *childNode = node->get_child(i);
        CollisionShape3D *childCollision = getCollisionForSceneNode(childNode);

        if (childCollision != nullptr) {
            return childCollision;
        }
    }

    return nullptr;
}

void ObjectsOctreeMultiMesh::calculateObjectPresenceForPixel(Ref<ZoneResource> zone, Ref<Image> heightmapImage, Ref<Image> waterImage, int x, int y, Color pixelValue) {
    // The painted density (alpha) scales the layer's maximum, given in objects per 100 m² (a texel is 1 m²)
    float spawnChance = pixelValue.a * _definition->get_maxDensity() / 100.0f;
    if (spawnChance > 0.0f && !_meshInstances.empty()) {
        // Random values are keyed on the global texel, so zones don't repeat each other's pattern
        int64_t globalX = (int64_t) zone->get_zonePosition().x * _zonesSize + x;
        int64_t globalY = (int64_t) zone->get_zonePosition().y * _zonesSize + y;

        float threshold = getBlueNoiseThreshold(globalX, globalY);
        if (threshold >= spawnChance) {
            return;
        }

        // The jitter stays inside the texel, so painted edges stay where they were painted
        Vector3 resultPosition = Vector3(
            x + getRandomForPixel(globalX, globalY, RandomStream::JitterX),
            0,
            y + getRandomForPixel(globalX, globalY, RandomStream::JitterZ)
        );
        if (isImagePositionInRange(resultPosition.x, resultPosition.z)) {
            int resolutionZoneSize = ZoneUtils::getImageSizeForResolution(_zonesSize, _resolution);
            Vector2 heightImagePosition = getHeightPositionForResolution(Vector2(resultPosition.x, resultPosition.z), resolutionZoneSize);
            Color heightmapPixel = Utils::getPixelLinear(heightmapImage, heightImagePosition.x, heightImagePosition.y);
            // Check for hole
            if (heightmapPixel.g == 0.0) {
                // Painted channels: red is size, blue is the mix between the two sets
                int randomItemIndex = getMeshIndexForPixel(globalX, globalY, pixelValue.b);
                resultPosition -= Vector3(_zonesSize / 2, -getObjectHeight(heightmapImage, waterImage, heightImagePosition.x, heightImagePosition.y), _zonesSize / 2);
                resultPosition += Vector3(zone->get_zonePosition().x * _zonesSize, 0, zone->get_zonePosition().y * _zonesSize);

                int64_t nextId = _lastId;
                _lastId++;

                float xRotation = 0;
                float yRotation = 0;
                float zRotation = 0;

                if (_definition->get_randomRotation()) {
                    if (_definition->get_randomRotationMin().x != 0 || _definition->get_randomRotationMax().x != 0) {
                        xRotation = Math::deg_to_rad(Math::lerp(_definition->get_randomRotationMin().x, _definition->get_randomRotationMax().x, getRandomForPixel(globalX, globalY, RandomStream::RotationX)));
                    }

                    if (_definition->get_randomRotationMin().y != 0 || _definition->get_randomRotationMax().y != 0) {
                        yRotation = Math::deg_to_rad(Math::lerp(_definition->get_randomRotationMin().y, _definition->get_randomRotationMax().y, getRandomForPixel(globalX, globalY, RandomStream::RotationY)));
                    }

                    if (_definition->get_randomRotationMin().z != 0 || _definition->get_randomRotationMax().z != 0) {
                        zRotation = Math::deg_to_rad(Math::lerp(_definition->get_randomRotationMin().z, _definition->get_randomRotationMax().z, getRandomForPixel(globalX, globalY, RandomStream::RotationZ)));
                    }
                }

                Vector3 resultRotation = Vector3(xRotation, yRotation, zRotation);
                float resultSizeFactor = 1.0f;
                if (_definition->get_randomSize()) {
                    // The spread pulls the painted size toward a random one, so the result stays inside the size range
                    float sizeWeight = Math::lerp(pixelValue.r, getRandomForPixel(globalX, globalY, RandomStream::Size), _definition->get_sizeSpread());
                    resultSizeFactor = Math::lerp(_definition->get_randomSizeFactorMin(), _definition->get_randomSizeFactorMax(), sizeWeight);
                }

                Ref<ObjectsOctreeNodeInfo> octreeNodeInfo = memnew(ObjectsOctreeNodeInfo);
                octreeNodeInfo->set_id(nextId);
                octreeNodeInfo->set_imagePosition(Vector2i(x, y));
                octreeNodeInfo->set_position(resultPosition);
                octreeNodeInfo->set_meshIndex(randomItemIndex);
                octreeNodeInfo->set_meshRotation(resultRotation);
                octreeNodeInfo->set_meshSizeFactor(resultSizeFactor);
                octreeNodeInfo->set_densityRank(threshold / spawnChance);

                _octree->add(octreeNodeInfo, octreeNodeInfo->get_position(), octreeNodeInfo->get_id());
                _nodesByTexel[getTexelKey(zone->get_zonePosition(), x, y)] = octreeNodeInfo;
            }
        }
    }
}

float ObjectsOctreeMultiMesh::getBlueNoiseThreshold(int64_t globalX, int64_t globalY) const {
    // Each layer reads the shared tile at its own offset, so layers don't pick the same spots
    int64_t offsetX = (int64_t) (getRandomForPixel(0, 0, RandomStream::BlueNoiseOffsetX) * BlueNoise::Size);
    int64_t offsetY = (int64_t) (getRandomForPixel(0, 0, RandomStream::BlueNoiseOffsetY) * BlueNoise::Size);
    return BlueNoise::getThreshold(globalX + offsetX, globalY + offsetY);
}

float ObjectsOctreeMultiMesh::getRandomForPixel(int64_t globalX, int64_t globalY, RandomStream stream) const {
    // Layers without an explicit seed fall back to their index, so stacked layers don't share positions
    int placementSeed = _definition->get_placementSeed() != 0 ? _definition->get_placementSeed() : _objectsIndex + 1;
    return Utils::getHashFloat(globalX, globalY, (uint32_t) placementSeed, (uint32_t) stream);
}

bool ObjectsOctreeMultiMesh::isImagePositionInRange(float x, float y) {
    return x >= 0.0 && x < _zonesSize && y >= 0.0 && y < _zonesSize;
}

float ObjectsOctreeMultiMesh::getObjectHeight(Ref<Image> heightmapImage, Ref<Image> waterImage, float imageX, float imageY) {
    Color heightmapPixel = Utils::getPixelLinear(heightmapImage, imageX, imageY);
    float waterHeight = 0;
    if (!waterImage.is_null()) {
        waterHeight = Utils::getPixelLinear(waterImage, imageX, imageY).r;
    }

    return heightmapPixel.r - (waterHeight * _waterFactor);
}

void ObjectsOctreeMultiMesh::updateMeshesFromTool() {
    _toolUpdatePending = true;
}

void ObjectsOctreeMultiMesh::updateObjectsHeight(TypedArray<Ref<ZoneResource>> zones) {
    initializeOctree();
    updateMeshesAsync();
}

void ObjectsOctreeMultiMesh::refreshObjectAtPixel(int x, int y, Ref<ZoneResource> zone, Ref<Image> heightmapImage, Ref<Image> waterImage) {
    uint64_t texelKey = getTexelKey(zone->get_zonePosition(), x, y);
    auto existingNode = _nodesByTexel.find(texelKey);
    if (existingNode != _nodesByTexel.end()) {
        _octree->remove(existingNode->second, existingNode->second->get_position());
        _nodesByTexel.erase(existingNode);
    }

    Ref<Image> objectsImage = zone->get_objectsImage()[_objectsIndex];
    calculateObjectPresenceForPixel(zone, heightmapImage, waterImage, x, y, objectsImage->get_pixel(x, y));
    queuePlacementsChanged();
}

// Every _nodesByTexel write runs on the main thread, so the signal is deferred once per frame from there
void ObjectsOctreeMultiMesh::queuePlacementsChanged() {
    if (_placementsChangedQueued) {
        return;
    }

    _placementsChangedQueued = true;
    callable_mp(this, &ObjectsOctreeMultiMesh::emitPlacementsChanged).call_deferred();
}

void ObjectsOctreeMultiMesh::emitPlacementsChanged() {
    _placementsChangedQueued = false;
    emit_signal("placements_changed");
}

// Every placement of the layer, in this node's local space, as equal-length arrays:
// positions, variants (index into lodMeshes, then lodMeshesSet2 offset by lodMeshes.size(); objectScenes/objectScenesSet2 likewise),
// rotations (Euler radians) and sizes (size factor).
// Main thread only: the objects thread reads the octree but never writes _nodesByTexel or these node fields.
Dictionary ObjectsOctreeMultiMesh::get_placements() const {
    PackedVector3Array positions;
    PackedInt32Array variants;
    PackedVector3Array rotations;
    PackedFloat32Array sizes;

    int64_t count = (int64_t) _nodesByTexel.size();
    positions.resize(count);
    variants.resize(count);
    rotations.resize(count);
    sizes.resize(count);

    int64_t i = 0;
    for (const auto &entry : _nodesByTexel) {
        const Ref<ObjectsOctreeNodeInfo> &node = entry.second;
        positions.set(i, node->get_position());
        variants.set(i, node->get_meshIndex());
        rotations.set(i, node->get_meshRotation());
        sizes.set(i, node->get_meshSizeFactor());
        i++;
    }

    Dictionary result;
    result["positions"] = positions;
    result["variants"] = variants;
    result["rotations"] = rotations;
    result["sizes"] = sizes;
    return result;
}

uint64_t ObjectsOctreeMultiMesh::getTexelKey(Vector2i zonePosition, int x, int y) const {
    return (static_cast<uint64_t>(static_cast<uint16_t>(zonePosition.x)) << 48) |
        (static_cast<uint64_t>(static_cast<uint16_t>(zonePosition.y)) << 32) |
        (static_cast<uint64_t>(static_cast<uint16_t>(x)) << 16) |
        static_cast<uint64_t>(static_cast<uint16_t>(y));
}

Vector2 ObjectsOctreeMultiMesh::getHeightPositionForResolution(Vector2 position, int resolutionZoneSize) {
    if (_resolution != 1) {
        return Vector2(
            Math::remap(position.x, 0, _zonesSize - 1, 0, resolutionZoneSize - 1),
            Math::remap(position.y, 0, _zonesSize - 1, 0, resolutionZoneSize - 1)
        );
    }

    return position;
}

void ObjectsOctreeMultiMesh::hideObject(int64_t objectId) {
    Ref<RefCounted> object = _octree->getById(objectId);
    if (!object.is_null()) {
        Ref<ObjectsOctreeNodeInfo> objectInfo = (Ref<ObjectsOctreeNodeInfo>)object;
        if (!objectInfo.is_null()) {
            objectInfo->set_hidden(true);
            updateMeshes(_lastUpdatedPosition);
        }
    }
}

void ObjectsOctreeMultiMesh::showObject(int64_t objectId) {
    Ref<RefCounted> object = _octree->getById(objectId);
    if (!object.is_null()) {
        Ref<ObjectsOctreeNodeInfo> objectInfo = (Ref<ObjectsOctreeNodeInfo>)object;
        if (!objectInfo.is_null()) {
            objectInfo->set_hidden(false);
            updateMeshes(_lastUpdatedPosition);
        }
    }
}

// ObjectsOctreeNodeInfo (Octree class)

void ObjectsOctreeNodeInfo::_bind_methods() {}

ObjectsOctreeNodeInfo::ObjectsOctreeNodeInfo() {
    _imagePosition = Vector2i();
    _position = Vector3();
    _meshIndex = 0;
    _meshRotation = Vector3();
    _meshSizeFactor = 0;
    _collisionShape = nullptr;
    _previousLodIndex = 0;
}

ObjectsOctreeNodeInfo::~ObjectsOctreeNodeInfo() {}

int64_t ObjectsOctreeNodeInfo::get_id() const {
    return _id;
}
void ObjectsOctreeNodeInfo::set_id(const int64_t value) {
    _id = value;
}

Vector2i ObjectsOctreeNodeInfo::get_imagePosition() const {
    return _imagePosition;
}
void ObjectsOctreeNodeInfo::set_imagePosition(const Vector2i value) {
    _imagePosition = value;
}

Vector3 ObjectsOctreeNodeInfo::get_position() const {
    return _position;
}
void ObjectsOctreeNodeInfo::set_position(const Vector3 value) {
    _position = value;
}

int ObjectsOctreeNodeInfo::get_meshIndex() const {
    return _meshIndex;
}
void ObjectsOctreeNodeInfo::set_meshIndex(const int value) {
    _meshIndex = value;
}

Vector3 ObjectsOctreeNodeInfo::get_meshRotation() const {
    return _meshRotation;
}
void ObjectsOctreeNodeInfo::set_meshRotation(const Vector3 value) {
    _meshRotation = value;
}

float ObjectsOctreeNodeInfo::get_meshSizeFactor() const {
    return _meshSizeFactor;
}
void ObjectsOctreeNodeInfo::set_meshSizeFactor(const float value) {
    _meshSizeFactor = value;
}

CollisionShape3D* ObjectsOctreeNodeInfo::get_collisionShape() const {
    return _collisionShape;
}
void ObjectsOctreeNodeInfo::set_collisionShape(const CollisionShape3D *value) {
    _collisionShape = const_cast<CollisionShape3D*>(value);
}

int ObjectsOctreeNodeInfo::get_previousLodIndex() const {
    return _previousLodIndex;
}
void ObjectsOctreeNodeInfo::set_previousLodIndex(const int value) {
    _previousLodIndex = value;
}

bool ObjectsOctreeNodeInfo::get_hidden() const {
    return _hidden;
}
void ObjectsOctreeNodeInfo::set_hidden(const bool value) {
    _hidden = value;
}

float ObjectsOctreeNodeInfo::get_densityRank() const {
    return _densityRank;
}
void ObjectsOctreeNodeInfo::set_densityRank(const float value) {
    _densityRank = value;
}
