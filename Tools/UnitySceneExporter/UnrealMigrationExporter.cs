#if UNITY_EDITOR
using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace DesertLantern.Migration
{
    [Serializable]
    internal sealed class SceneInterchangeDocument
    {
        public string format = "evergreen-unity-scene-interchange-v1";
        public string unityVersion;
        public string coordinateConvention = "Unity meters: +X east/right, +Y up, +Z north/forward; Unreal import target uses centimeters and UE axes (+X forward, +Y right, +Z up). Convert basis using UE=(Unity.z,Unity.x,Unity.y)*100 and transform rotations through a basis matrix, not Euler component swapping.";
        public string licenseNote = "This file contains placement metadata only. It does not grant asset rights; see migration inventory and per-asset credits.";
        public List<SceneRecord> scenes = new List<SceneRecord>();
        public List<LocationRecord> worldLocations = new List<LocationRecord>();
        public List<RoadRouteRecord> roadRoutes = new List<RoadRouteRecord>();
        public List<DistrictRecord> districts = new List<DistrictRecord>();
        public string worldRegistryExportError = string.Empty;
    }

    [Serializable]
    internal sealed class SceneRecord
    {
        public string scenePath;
        public bool enabledInBuild;
        public List<ActorRecord> actors = new List<ActorRecord>();
    }

    [Serializable]
    internal sealed class ActorRecord
    {
        public string unityGlobalObjectId;
        public string parentGlobalObjectId;
        public string name;
        public string prefabSourcePath;
        public Vector3 worldPositionMeters;
        public Quaternion worldRotation;
        public Vector3 worldScale;
        public string[] componentTypes;
        public string meshAssetPath;
        public string meshAssetGuid;
        public string[] materialAssetPaths;
        public string avatarAssetPath;
        public string terrainDataAssetPath;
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
                        AddHierarchy(root.transform, string.Empty, sceneRecord.actors);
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

        private static void AddHierarchy(Transform transform, string parentId, List<ActorRecord> output)
        {
            GameObject gameObject = transform.gameObject;
            string objectId = GlobalObjectId.GetGlobalObjectIdSlow(gameObject).ToString();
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

            List<string> materials = new List<string>();
            Renderer renderer = gameObject.GetComponent<Renderer>();
            if (renderer != null)
                foreach (Material material in renderer.sharedMaterials)
                    materials.Add(material == null ? string.Empty : AssetDatabase.GetAssetPath(material));

            List<string> componentTypes = new List<string>();
            foreach (Component component in gameObject.GetComponents<Component>())
                componentTypes.Add(component == null ? "MissingScript" : component.GetType().FullName);

            output.Add(new ActorRecord
            {
                unityGlobalObjectId = objectId,
                parentGlobalObjectId = parentId,
                name = gameObject.name,
                prefabSourcePath = prefab == null ? string.Empty : AssetDatabase.GetAssetPath(prefab),
                worldPositionMeters = transform.position,
                worldRotation = transform.rotation,
                worldScale = transform.lossyScale,
                componentTypes = componentTypes.ToArray(),
                meshAssetPath = meshPath,
                meshAssetGuid = string.IsNullOrEmpty(meshPath) ? string.Empty : AssetDatabase.AssetPathToGUID(meshPath),
                materialAssetPaths = materials.ToArray(),
                avatarAssetPath = avatarPath,
                terrainDataAssetPath = terrainPath
            });

            for (int i = 0; i < transform.childCount; i++)
                AddHierarchy(transform.GetChild(i), objectId, output);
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
