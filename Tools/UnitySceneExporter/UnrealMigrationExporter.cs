#if UNITY_EDITOR
using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Security.Cryptography;
using System.Reflection;
using System.Text;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace DesertLantern.Migration
{
    [Serializable]
    internal sealed class SceneInterchangeDocument
    {
        public string format = "evergreen-unity-scene-interchange-v2";
        public string unityVersion;
        public string coordinateConvention = "Unity meters: +X east/right, +Y up, +Z north/forward; Unreal import target uses centimeters and UE axes (+X forward, +Y right, +Z up). Convert basis using UE=(Unity.z,Unity.x,Unity.y)*100 and transform rotations through a basis matrix, not Euler component swapping.";
        public string licenseNote = "This file contains placement metadata only. It does not grant asset rights; see migration inventory and per-asset credits.";
        public string snapshotKind = "SerializedEditorScenes";
        public List<SceneRecord> scenes = new List<SceneRecord>();
        public List<LocationRecord> worldLocations = new List<LocationRecord>();
        public List<RoadRouteRecord> roadRoutes = new List<RoadRouteRecord>();
        public List<DistrictRecord> districts = new List<DistrictRecord>();
        public List<SourceAssetRecord> sourceAssets = new List<SourceAssetRecord>();
        public List<MaterialRecord> materials = new List<MaterialRecord>();
        public string worldRegistryExportError = string.Empty;
    }

    [Serializable]
    internal sealed class SceneRecord
    {
        public string scenePath;
        public bool enabledInBuild;
        public string captureKind = "SerializedEditorScene";
        public List<ActorRecord> actors = new List<ActorRecord>();
    }

    [Serializable]
    internal sealed class SourceAssetRecord
    {
        public string assetPath;
        public string assetGuid;
        public string assetType;
        public string exportedRelativePath;
        public string sha256;
        public bool copied;
    }

    [Serializable]
    internal sealed class ComponentRecord
    {
        public string type;
        public bool enabled;
        public bool isTrigger;
        public Vector3 centerMeters;
        public Vector3 sizeMeters;
        public float radiusMeters;
        public float heightMeters;
        public int axis;
        public string sharedMeshAssetPath;
        public float mass;
        public bool isKinematic;
        public string lightType;
        public Color lightColor;
        public float lightIntensity;
        public float lightRangeMeters;
    }

    [Serializable]
    internal sealed class MaterialTextureRecord
    {
        public string property;
        public string assetPath;
        public Vector2 scale;
        public Vector2 offset;
    }

    [Serializable]
    internal sealed class MaterialRecord
    {
        public string assetPath;
        public string assetGuid;
        public string displayName;
        public string shaderName;
        public bool hasBaseColor;
        public Color baseColor;
        public float metallic;
        public float smoothness;
        public List<MaterialTextureRecord> textures = new List<MaterialTextureRecord>();
    }

    [Serializable]
    internal sealed class TerrainRecord
    {
        public string heightmapPath;
        public string heightmapFormat;
        public int heightmapResolution;
        public Vector3 terrainSizeMeters;
        public string alphamapPath;
        public string alphamapFormat;
        public int alphamapResolution;
        public int alphamapLayerCount;
        public string[] terrainLayerNames;
        public string[] terrainDiffusePaths;
        public string[] terrainNormalPaths;
    }

    [Serializable]
    internal sealed class ActorRecord
    {
        public string unityGlobalObjectId;
        public string parentGlobalObjectId;
        public string hierarchyPath;
        public int captureInstanceId;
        public bool runtimeSnapshot;
        public string name;
        public string prefabSourcePath;
        public Vector3 worldPositionMeters;
        public Quaternion worldRotation;
        public Vector3 worldScale;
        public Vector3 localPositionMeters;
        public Quaternion localRotation;
        public Vector3 localScale;
        public string[] componentTypes;
        public ComponentRecord[] componentRecords;
        public string meshAssetPath;
        public string meshAssetGuid;
        public string generatedMeshExportPath;
        public string[] materialAssetPaths;
        public string avatarAssetPath;
        public string terrainDataAssetPath;
        public TerrainRecord terrainData;
    }

    [Serializable]
    internal sealed class LocationRecord
    {
        public string id, name, classification, district;
        public Vector3 positionMeters, accessPointMeters, entrancePointMeters, parkingPointMeters;
        public Vector2 footprintMeters;
        public bool hotel, publicFacility;
    }

    [Serializable]
    internal sealed class RoadRouteRecord
    {
        public Vector3[] pointsMeters;
    }

    [Serializable]
    internal sealed class DistrictRecord
    {
        public string id;
        public Vector2 minimumMeters, maximumMeters;
    }

    public static class UnrealMigrationExporter
    {
        [MenuItem("Evergreen Migration/Export Scene Interchange JSON")]
        public static void ExportFromMenu()
        {
            ExportAllScenes();
            EditorUtility.RevealInFinder(OutputPath());
            Debug.Log("Evergreen scene interchange export written to " + OutputPath());
        }

        public static void ExportAllScenes()
        {
            string[] originalSetup = EditorSceneManager.GetSceneManagerSetup();
            SceneInterchangeDocument document = new SceneInterchangeDocument { unityVersion = Application.unityVersion };
            try
            {
                HashSet<string> enabledPaths = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                foreach (EditorBuildSettingsScene buildScene in EditorBuildSettings.scenes)
                    if (buildScene.enabled) enabledPaths.Add(buildScene.path);

                foreach (string guid in AssetDatabase.FindAssets("t:Scene", new[] { "Assets/Scenes" }))
                {
                    string path = AssetDatabase.GUIDToAssetPath(guid);
                    if (string.IsNullOrEmpty(path) || !path.EndsWith(".unity", StringComparison.OrdinalIgnoreCase)) continue;
                    Scene scene = EditorSceneManager.OpenScene(path, OpenSceneMode.Single);
                    SceneRecord sceneRecord = new SceneRecord { scenePath = path, enabledInBuild = enabledPaths.Contains(path) };
                    foreach (GameObject root in scene.GetRootGameObjects())
                        AddHierarchy(root.transform, string.Empty, root.name, sceneRecord.actors, document, false);
                    document.scenes.Add(sceneRecord);
                }

                ExportRuntimeWorldRegistry(document);

                Directory.CreateDirectory(Path.GetDirectoryName(OutputPath()));
                File.WriteAllText(OutputPath(), JsonUtility.ToJson(document, true));
            }
            finally
            {
                EditorSceneManager.RestoreSceneManagerSetup(originalSetup);
            }
        }

        // Runtime-built motel/hotel/forest geometry is absent from serialized scene YAML.
        // Enter Play Mode in the Unity reference project, allow the scene to finish building,
        // then invoke this menu item to capture the actually loaded hierarchy.
        [MenuItem("Evergreen Migration/Capture Loaded Play Mode World")]
        public static void ExportLoadedPlayModeWorld()
        {
            if (!EditorApplication.isPlaying)
                throw new InvalidOperationException("Enter Play Mode and wait for runtime world generation before capturing.");

            SceneInterchangeDocument document = new SceneInterchangeDocument
            {
                unityVersion = Application.unityVersion,
                snapshotKind = "LoadedPlayModeWorld"
            };
            for (int sceneIndex = 0; sceneIndex < SceneManager.sceneCount; sceneIndex++)
            {
                Scene scene = SceneManager.GetSceneAt(sceneIndex);
                if (!scene.IsValid() || !scene.isLoaded) continue;
                SceneRecord sceneRecord = new SceneRecord
                {
                    scenePath = scene.path,
                    enabledInBuild = false,
                    captureKind = "LoadedPlayModeSnapshot"
                };
                foreach (GameObject root in scene.GetRootGameObjects())
                    AddHierarchy(root.transform, string.Empty, root.name, sceneRecord.actors, document, true);
                document.scenes.Add(sceneRecord);
            }
            ExportRuntimeWorldRegistry(document);
            WriteDocument(document, "unity-playmode-world-interchange.json");
            Debug.Log("Evergreen runtime scene snapshot written to " + Path.Combine(OutputDirectory(), "unity-playmode-world-interchange.json"));
        }

        private static void ExportRuntimeWorldRegistry(SceneInterchangeDocument document)
        {
            try
            {
                Assembly runtimeAssembly = Array.Find(AppDomain.CurrentDomain.GetAssemblies(),
					assembly => assembly.GetName().Name == "Assembly-CSharp");
                Type registryType = runtimeAssembly == null ? null : runtimeAssembly.GetType("DesertLantern.RegionalWorldLocations");
                if (registryType == null)
                    throw new InvalidOperationException("Could not find DesertLantern.RegionalWorldLocations in Assembly-CSharp.");

                MethodInfo allMethod = registryType.GetMethod("All", BindingFlags.Public | BindingFlags.Static);
                IEnumerable locations = allMethod == null ? null : allMethod.Invoke(null, null) as IEnumerable;
                if (locations == null) throw new InvalidOperationException("RegionalWorldLocations.All() did not return an enumerable.");
                foreach (object location in locations)
                {
                    Type type = location.GetType();
                    document.worldLocations.Add(new LocationRecord
                    {
                        id = ReadField<string>(type, location, "Id"),
                        name = ReadField<string>(type, location, "Name"),
                        classification = ReadField<string>(type, location, "Classification"),
                        district = ReadField<object>(type, location, "District")?.ToString() ?? string.Empty,
                        positionMeters = ReadField<Vector3>(type, location, "Position"),
                        accessPointMeters = ReadField<Vector3>(type, location, "AccessPoint"),
                        entrancePointMeters = ReadField<Vector3>(type, location, "EntrancePoint"),
                        parkingPointMeters = ReadField<Vector3>(type, location, "ParkingPoint"),
                        footprintMeters = ReadField<Vector2>(type, location, "Footprint"),
                        hotel = ReadField<bool>(type, location, "Hotel"),
                        publicFacility = ReadField<bool>(type, location, "PublicFacility")
                    });
                }

                PropertyInfo routesProperty = registryType.GetProperty("RoadRoutes", BindingFlags.Public | BindingFlags.Static);
                IEnumerable routes = routesProperty == null ? null : routesProperty.GetValue(null, null) as IEnumerable;
                if (routes != null)
                    foreach (object route in routes)
                    {
                        List<Vector3> points = new List<Vector3>();
                        if (route is IEnumerable routePoints)
                            foreach (object point in routePoints)
                                if (point is Vector3 vector) points.Add(vector);
                        document.roadRoutes.Add(new RoadRouteRecord { pointsMeters = points.ToArray() });
                    }

                PropertyInfo districtsProperty = registryType.GetProperty("Districts", BindingFlags.Public | BindingFlags.Static);
                IEnumerable districtValues = districtsProperty == null ? null : districtsProperty.GetValue(null, null) as IEnumerable;
                MethodInfo boundsMethod = registryType.GetMethod("TryDistrictBounds", BindingFlags.Public | BindingFlags.Static);
                if (districtValues != null && boundsMethod != null)
                    foreach (object district in districtValues)
                    {
                        object[] arguments = { district, Vector2.zero, Vector2.zero };
                        bool hasBounds = (bool)boundsMethod.Invoke(null, arguments);
                        if (hasBounds)
                            document.districts.Add(new DistrictRecord
                            {
                                id = district.ToString(),
                                minimumMeters = (Vector2)arguments[1],
                                maximumMeters = (Vector2)arguments[2]
                            });
                    }
            }
            catch (Exception exception)
            {
                document.worldRegistryExportError = exception.GetBaseException().Message;
                Debug.LogWarning("Evergreen runtime world registry export was incomplete: " + document.worldRegistryExportError);
            }
        }

        private static T ReadField<T>(Type type, object instance, string fieldName)
        {
            FieldInfo field = type.GetField(fieldName, BindingFlags.Public | BindingFlags.Instance);
            return field == null ? default : (T)field.GetValue(instance);
        }

        private static void AddHierarchy(Transform transform, string parentId, string hierarchyPath, List<ActorRecord> output, SceneInterchangeDocument document, bool runtimeSnapshot)
        {
            GameObject gameObject = transform.gameObject;
            string objectId = string.Empty;
            try { objectId = GlobalObjectId.GetGlobalObjectIdSlow(gameObject).ToString(); }
            catch (Exception) { /* Runtime-only GameObjects may not have an AssetDatabase identity. */ }
            if (runtimeSnapshot && (string.IsNullOrEmpty(objectId) || objectId.Contains("00000000000000000000000000000000")))
                objectId = "runtime-capture:" + gameObject.scene.path + ":" + gameObject.GetInstanceID();
            string meshPath = string.Empty;
            string avatarPath = string.Empty;
            string terrainPath = string.Empty;
            Mesh mesh = null;
            MeshFilter filter = gameObject.GetComponent<MeshFilter>();
            if (filter != null) mesh = filter.sharedMesh;
            SkinnedMeshRenderer skinned = gameObject.GetComponent<SkinnedMeshRenderer>();
            if (skinned != null) mesh = skinned.sharedMesh;
            if (mesh != null) meshPath = AssetDatabase.GetAssetPath(mesh);
            Animator animator = gameObject.GetComponent<Animator>();
            if (animator != null && animator.avatar != null) avatarPath = AssetDatabase.GetAssetPath(animator.avatar);
            Terrain terrain = gameObject.GetComponent<Terrain>();
            if (terrain != null && terrain.terrainData != null) terrainPath = AssetDatabase.GetAssetPath(terrain.terrainData);
            UnityEngine.Object prefab = PrefabUtility.GetCorrespondingObjectFromOriginalSource(gameObject);
            if (prefab != null) RegisterSourceAsset(document, AssetDatabase.GetAssetPath(prefab));

            List<string> materials = new List<string>();
            List<ComponentRecord> componentRecords = new List<ComponentRecord>();
            Renderer renderer = gameObject.GetComponent<Renderer>();
            if (renderer != null)
                foreach (Material material in renderer.sharedMaterials)
                {
                    string materialPath = material == null ? string.Empty : AssetDatabase.GetAssetPath(material);
                    materials.Add(materialPath);
                    RegisterSourceAsset(document, materialPath);
                    if (material != null)
                    {
                        RegisterMaterial(document, material, materialPath);
                        string[] properties = material.GetTexturePropertyNames();
                        foreach (string property in properties)
                        {
                            Texture texture = material.GetTexture(property);
                            if (texture != null) RegisterSourceAsset(document, AssetDatabase.GetAssetPath(texture));
                        }
                    }
                }
            if (!string.IsNullOrEmpty(meshPath)) RegisterSourceAsset(document, meshPath);
            if (!string.IsNullOrEmpty(avatarPath)) RegisterSourceAsset(document, avatarPath);
            if (!string.IsNullOrEmpty(terrainPath)) RegisterSourceAsset(document, terrainPath);
            TerrainRecord terrainRecord = terrain == null || terrain.terrainData == null ? null : ExportTerrain(document, terrain.terrainData, gameObject.name);

            foreach (Component component in gameObject.GetComponents<Component>())
            {
                ComponentRecord record = new ComponentRecord { type = component == null ? "MissingScript" : component.GetType().FullName };
                if (component is Behaviour behaviour) record.enabled = behaviour.enabled;
                if (component is Collider collider)
                {
                    record.enabled = collider.enabled;
                    record.isTrigger = collider.isTrigger;
                    if (collider is BoxCollider box) { record.centerMeters = box.center; record.sizeMeters = box.size; }
                    else if (collider is SphereCollider sphere) { record.centerMeters = sphere.center; record.radiusMeters = sphere.radius; }
                    else if (collider is CapsuleCollider capsule) { record.centerMeters = capsule.center; record.radiusMeters = capsule.radius; record.heightMeters = capsule.height; record.axis = capsule.direction; }
                    else if (collider is MeshCollider meshCollider) record.sharedMeshAssetPath = meshCollider.sharedMesh == null ? string.Empty : AssetDatabase.GetAssetPath(meshCollider.sharedMesh);
                }
                if (component is CharacterController characterController)
                {
                    record.centerMeters = characterController.center;
                    record.radiusMeters = characterController.radius;
                    record.heightMeters = characterController.height;
                }
                if (component is Rigidbody rigidbody) { record.mass = rigidbody.mass; record.isKinematic = rigidbody.isKinematic; }
                if (component is Light light) { record.lightType = light.type.ToString(); record.lightColor = light.color; record.lightIntensity = light.intensity; record.lightRangeMeters = light.range; }
                componentRecords.Add(record);
            }

            string generatedMeshPath = string.Empty;
            string meshExtension = Path.GetExtension(meshPath).ToLowerInvariant();
            bool sourceImporterAvailable = meshExtension == ".fbx" || meshExtension == ".obj";
            if (mesh != null && (string.IsNullOrEmpty(meshPath) || !meshPath.StartsWith("Assets/", StringComparison.OrdinalIgnoreCase) || !sourceImporterAvailable))
            {
                if (mesh.isReadable) generatedMeshPath = ExportGeneratedMesh(mesh, gameObject.name);
                else Debug.LogWarning("Generated mesh is not CPU-readable and could not be written as OBJ: " + hierarchyPath + " (" + meshPath + ")");
            }

            List<string> componentTypes = new List<string>();
            foreach (Component component in gameObject.GetComponents<Component>())
                componentTypes.Add(component == null ? "MissingScript" : component.GetType().FullName);

            output.Add(new ActorRecord
            {
                unityGlobalObjectId = objectId,
                parentGlobalObjectId = parentId,
                hierarchyPath = hierarchyPath,
                captureInstanceId = runtimeSnapshot ? gameObject.GetInstanceID() : 0,
                runtimeSnapshot = runtimeSnapshot,
                name = gameObject.name,
                prefabSourcePath = prefab == null ? string.Empty : AssetDatabase.GetAssetPath(prefab),
                worldPositionMeters = transform.position,
                worldRotation = transform.rotation,
                worldScale = transform.lossyScale,
                localPositionMeters = transform.localPosition,
                localRotation = transform.localRotation,
                localScale = transform.localScale,
                componentTypes = componentTypes.ToArray(),
                componentRecords = componentRecords.ToArray(),
                meshAssetPath = meshPath,
                meshAssetGuid = string.IsNullOrEmpty(meshPath) ? string.Empty : AssetDatabase.AssetPathToGUID(meshPath),
                generatedMeshExportPath = generatedMeshPath,
                materialAssetPaths = materials.ToArray(),
                avatarAssetPath = avatarPath,
                terrainDataAssetPath = terrainPath,
                terrainData = terrainRecord
            });

            for (int i = 0; i < transform.childCount; i++)
            {
                Transform child = transform.GetChild(i);
                AddHierarchy(child, objectId, hierarchyPath + "/" + child.name, output, document, runtimeSnapshot);
            }
        }

        private static string ExportGeneratedMesh(Mesh mesh, string objectName)
        {
            string relativePath = "generated-meshes/" + Sanitize(mesh.name) + "_" + MeshContentHash(mesh) + ".obj";
            string fullPath = Path.Combine(OutputDirectory(), relativePath.Replace('/', Path.DirectorySeparatorChar));
            Directory.CreateDirectory(Path.GetDirectoryName(fullPath));
            Vector3[] vertices = mesh.vertices;
            Vector3[] normals = mesh.normals;
            Vector2[] uvs = mesh.uv;
            using (StreamWriter writer = new StreamWriter(fullPath, false))
            {
                writer.WriteLine("# Unity mesh exported in Unreal axes and centimeters; hierarchy transform remains in JSON.");
                foreach (Vector3 vertex in vertices) writer.WriteLine(string.Format(System.Globalization.CultureInfo.InvariantCulture, "v {0} {1} {2}", vertex.z * 100f, vertex.x * 100f, vertex.y * 100f));
                foreach (Vector2 uv in uvs) writer.WriteLine(string.Format(System.Globalization.CultureInfo.InvariantCulture, "vt {0} {1}", uv.x, uv.y));
                foreach (Vector3 normal in normals) writer.WriteLine(string.Format(System.Globalization.CultureInfo.InvariantCulture, "vn {0} {1} {2}", normal.z, normal.x, normal.y));
                for (int subMesh = 0; subMesh < mesh.subMeshCount; subMesh++)
                {
                    if (mesh.GetTopology(subMesh) != MeshTopology.Triangles) continue;
                    writer.WriteLine("g submesh_" + subMesh);
                    int[] triangles = mesh.GetTriangles(subMesh);
                    for (int triangle = 0; triangle + 2 < triangles.Length; triangle += 3)
                    {
                        writer.Write("f");
                        for (int corner = 0; corner < 3; corner++)
                        {
                            int index = triangles[triangle + corner] + 1;
                            writer.Write(" " + index);
                            if (uvs.Length == vertices.Length || normals.Length == vertices.Length)
                            {
                                writer.Write("/");
                                if (uvs.Length == vertices.Length) writer.Write(index);
                                if (normals.Length == vertices.Length) writer.Write("/" + index);
                            }
                        }
                        writer.WriteLine();
                    }
                }
            }
            return relativePath;
        }

        private static void RegisterMaterial(SceneInterchangeDocument document, Material material, string materialPath)
        {
            string key = string.IsNullOrEmpty(materialPath) ? "runtime:" + material.name : materialPath;
            if (document.materials.Exists(item => (string.IsNullOrEmpty(item.assetPath) ? "runtime:" + item.displayName : item.assetPath) == key)) return;
            MaterialRecord record = new MaterialRecord
            {
                assetPath = materialPath,
                assetGuid = string.IsNullOrEmpty(materialPath) ? string.Empty : AssetDatabase.AssetPathToGUID(materialPath),
                displayName = material.name,
                shaderName = material.shader == null ? string.Empty : material.shader.name,
                metallic = material.HasProperty("_Metallic") ? material.GetFloat("_Metallic") : 0f,
                smoothness = material.HasProperty("_Glossiness") ? material.GetFloat("_Glossiness") :
                    material.HasProperty("_Smoothness") ? material.GetFloat("_Smoothness") : 0.5f
            };
            string colorProperty = material.HasProperty("_BaseColor") ? "_BaseColor" : material.HasProperty("_Color") ? "_Color" : string.Empty;
            if (!string.IsNullOrEmpty(colorProperty))
            {
                record.hasBaseColor = true;
                record.baseColor = material.GetColor(colorProperty);
            }
            foreach (string property in material.GetTexturePropertyNames())
            {
                Texture texture = material.GetTexture(property);
                string path = texture == null ? string.Empty : AssetDatabase.GetAssetPath(texture);
                record.textures.Add(new MaterialTextureRecord
                {
                    property = property,
                    assetPath = path,
                    scale = material.GetTextureScale(property),
                    offset = material.GetTextureOffset(property)
                });
            }
            document.materials.Add(record);
        }

        private static TerrainRecord ExportTerrain(SceneInterchangeDocument document, TerrainData data, string objectName)
        {
            int heightResolution = data.heightmapResolution;
            string baseName = Sanitize(objectName) + "_" + heightResolution;
            string heightRelative = "terrain/" + baseName + "_height16.raw";
            string heightPath = Path.Combine(OutputDirectory(), heightRelative.Replace('/', Path.DirectorySeparatorChar));
            Directory.CreateDirectory(Path.GetDirectoryName(heightPath));
            float[,] heights = data.GetHeights(0, 0, heightResolution, heightResolution);
            using (BinaryWriter writer = new BinaryWriter(File.Open(heightPath, FileMode.Create, FileAccess.Write)))
                for (int y = 0; y < heightResolution; y++)
                    for (int x = 0; x < heightResolution; x++)
                        writer.Write((ushort)Mathf.RoundToInt(Mathf.Clamp01(heights[y, x]) * 65535f));

            int alphaResolution = data.alphamapResolution;
            int layerCount = data.terrainLayers == null ? 0 : data.terrainLayers.Length;
            string alphaRelative = "terrain/" + baseName + "_alphamap_f32.raw";
            string alphaPath = Path.Combine(OutputDirectory(), alphaRelative.Replace('/', Path.DirectorySeparatorChar));
            Directory.CreateDirectory(Path.GetDirectoryName(alphaPath));
            float[,,] alpha = data.GetAlphamaps(0, 0, alphaResolution, alphaResolution);
            using (BinaryWriter writer = new BinaryWriter(File.Open(alphaPath, FileMode.Create, FileAccess.Write)))
                for (int y = 0; y < alphaResolution; y++)
                    for (int x = 0; x < alphaResolution; x++)
                        for (int layer = 0; layer < layerCount; layer++) writer.Write(alpha[y, x, layer]);

            List<string> names = new List<string>();
            List<string> diffuse = new List<string>();
            List<string> normal = new List<string>();
            if (data.terrainLayers != null)
                foreach (TerrainLayer layer in data.terrainLayers)
                {
                    names.Add(layer == null ? string.Empty : layer.name);
                    string diffusePath = layer == null || layer.diffuseTexture == null ? string.Empty : AssetDatabase.GetAssetPath(layer.diffuseTexture);
                    string normalPath = layer == null || layer.normalMapTexture == null ? string.Empty : AssetDatabase.GetAssetPath(layer.normalMapTexture);
                    if (!string.IsNullOrEmpty(diffusePath)) RegisterSourceAsset(document, diffusePath);
                    if (!string.IsNullOrEmpty(normalPath)) RegisterSourceAsset(document, normalPath);
                    diffuse.Add(diffusePath);
                    normal.Add(normalPath);
                }
            return new TerrainRecord
            {
                heightmapPath = heightRelative,
                heightmapFormat = "uint16-little-endian-row-major-normalized",
                heightmapResolution = heightResolution,
                terrainSizeMeters = data.size,
                alphamapPath = alphaRelative,
                alphamapFormat = "float32-little-endian-pixel-major-layer-interleaved",
                alphamapResolution = alphaResolution,
                alphamapLayerCount = layerCount,
                terrainLayerNames = names.ToArray(),
                terrainDiffusePaths = diffuse.ToArray(),
                terrainNormalPaths = normal.ToArray()
            };
        }

        private static string MeshContentHash(Mesh mesh)
        {
            using (MemoryStream buffer = new MemoryStream())
            using (BinaryWriter writer = new BinaryWriter(buffer))
            using (SHA256 sha = SHA256.Create())
            {
                foreach (Vector3 vertex in mesh.vertices) { writer.Write(vertex.x); writer.Write(vertex.y); writer.Write(vertex.z); }
                foreach (Vector3 normal in mesh.normals) { writer.Write(normal.x); writer.Write(normal.y); writer.Write(normal.z); }
                foreach (Vector2 uv in mesh.uv) { writer.Write(uv.x); writer.Write(uv.y); }
                for (int subMesh = 0; subMesh < mesh.subMeshCount; subMesh++)
                    foreach (int index in mesh.GetIndices(subMesh)) writer.Write(index);
                writer.Flush();
                return BitConverter.ToString(sha.ComputeHash(buffer.ToArray())).Replace("-", string.Empty).Substring(0, 16).ToLowerInvariant();
            }
        }

        private static void RegisterSourceAsset(SceneInterchangeDocument document, string assetPath)
        {
            if (string.IsNullOrEmpty(assetPath) || document.sourceAssets.Exists(asset => asset.assetPath == assetPath)) return;
            if (!assetPath.StartsWith("Assets/", StringComparison.OrdinalIgnoreCase)) return;
            string absolute = Path.GetFullPath(Path.Combine(Application.dataPath, "..", assetPath));
            SourceAssetRecord record = new SourceAssetRecord
            {
                assetPath = assetPath,
                assetGuid = AssetDatabase.AssetPathToGUID(assetPath),
                assetType = Path.GetExtension(assetPath).TrimStart('.').ToLowerInvariant(),
                exportedRelativePath = "source-assets/" + assetPath.Substring("Assets/".Length),
                copied = false
            };
            // Keep native source files for reusable imported assets. Unity .asset/.mat files
            // stay as metadata references and are not advertised as UE-importable content.
            string extension = Path.GetExtension(absolute).ToLowerInvariant();
            string[] transferable = { ".fbx", ".obj", ".glb", ".gltf", ".png", ".jpg", ".jpeg", ".tga", ".tif", ".tiff", ".wav", ".mp3", ".ogg", ".ttf", ".otf" };
            if (File.Exists(absolute) && Array.IndexOf(transferable, extension) >= 0)
            {
                string target = Path.Combine(OutputDirectory(), record.exportedRelativePath.Replace('/', Path.DirectorySeparatorChar));
                Directory.CreateDirectory(Path.GetDirectoryName(target));
                File.Copy(absolute, target, true);
                using (SHA256 sha = SHA256.Create())
                using (FileStream stream = File.OpenRead(target))
                    record.sha256 = BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", string.Empty).ToLowerInvariant();
                record.copied = true;
            }
            document.sourceAssets.Add(record);
        }

        private static string Sanitize(string value)
        {
            foreach (char invalid in Path.GetInvalidFileNameChars()) value = value.Replace(invalid, '_');
            return value.Replace(' ', '_');
        }

        private static void WriteDocument(SceneInterchangeDocument document, string filename)
        {
            string path = Path.Combine(OutputDirectory(), filename);
            Directory.CreateDirectory(Path.GetDirectoryName(path));
            File.WriteAllText(path, JsonUtility.ToJson(document, true));
        }

        private static string OutputDirectory()
        {
            return Path.GetDirectoryName(OutputPath());
        }

        private static string OutputPath()
        {
            string overrideDirectory = Environment.GetEnvironmentVariable("EVERGREEN_MIGRATION_EXPORT_DIR");
            string outputDirectory = string.IsNullOrWhiteSpace(overrideDirectory)
                ? Path.GetFullPath(Path.Combine(Application.dataPath, "../../..", "Unreal_Game", "MigrationData"))
                : Path.GetFullPath(overrideDirectory);
            return Path.Combine(outputDirectory, "unity-scene-interchange.json");
        }
    }
}
#endif
