import pypandoc

content = r'''# Syeagine — Roadmap de développement

> **Objectif :** construire progressivement un moteur de rendu 3D modulaire, extensible et indépendant de son API graphique. La première version doit être petite, fonctionnelle et testable, mais son architecture doit permettre d'ajouter plus tard OpenGL, Vulkan, Direct3D 12, Metal, un renderer CPU, du ray tracing et une intégration avec Blender.

- **Statut :** cahier de route / spécification de la V1
- **Langage principal :** C++20
- **Plateformes initiales :** Linux, puis Windows
- **Première cible :** rendu temps réel rasterisé
- **Principe central :** le moteur ne doit jamais dépendre directement d'OpenGL ou de Vulkan en dehors de leur backend respectif.

---

## 1. Vision et périmètre

Le projet est divisé en trois couches indépendantes :

1. **Core Engine** : scènes, objets, ressources, matériaux, caméra, transformations, événements, configuration.
2. **Rendering Hardware Interface (RHI)** : interface commune entre le moteur et les API graphiques.
3. **Renderers** : algorithmes de rendu qui utilisent le RHI : Forward, Deferred, Path Tracing, etc.

Le moteur doit pouvoir sélectionner son API au démarrage :

```ini
[renderer]
api = "vulkan"       # opengl, vulkan, plus tard d3d12, metal, software
pipeline = "forward" # forward, deferred, pathtracer
vsync = true
```

Changer d'API ne doit pas nécessiter de modifier le Scene System, les matériaux, les lumières ou l'éditeur. Seul le backend sélectionné change.

### Ce que la V1 doit réellement livrer

La V1 n'essaie pas d'implémenter tous les effets de rendu. Elle doit fournir une base propre :

- une application qui ouvre une fenêtre ;
- un backend OpenGL fonctionnel ;
- un backend Vulkan fonctionnel, ou au minimum une interface Vulkan préparée avec un premier triangle si le matériel/temps le permet ;
- un triangle puis un mesh 3D ;
- caméra et transformations ;
- chargement d'un modèle glTF/GLB ;
- textures et matériau PBR de base ;
- une lumière directionnelle et une lumière ponctuelle ;
- ombres simples par shadow mapping ;
- profondeur, culling et gestion des ressources ;
- un petit panneau de statistiques et de réglages ;
- tests et documentation ;
- possibilité de sélectionner le backend sans changer le code applicatif.

**Définition de terminé :** la même scène de démonstration s'affiche avec les deux backends, avec des différences visuelles limitées et documentées. Si Vulkan n'est pas encore achevé, ne prétends pas qu'il est supporté : marque-le explicitement comme `planned` ou `experimental`.

---

## 2. Choix de stack

| Domaine | Choix initial | Pourquoi |
|---|---|---|
| Langage | C++20 | Contrôle, performance, écosystème graphique |
| Build | CMake | Portable et largement utilisé |
| Dépendances | CMake FetchContent ou gestionnaire de paquets | Reproductibilité |
| Fenêtre / contexte | GLFW | Fenêtre et création de contexte OpenGL / surface Vulkan |
| API graphique 1 | OpenGL 4.5 Core | Premier backend plus rapide à mettre en place |
| API graphique 2 | Vulkan 1.3+ | Backend explicite et contrôle bas niveau |
| Abstraction GPU | RHI maison | Permet de changer d'API |
| Mathématiques | GLM | Vecteurs, matrices, quaternions |
| Interface | Dear ImGui | Outils de debug et panneau de réglages |
| Import de modèles | Assimp au début, glTF dédié ensuite | Importer plusieurs formats ; viser glTF 2.0 |
| Images | stb_image | Chargement des images |
| Format 3D cible | glTF 2.0 / GLB | Format d'échange moderne |
| Shaders | GLSL au départ | OpenGL et compilation SPIR-V pour Vulkan |
| Compilation shaders | glslang / shaderc | GLSL vers SPIR-V pour Vulkan |
| Allocation Vulkan | Vulkan Memory Allocator (VMA) | Simplifie les allocations GPU Vulkan |
| Debug GPU | RenderDoc | Inspecter les passes et ressources |
| Tests | GoogleTest | Tests unitaires |
| Logs | spdlog | Logs structurés |
| Formatage | clang-format | Style cohérent |
| CI | GitHub Actions | Build et tests automatiques |

### Pourquoi commencer par OpenGL ?

OpenGL permet d'obtenir rapidement un premier résultat visuel et d'apprendre les concepts de rendu. Mais l'architecture doit être conçue dès le départ autour du RHI, pas autour d'OpenGL.

Une fois le premier backend stable, Vulkan devient un second backend qui valide la qualité de l'abstraction.

**Ne commence pas par Vulkan et OpenGL simultanément.** Construis une interface minimale, implémente OpenGL, puis ajoute Vulkan. Cela évite de déboguer deux systèmes incomplets à la fois.

### Compatibilité matérielle

Avant de choisir une version d'API, vérifie les capacités réellement disponibles sur la machine :

- OpenGL : version et extensions exposées par le pilote ;
- Vulkan : `vulkaninfo`, version du pilote et extensions ;
- mémoire GPU et limites de textures ;
- prise en charge éventuelle du ray tracing matériel.

Le moteur doit détecter les capacités et désactiver proprement les fonctionnalités indisponibles. Ne suppose jamais que tous les GPU prennent en charge les mêmes fonctions.

---

## 3. Architecture générale

```text
                         APPLICATION / EDITOR
                                  |
                                  v
                           ENGINE CORE
          +-----------------------+-----------------------+
          |                       |                       |
       Scene                 Asset System             Editor/UI
          |                       |                       |
          +-----------------------+-----------------------+
                                  |
                                  v
                           RENDERER API
                       (renderer indépendant)
                                  |
                                  v
                       RENDERING HARDWARE
                         INTERFACE (RHI)
                                  |
                   +--------------+--------------+
                   |              |              |
                   v              v              v
              OpenGL RHI      Vulkan RHI    Future RHI
                                             D3D12 / Metal
```

### Règle d'architecture non négociable

Le code de `engine/scene`, `engine/materials`, `engine/lighting` et `engine/rendering` ne doit pas inclure :

```cpp
#include <GL/gl.h>
#include <vulkan/vulkan.h>
```

Ces inclusions sont réservées aux implémentations de `engine/rhi/opengl` et `engine/rhi/vulkan`, ainsi qu'aux fichiers d'intégration spécifiques.

Le code haut niveau appelle des interfaces abstraites :

```cpp
device->createBuffer(desc);
device->createTexture(desc);
commandList->begin();
commandList->drawIndexed(...);
commandList->end();
```

Il ne doit pas appeler directement `glBindBuffer`, `glDrawElements` ou `vkCmdDrawIndexed`.

---

## 4. Structure de dossiers cible

Ne crée pas immédiatement tous les fichiers. Ajoute les dossiers au fur et à mesure des phases. Cette structure est la destination visée, pas une obligation pour le premier commit.

```text
syeagine-engine/
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── LICENSE
├── .gitignore
│
├── cmake/
│   ├── Dependencies.cmake
│   ├── CompilerWarnings.cmake
│   └── Platform.cmake
│
├── config/
│   └── default.toml
│
├── assets/
│   ├── models/
│   ├── textures/
│   ├── materials/
│   └── environments/
│
├── docs/
│   ├── ARCHITECTURE.md
│   ├── RHI.md
│   ├── RENDER_PIPELINE.md
│   ├── BLENDER_INTEGRATION.md
│   └── decisions/
│
├── engine/
│   ├── core/
│   │   ├── application/
│   │   ├── events/
│   │   ├── logging/
│   │   └── config/
│   │
│   ├── platform/
│   │   ├── window/
│   │   └── filesystem/
│   │
│   ├── math/
│   ├── scene/
│   ├── ecs/
│   ├── assets/
│   ├── materials/
│   ├── lighting/
│   │
│   ├── rhi/
│   │   ├── include/
│   │   │   └── syeagine/rhi/
│   │   ├── opengl/
│   │   ├── vulkan/
│   │   └── null/
│   │
│   ├── rendering/
│   │   ├── render_graph/
│   │   ├── passes/
│   │   ├── forward/
│   │   ├── deferred/
│   │   ├── shadows/
│   │   ├── postprocess/
│   │   └── raytracing/
│   │
│   ├── shaders/
│   │   ├── common/
│   │   ├── glsl/
│   │   └── spirv/
│   │
│   └── editor/
│
├── plugins/
│   └── blender/
│
├── examples/
│   ├── triangle/
│   ├── textured_cube/
│   └── showroom/
│
├── tests/
│   ├── unit/
│   └── integration/
│
└── tools/
    ├── shader_compiler/
    └── asset_inspector/
```

### Responsabilités des modules

- `core` : cycle de vie de l'application, configuration, événements, logs.
- `platform` : fenêtre, système de fichiers et différences entre OS.
- `math` : types mathématiques communs et conventions de coordonnées.
- `scene` : scène, entités, composants, transformations, caméra.
- `assets` : chargement, cache, identifiants et durée de vie des ressources.
- `materials` : description indépendante des matériaux et paramètres PBR.
- `lighting` : données de lumières et règles de scène.
- `rhi` : objets GPU et commandes abstraites.
- `rendering` : organisation des passes et algorithmes de rendu.
- `editor` : interface de contrôle, jamais obligatoire pour utiliser le moteur.
- `plugins` : intégrations externes, dont Blender.

---

## 5. Concevoir le RHI pour changer d'API

Le RHI est le contrat entre le moteur et le GPU. Il ne doit pas essayer de cacher chaque détail des API au prix d'une abstraction gigantesque. Il doit exposer les concepts dont les renderers ont réellement besoin.

### Objets minimums du RHI

- `RenderDevice` : crée les ressources et objets GPU.
- `Buffer` : vertex, index, uniform, storage.
- `Texture` : images 2D, cubemaps, formats et mipmaps.
- `Sampler` : filtrage et répétition.
- `Shader` : programme ou modules compilés.
- `Pipeline` : état de rendu et shaders.
- `DescriptorSet` ou équivalent : ressources liées aux shaders.
- `CommandList` : commandes d'enregistrement.
- `RenderPass` / `Framebuffer` : cibles de rendu selon les besoins du backend.
- `Swapchain` : images présentées à l'écran.
- `Fence` / synchronisation : coordination CPU/GPU.
- `Capabilities` : fonctionnalités disponibles du GPU.

### Exemple d'interfaces conceptuelles

Ce code illustre les responsabilités. Il faudra adapter les signatures aux besoins réels et éviter de créer toute l'API en une fois.

```cpp
namespace syeagine::rhi {

enum class GraphicsAPI {
    OpenGL,
    Vulkan
};

struct DeviceCapabilities {
    bool computeShaders = false;
    bool geometryShaders = false;
    bool tessellationShaders = false;
    bool rayTracing = false;
    bool meshShaders = false;
};

struct BufferDesc {
    size_t size = 0;
    // Usage, mémoire et propriétés à préciser.
};

class Buffer {
public:
    virtual ~Buffer() = default;
};

class CommandList {
public:
    virtual ~CommandList() = default;

    virtual void begin() = 0;
    virtual void end() = 0;
};

class RenderDevice {
public:
    virtual ~RenderDevice() = default;

    virtual DeviceCapabilities capabilities() const = 0;
    virtual std::unique_ptr<Buffer> createBuffer(
        const BufferDesc& desc
    ) = 0;
};

std::unique_ptr<RenderDevice> createRenderDevice(GraphicsAPI api);

}
```

### Points à décider et documenter

1. **Ownership :** qui détruit une ressource ? Utiliser RAII et des handles clairement définis.
2. **Synchronisation :** ne jamais supposer que le GPU a terminé parce que le CPU a fini une fonction.
3. **Formats :** définir des formats abstraits et une table de correspondance par backend.
4. **État :** décrire les états nécessaires sans reproduire toute l'API native.
5. **Descripteurs :** concevoir un système de binding qui peut être traduit vers OpenGL et Vulkan.
6. **Shaders :** définir les entrées, sorties et bindings de manière cohérente.
7. **Capacités :** exposer les options supportées plutôt que supposer qu'elles existent.
8. **Debug :** donner des noms aux ressources GPU et rapporter les erreurs avec le nom du backend.

### Limites à accepter

OpenGL et Vulkan ne fonctionnent pas de la même façon. OpenGL est plus implicite ; Vulkan demande de gérer explicitement davantage de ressources et de synchronisation.

Le RHI doit fournir un modèle commun raisonnable, mais ne doit pas prétendre que toutes les fonctionnalités sont identiques. Pour une fonctionnalité avancée, utilise des capacités et des extensions spécifiques au backend.

---

## 6. Architecture des shaders

Évite de disperser des chaînes GLSL dans les fichiers C++.

Chaque shader doit être un fichier indépendant, versionné et compilé par un outil dédié.

Organisation possible :

```text
engine/shaders/
├── common/
│   ├── camera.glsl
│   ├── lighting.glsl
│   └── pbr.glsl
├── glsl/
│   ├── opengl/
│   └── vulkan/
└── spirv/
```

Pour la V1, tu peux écrire du GLSL et compiler une variante adaptée à chaque backend. Pour Vulkan, le résultat attendu est généralement du SPIR-V. Étudie ensuite Slang si tu veux une solution de shaders plus portable et structurée.

Les shaders doivent partager des conventions documentées :

- espace monde, vue et clip ;
- ordre et convention des matrices ;
- orientation des textures ;
- unités de lumière ;
- gamma et espace colorimétrique ;
- layout des structures CPU/GPU ;
- noms et bindings des ressources.

Ne suppose pas que le même fichier shader peut être utilisé sans adaptation dans toutes les API.

---

## 7. Scène, matériaux et ressources indépendants du GPU

Le moteur doit conserver les données de scène en mémoire CPU sous une forme indépendante de l'API graphique.

Exemple de données conceptuelles :

```cpp
struct Transform {
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};
};

struct PBRMaterial {
    glm::vec4 baseColor{1.0f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    glm::vec3 emission{0.0f};
    // Handles vers les textures, opacity, etc.
};
```

La scène ne doit pas stocker un `GLuint` ou un `VkImage`. Elle stocke des identifiants de ressources du moteur. Le backend crée et possède les objets GPU correspondants.

### Import et export

- Cible prioritaire : glTF 2.0 / GLB.
- Conserver les données sources utiles : meshes, matériaux, textures, hiérarchie, caméras.
- Prévoir un système d'identifiants stable pour les assets.
- Séparer le chargement CPU du téléversement GPU.
- Prévoir les erreurs d'import : fichier invalide, texture absente, format non pris en charge.

---

# 8. Roadmap détaillée : construire la première version

Travaille phase par phase. Chaque phase doit compiler et avoir un résultat observable avant de passer à la suivante.

## Phase 0 — Préparer le projet

**Objectif :** obtenir une base C++ propre.

À faire :

- [ ] Créer le dépôt Git.
- [ ] Installer un compilateur C++20.
- [ ] Installer CMake et Ninja.
- [ ] Ajouter GLFW, GLM, spdlog et Dear ImGui.
- [ ] Configurer `clang-format`.
- [ ] Créer un exécutable `syeagine_sandbox`.
- [ ] Ajouter les logs et une configuration simple.
- [ ] Ajouter un workflow CI Linux qui compile le projet.

**Livrable :** une application C++ qui compile, démarre, écrit un log et se ferme proprement.

**Ne pas faire :** ajouter Vulkan, l'ECS, le Render Graph ou le système de matériaux maintenant.

## Phase 1 — Fenêtre et premier backend OpenGL

**Objectif :** afficher un triangle.

À faire :

- [ ] Créer une abstraction `Window`.
- [ ] Créer une fenêtre GLFW.
- [ ] Créer le contexte OpenGL dans le backend OpenGL.
- [ ] Charger les fonctions OpenGL avec un loader adapté (par exemple GLAD).
- [ ] Effacer l'écran avec une couleur.
- [ ] Créer un vertex shader et un fragment shader.
- [ ] Créer un vertex buffer et un vertex array.
- [ ] Dessiner un triangle.
- [ ] Afficher les erreurs OpenGL et activer les messages debug.

**Livrable :** `examples/triangle` affiche un triangle.

## Phase 2 — Première version du RHI

**Objectif :** faire disparaître OpenGL du code applicatif.

À faire :

- [ ] Définir `GraphicsAPI`.
- [ ] Définir `RenderDevice`, `Buffer`, `Texture`, `Shader`, `Pipeline` et `CommandList` au strict minimum.
- [ ] Déplacer tout le code OpenGL dans `rhi/opengl`.
- [ ] Créer une factory `createRenderDevice()`.
- [ ] Ajouter un backend `Null` pour les tests sans GPU.
- [ ] Ajouter un test qui vérifie la sélection du backend.
- [ ] Vérifier qu'aucun fichier de `scene` ou `rendering` n'inclut les headers OpenGL.

**Livrable :** l'exemple triangle utilise uniquement le RHI et le backend OpenGL.

## Phase 3 — Géométrie et caméra

**Objectif :** afficher des objets 3D.

À faire :

- [ ] Ajouter vertex/index buffers.
- [ ] Ajouter les matrices model, view et projection.
- [ ] Ajouter une caméra perspective.
- [ ] Ajouter les contrôles clavier/souris.
- [ ] Créer un cube et un plan.
- [ ] Ajouter depth testing.
- [ ] Ajouter back-face culling.
- [ ] Ajouter le redimensionnement de la fenêtre et du viewport.

**Livrable :** une scène avec plusieurs meshes, une caméra libre et une profondeur correcte.

## Phase 4 — Scene System et ressources

**Objectif :** ne plus coder les objets directement dans `main.cpp`.

À faire :

- [ ] Créer `Scene`, `Entity` et `Transform`.
- [ ] Commencer avec une architecture simple ; introduire un ECS complet uniquement si le besoin est réel.
- [ ] Ajouter `MeshRenderer` et `CameraComponent`.
- [ ] Ajouter un système d'identifiants d'assets.
- [ ] Importer un modèle glTF/GLB.
- [ ] Charger des textures.
- [ ] Séparer les données CPU des ressources GPU.
- [ ] Gérer les erreurs et les ressources manquantes.

**Livrable :** une scène chargée depuis un fichier et non construite entièrement dans le code.

## Phase 5 — Matériaux et éclairage PBR

**Objectif :** obtenir un rendu 3D convaincant.

À faire :

- [ ] Définir le matériau PBR metallic/roughness.
- [ ] Ajouter base color, metallic, roughness, normal map et emission.
- [ ] Implémenter une BRDF microfacet de type Cook-Torrance.
- [ ] Ajouter une lumière directionnelle.
- [ ] Ajouter une lumière ponctuelle.
- [ ] Ajouter une lumière spot.
- [ ] Ajouter un environnement simple.
- [ ] Définir une convention de couleur linéaire et sRGB.
- [ ] Ajouter le tone mapping de base.

**Livrable :** une scène avec plusieurs matériaux et lumières, avec une exposition et une couleur cohérentes.

## Phase 6 — Ombres

**Objectif :** ajouter des ombres dynamiques.

À faire :

- [ ] Créer une depth texture.
- [ ] Ajouter un shadow pass.
- [ ] Implémenter le shadow mapping pour une lumière directionnelle.
- [ ] Corriger le shadow acne avec un bias adapté.
- [ ] Ajouter PCF pour adoucir les bords.
- [ ] Ajouter les ombres des lumières ponctuelles ou spot plus tard.
- [ ] Documenter les limites et le coût GPU.

**Livrable :** les objets projettent et reçoivent des ombres.

## Phase 7 — Render Graph minimal

**Objectif :** rendre les passes explicites et composables.

À faire :

- [ ] Définir les ressources d'entrée et de sortie de chaque passe.
- [ ] Déclarer les dépendances entre passes.
- [ ] Détecter l'ordre d'exécution.
- [ ] Détecter les lectures avant écriture.
- [ ] Gérer les textures intermédiaires.
- [ ] Ajouter les passes de shadow, geometry/forward et post-process.
- [ ] Ajouter des noms et des statistiques par passe.

**Livrable :** le renderer construit et exécute un graphe de rendu simple.

Ne cherche pas à créer immédiatement un Render Graph aussi complexe que celui d'un moteur commercial. Commence par un graphe linéaire avec dépendances explicites.

## Phase 8 — Ajouter Vulkan comme deuxième backend

**Objectif :** prouver que le RHI est réellement indépendant.

À faire :

- [ ] Vérifier le support Vulkan sur la machine.
- [ ] Créer instance, surface, physical device et logical device.
- [ ] Créer la swapchain.
- [ ] Gérer les command buffers et la synchronisation.
- [ ] Créer buffers, images et memory allocation.
- [ ] Ajouter les pipelines et les descripteurs.
- [ ] Compiler les shaders en SPIR-V.
- [ ] Reproduire le triangle.
- [ ] Reproduire la scène de la V1.
- [ ] Comparer les résultats OpenGL et Vulkan.

**Livrable :** l'utilisateur peut choisir `opengl` ou `vulkan` dans la configuration, sans changer le code de la scène.

Si le backend Vulkan n'est pas complet, ne bloque pas toute la V1 : publie d'abord OpenGL comme backend stable et indique clairement l'état de Vulkan.

## Phase 9 — Interface de debug

**Objectif :** contrôler le moteur sans modifier le code.

À faire :

- [ ] Intégrer Dear ImGui.
- [ ] Afficher FPS et temps CPU/GPU si disponible.
- [ ] Afficher les objets de la scène.
- [ ] Modifier les propriétés de la caméra.
- [ ] Modifier les propriétés des lumières.
- [ ] Modifier metallic, roughness et emission.
- [ ] Activer/désactiver les ombres.
- [ ] Choisir le backend au lancement.
- [ ] Afficher les capacités du GPU et les erreurs.

**Livrable :** un petit éditeur de scène/debugger.

## Phase 10 — Stabilisation et version 1.0

**Objectif :** livrer une version reproductible.

- [ ] Ajouter une scène de démonstration.
- [ ] Ajouter des tests unitaires.
- [ ] Ajouter des tests d'intégration pour chaque backend disponible.
- [ ] Tester plusieurs résolutions.
- [ ] Tester l'absence de textures et les fichiers invalides.
- [ ] Vérifier la destruction propre des ressources.
- [ ] Mesurer les performances.
- [ ] Documenter les fonctionnalités supportées et non supportées.
- [ ] Ajouter les instructions de build Linux.
- [ ] Ajouter les instructions de build Windows.
- [ ] Créer un tag Git `v1.0.0`.

**Critère de sortie V1 :** une scène glTF avec caméra, matériaux PBR, lumières, ombres et interface de réglage fonctionne sur le backend stable. Le second backend est annoncé selon son véritable niveau de validation.

---

## 9. Après la V1 : catalogue des fonctionnalités de rendu

Les fonctionnalités suivantes sont des extensions. Ne les commence pas avant d'avoir un renderer stable et des tests de référence.

### Géométrie et visibilité

- Frustum culling
- Occlusion culling
- Instanced rendering
- GPU-driven rendering
- Level of Detail (LOD)
- Meshlets et mesh shaders
- Terrain et displacement

### Matériaux et éclairage

- Image Based Lighting (IBL)
- Irradiance maps
- Prefiltered environment maps
- Area lights
- Clearcoat
- Transmission et refraction
- Subsurface scattering
- Anisotropy
- Volumetric materials

### Ombres

- Cascaded Shadow Maps
- Variance Shadow Maps
- Contact shadows
- Point-light cube shadows
- Ray-traced shadows

### Reflets et illumination globale

- Screen Space Reflections (SSR)
- Screen Space Global Illumination (SSGI)
- Probe-based GI
- Voxel GI
- Ray-traced reflections
- Ray-traced global illumination
- Path tracing

### Post-processing

- Bloom
- SSAO
- TAA
- FXAA
- Motion blur
- Depth of field
- Color grading
- HDR et tone mapping
- Vignette
- Chromatic aberration
- Sharpening
- Temporal upscaling

### Volumétrie et effets

- Fog
- Volumetric fog
- Volumetric lighting
- God rays
- Particles
- Smoke et clouds

### Autres modes de rendu

- Forward
- Forward+
- Deferred
- Tiled / clustered lighting
- Hybrid rasterization + ray tracing
- Offline path tracing
- CPU reference renderer

Chaque fonctionnalité doit être un module ou une passe avec ses propres tests, ses prérequis et ses capacités requises.

---

## 10. Préparer une intégration future avec Blender

Il faut distinguer trois niveaux d'intégration.

### Niveau 1 — Échange de scènes et d'assets (à faire en premier)

C'est la voie la plus réaliste pour commencer :

- importer et exporter glTF/GLB ;
- conserver meshes, matériaux, textures et transformations ;
- documenter les propriétés non prises en charge ;
- créer un addon Blender Python pour exporter une scène vers le format accepté par le moteur ;
- permettre au moteur de charger les assets exportés.

Cela ne remplace pas le moteur de rendu Blender, mais crée un workflow d'échange.

### Niveau 2 — Addon Blender et aperçu externe

Un addon peut :

- envoyer une scène ou ses données au moteur ;
- lancer le moteur comme processus externe ;
- afficher ses résultats dans une fenêtre externe ou via une intégration adaptée ;
- transmettre les modifications de scène.

Un addon Python ne donne pas automatiquement accès à toutes les couches internes du viewport Blender. Il faut tenir compte des API publiques et de leurs limites.

### Niveau 3 — Intégration profonde comme moteur de rendu Blender

C'est un projet distinct et beaucoup plus complexe. Il faudra étudier l'architecture des render engines de Blender, ses API C/C++, son système de données et les mécanismes d'intégration prévus par la version ciblée.

Une intégration profonde peut demander un adaptateur spécifique, voire des modifications ou une extension côté Blender. Ne conçois pas la V1 en supposant qu'un backend Vulkan/OpenGL peut simplement être branché dans Blender.

### Décision à prendre dès maintenant

Garde le cœur du moteur indépendant de Blender. Prévois une API publique stable et des formats d'échange. L'intégration Blender sera un plugin/adaptateur séparé, pas une dépendance du cœur.

---

## 11. Règles de conception pour garder le moteur modulaire

1. **Dépendances à sens unique :** le cœur ne dépend jamais d'un backend graphique.
2. **Interfaces petites :** n'ajoute une abstraction que lorsqu'un besoin concret existe.
3. **RAII :** les ressources C++ ont une durée de vie explicite.
4. **Handles :** la scène référence les ressources par identifiants, pas par handles natifs GPU.
5. **Capacités :** chaque backend annonce ce qu'il sait faire.
6. **Pas de global state :** éviter les singletons qui rendent les tests difficiles.
7. **Erreurs explicites :** retourner des erreurs descriptives, ne pas masquer les échecs.
8. **Tests :** chaque nouveau module doit avoir au moins un test pertinent.
9. **Démonstrations :** chaque phase doit produire un exemple exécutable.
10. **Documentation :** documenter les décisions d'architecture dans `docs/decisions/`.
11. **Performance mesurée :** profiler avant d'optimiser.
12. **Pas de promesses prématurées :** distinguer `stable`, `experimental`, `planned` et `unsupported`.

### Décisions techniques à consigner

Pour les décisions importantes, créer un fichier ADR (Architecture Decision Record), par exemple :

```text
docs/decisions/
├── 0001-cpp20-and-cmake.md
├── 0002-rhi-abstraction.md
├── 0003-opengl-first.md
├── 0004-gltf-as-exchange-format.md
└── 0005-render-graph.md
```

Chaque ADR décrit le contexte, les options, la décision et ses conséquences.

---

## 12. Comment travailler avec un assistant IA sans perdre la maîtrise du code

Le but est de comprendre et de construire le moteur, pas de recevoir des centaines de fichiers inconnus.

Pour chaque phase :

1. Demande une explication du concept et du rôle des fichiers.
2. Demande une seule petite tâche à la fois.
3. Écris toi-même le code, avec une aide ciblée si nécessaire.
4. Compile après chaque changement.
5. Lis les erreurs et comprends leur origine.
6. Demande une revue de ton code plutôt qu'une réécriture complète.
7. Fais un commit Git lorsque l'étape fonctionne.
8. Passe à la tâche suivante uniquement quand tu peux expliquer le fonctionnement.

### Format de travail conseillé

Pour chaque étape, exige :

- objectif précis ;
- notions à comprendre ;
- fichiers à créer ou modifier ;
- interfaces attendues ;
- petites tâches ordonnées ;
- commande de compilation ;
- résultat visuel ou test attendu ;
- erreurs fréquentes ;
- critères de validation.

Ne demande pas de générer tout le moteur en une seule réponse.

---

## 13. Premier sprint : ce que tu dois faire maintenant

Ne commence que par ce sprint.

### Tâche 1 — Vérifier l'environnement

Sur Linux, vérifie :

```bash
g++ --version
cmake --version
ninja --version
pkg-config --modversion glfw3
```

Pour OpenGL, vérifie aussi la version réellement exposée par le pilote avec un outil comme `glxinfo -B` si disponible.

Pour Vulkan, plus tard :

```bash
vulkaninfo --summary
```

### Tâche 2 — Créer le dépôt

```bash
mkdir -p ~/Projects/syeagine-engine
cd ~/Projects/syeagine-engine

git init
mkdir -p engine/core examples/triangle docs tests
touch README.md CMakeLists.txt
```

### Tâche 3 — Premier exécutable

Créer un petit programme C++20 qui :

- démarre ;
- écrit `Syeagine starting...` ;
- affiche une version ;
- se termine proprement.

### Tâche 4 — Build reproductible

Créer une configuration CMake minimale et compiler avec Ninja.

### Tâche 5 — Fenêtre

Ajouter GLFW et ouvrir une fenêtre vide. Gérer sa fermeture correctement.

**Arrête-toi ici.** Ne passe au triangle qu'une fois le projet, la compilation et la fenêtre parfaitement compris.

---

## 14. Liens de référence

Utilise en priorité la documentation officielle et les spécifications.

- [CMake documentation](https://cmake.org/documentation/)
- [GLFW documentation](https://www.glfw.org/docs/latest/)
- [OpenGL Reference Pages](https://registry.khronos.org/OpenGL-Refpages/)
- [Khronos Vulkan Documentation](https://docs.vulkan.org/)
- [Vulkan Tutorial](https://vulkan-tutorial.com/)
- [GLM documentation](https://github.com/g-truc/glm)
- [Dear ImGui](https://github.com/ocornut/imgui)
- [Assimp](https://github.com/assimp/assimp)
- [glTF specification](https://registry.khronos.org/glTF/)
- [Khronos glTF PBR](https://www.khronos.org/gltf/pbr/)
- [Vulkan Memory Allocator](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator)
- [RenderDoc](https://renderdoc.org/)
- [Physically Based Rendering book](https://www.pbr-book.org/)
- [Blender Python API](https://docs.blender.org/api/current/)
- [Blender source code](https://github.com/blender/blender)

---

## 15. Tableau de suivi

Mets à jour ce tableau au fur et à mesure du développement.

| Phase | Statut | Date | Notes |
|---|---|---|---|
| 0. Base C++ / CMake | ⬜ À faire | | |
| 1. Fenêtre / triangle OpenGL | ⬜ À faire | | |
| 2. RHI minimal | ⬜ À faire | | |
| 3. Géométrie / caméra | ⬜ À faire | | |
| 4. Scène / assets | ⬜ À faire | | |
| 5. PBR / éclairage | ⬜ À faire | | |
| 6. Ombres | ⬜ À faire | | |
| 7. Render Graph | ⬜ À faire | | |
| 8. Backend Vulkan | ⬜ À faire | | |
| 9. Interface de debug | ⬜ À faire | | |
| 10. Stabilisation V1 | ⬜ À faire | | |

Légende : ⬜ À faire · 🟡 En cours · ✅ Terminé · 🔴 Bloqué

---

## Conclusion

La priorité n'est pas d'avoir immédiatement tous les effets graphiques. La priorité est de construire une base qui ne sera pas à réécrire lorsque tu ajouteras une nouvelle API, un nouveau renderer ou une intégration externe.

**Ordre recommandé : C++/CMake → fenêtre → triangle OpenGL → RHI → géométrie → scène → PBR → ombres → Render Graph → Vulkan → éditeur → extensions avancées → intégration Blender.**

Construis une petite fonctionnalité complète, teste-la, comprends-la, puis passe à la suivante.
'''

output_path = "/mnt/data/SYEAGINE_ENGINE_ROADMAP.md"
pypandoc.convert_text(content, "md", format="md", outputfile=output_path, extra_args=["--standalone"])
print(output_path)
