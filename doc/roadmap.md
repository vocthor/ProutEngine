# ProutEngine — Roadmap d'implémentation

Ce document suit l'avancement du moteur. Les phases 0 à 5 ont amené le code vers l'architecture décrite dans `architecture.md`. Elles sont terminées et résumées dans la section « Acquis » ; le détail des tâches d'origine reste dans l'historique git de ce fichier. Les phases suivantes ajoutent des fonctionnalités, et chaque tâche se vérifie indépendamment.

**Légende** : ⬜ À faire — 🚧 En cours — ✅ Terminé — ⏸️ Reporté

_Dernière mise à jour : 26 décembre 2026._

---

## État actuel

Deux exécutables partagent le même moteur (`prout_core`) :

- `ProutGame` : la `GameLayer` seule, qui joue directement ;
- `ProutEditor` : la `GameLayer` plus l'`EditorLayer`, qui démarre en mode édition.

Le moteur affiche une scène PBR chargée depuis un fichier JSON. On peut l'éditer dans un éditeur ImGui et la lancer avec Play / Stop. Jolt Physics est intégré au build, mais pas encore utilisé.

**Ordre conseillé pour la suite** : la phase 8 (physique), en commençant par 8.1. Ses prérequis (7.4 et 7.5) sont prêts.

---

## Acquis

Tâches livrées, regroupées par domaine.

| Domaine        | Ce qui existe                                                                                                                                                                                                                                                                                                                                                                                             | Anciennes tâches  |
| -------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------- |
| Ressources GPU | RAII partout via `AutoRelease` (VAO, buffers, textures, shaders). `GPUBuffer<Target>` pour les VBO, EBO et UBO. Les buffers appartiennent à leur `Mesh`.                                                                                                                                                                                                                                                  | 0.1–0.6, 4.0      |
| Core           | `Log`, `Window`, `Timer`, `Application`. Pile de `Layer` et `EngineContext` (services partagés par les layers). Pas fixe à 60 Hz (`onFixedUpdate`). Deux `main.cpp` de quelques lignes.                                                                                                                                                                                                                   | 1.1–1.5, 7.4      |
| Input          | `InputManager` : callbacks GLFW et file d'événements, distribués aux layers (`Layer::onEvent`), qui peuvent les consommer. `InputState` : touches, boutons et souris, un pour le jeu et un pour l'éditeur. `CameraController`. `Camera` ne dépend plus de GLFW.                                                                                                                                           | 2.1–2.4, 7.3      |
| Scène          | `Transform`, `Light` unique (`color + intensity`), `Entity`, `Scene`. ID d'entité stable (UUID 64 bits, sérialisé).                                                                                                                                                                                                                                                                                       | 3.1–3.5, 4.2, 7.1 |
| Rendu          | `Material`. `Mesh::draw` réduit à `glDrawElements`. Cache d'uniforms. `Renderer` (`RenderCommand` triées par shader puis par matériau). UBO caméra. `RenderTarget` : l'écran, ou un rendu offscreen via `Framebuffer`. `LineRenderer` : lignes en espace monde.                                                                                                                                           | 4.1–4.7, 6.1, 7.5 |
| Shading        | Normal mapping, PBR Cook-Torrance, gamma (Reinhard dans le shader).                                                                                                                                                                                                                                                                                                                                       | 6.5, 6.11         |
| Ressources     | `TextureManager` et `ModelManager` : handles opaques et cache par source. Cube intégré (`builtin::cube`).                                                                                                                                                                                                                                                                                                 | 0.3, 5.1–5.4      |
| Sérialisation  | Scène en JSON : entités (avec leur ID), transforms, modèles, lumières, caméra.                                                                                                                                                                                                                                                                                                                            | 6.7               |
| Éditeur        | Docking avec layout par défaut (voir `imgui_ini.md`). Viewport offscreen (FPS, view cube, icônes des lumières et de la caméra, grille au sol, frustum de la caméra). Hiérarchie (ajout de cube, de modèle, de lumière). Inspecteur (édition, Duplicate, Delete, Focus). Gizmo de translation. Caméra éditeur séparée de celle du jeu. Menu File (New, Open, Save, Save As, avec raccourcis). Play / Stop. | 6.6, 7.2, 7.5     |
| Physique       | Jolt 5.7 en sous-module, lié à `prout_core`. Présentation technique dans `jolt.md`.                                                                                                                                                                                                                                                                                                                       | 8.0               |

> Phase 5 : il n'y a pas de `ResourceManager` unique comme prévu dans `architecture.md`. `TextureManager` et `ModelManager` remplissent ce rôle.

---

## Phase 6 — Extensions rendu et moteur

Tâches restantes. Les numéros d'origine sont conservés.

| Statut | #    | Fonctionnalité                 | Complexité | Détail                                                                                                                                                                                                                                                                                                                                        |
| ------ | ---- | ------------------------------ | ---------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ⬜     | 6.2  | **Post-processing**            | Moyenne    | Rendu dans un FBO, puis quad plein écran avec un shader de post-process (bloom, vignette...). Prérequis : 6.1 ✅.                                                                                                                                                                                                                             |
| ⬜     | 6.3  | **Shadow mapping**             | Élevée     | Passe de profondeur depuis le point de vue de la lumière dans un FBO, puis échantillonnage PCF dans le fragment shader. Prérequis : 6.1 ✅.                                                                                                                                                                                                   |
| ⬜     | 6.4  | **Skybox**                     | Faible     | Cubemap et shader dédié, rendue en dernier avec un test de profondeur ≤. Prérequis pour 6.12 (IBL).                                                                                                                                                                                                                                           |
| ⬜     | 6.8  | **ECS**                        | Élevée     | Remplacer `Entity` par un vrai ECS (ex : EnTT). **Pas avant la physique** : `RigidBody` (8.2) sera le premier composant optionnel de `Entity`, et montrera concrètement ce que l'ECS doit couvrir. Écrire la physique sous forme de systèmes (des fonctions qui bouclent sur les entités) : la migration se limitera à remplacer ces boucles. |
| ⬜     | 6.9  | **Instanced rendering**        | Moyenne    | `glDrawElementsInstanced` pour dessiner N fois le même mesh avec des transforms différents.                                                                                                                                                                                                                                                   |
| ⬜     | 6.10 | **Frustum culling**            | Moyenne    | Calculer le frustum depuis la matrice VP, tester les bounding boxes des entités avant de les soumettre au renderer.                                                                                                                                                                                                                           |
| ⬜     | 6.12 | **IBL (Image-Based Lighting)** | Élevée     | Précalculer au chargement une irradiance map (diffuse) et une prefiltered env map (spéculaire) depuis une HDRI, plus une BRDF LUT. Remplace l'`ambientColor` global. Prérequis : 6.4 et 6.11 ✅.                                                                                                                                              |
| ⬜     | 6.13 | **HDR et tonemapping**         | Moyenne    | Rendu dans un FBO HDR (`GL_RGB16F`). Tonemapping ACES ou Filmic en post-process (remplace le Reinhard dans le shader). Réglage d'exposition. Prérequis : 6.1 ✅ et 6.11 ✅.                                                                                                                                                                   |

---

## Phase 7 — Runtime : Edit / Play et fondations

**Objectif** : poser ce dont la physique a besoin, sans Jolt. Ces briques serviront aussi au scripting, à l'animation et à l'audio.

| Statut | #   | Tâche                  | Détail                                                                                                                                                                                                                                                                                                                                                                                                               |
| ------ | --- | ---------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ✅     | 7.1 | **ID d'entité stable** | `EntityId` (UUID 64 bits) porté par `Entity`, attribué par `Scene::addEntity`, clé d'un `std::map`. Sérialisé en hexadécimal ; un ID absent, invalide ou en double est régénéré. La sélection de l'éditeur pointe sur un ID.                                                                                                                                                                                         |
| ✅     | 7.2 | **Edit / Play**        | `SimulationState` dans `EngineContext` : `Playing` par défaut, l'éditeur passe en `Editing`. `PlayModeController` : Play copie la scène, Stop la restaure, et la sélection survit grâce aux ID. En Play, le viewport montre la caméra de jeu, les overlays d'édition sont masqués et le menu File est désactivé. Limite : en Play, Focus déplace la caméra éditeur, qu'on ne voit qu'après Stop.                     |
| ✅     | 7.3 | **Pipeline d'input**   | L'éditeur filtre l'input avant qu'il n'arrive au jeu : en Play, seul passe ce qui se fait dans le viewport, hors saisie de texte. Échap fait Stop dans l'éditeur et ferme `ProutGame`. Fonctionnement et choix décrits dans `architecture.md` (section 2). Limite : `wasKeyPressed` n'est fiable que dans `onUpdate`, pas dans `onFixedUpdate` ; à régler avant 8.5 (`CharacterVirtual`).                            |
| ✅     | 7.4 | **Pas fixe**           | `virtual void onFixedUpdate(float fixedDt)` dans `Layer`. Accumulateur dans `Application::run`, entre la distribution des événements et `onUpdate` : `FIXED_DT = 1/60`, `dt` plafonné à 0,25 s. L'accumulateur n'avance qu'en `Playing`.                                                                                                                                                                             |
| ✅     | 7.5 | **Rendu de lignes**    | `LineRenderer` : `addLine` (une couleur ou un dégradé) et `flush()`, avec un VBO dynamique et les shaders `vs_line.glsl` / `fs_line.glsl`. L'`EditorLayer` le possède et dessine en Edit, après la scène et avec test de profondeur. `SceneLines` fournit la grille au sol et le frustum de la caméra sélectionnée. Choix décrits dans `architecture.md` (section 3.3). Limite : lignes de 1 px, sans anti-aliasing. |
| ⏸️     | 7.6 | **Pause et Step**      | Pause = Playing avec le temps du jeu arrêté ; le rendu et l'éditeur restent actifs. Il faut deux horloges (temps réel et temps du jeu) et 7.4. Step = avancer d'un `FIXED_DT`. Avec la physique, il faudra pousser vers Jolt les modifications faites pendant la pause. En option, « Eject » : afficher la caméra éditeur pendant la pause.                                                                          |
| ✅     | 7.7 | **Indicateur de Play** | En Play, un liseré orange entoure le viewport et toute l'interface est légèrement teintée (`PlayTint`), car ce qui est modifié en Play est perdu au Stop. L'image du jeu n'est ni teintée ni redimensionnée. La teinte change le style ImGui global entre deux frames, avant `beginFrame`.                                                                                                                           |

**Vérification** :

- 7.7 : dans le viewport, le mode Play se distingue du mode Edit au premier coup d'œil.

---

## Phase 8 — Physique (Jolt)

**Objectif** : mettre un rigid body sur une entité dans l'éditeur, cliquer sur Play, voir la simulation, puis cliquer sur Stop et retrouver la scène intacte. `ProutGame` simule directement. Référence : `jolt.md`.

**Prérequis** : 7.4 (pas fixe, ✅), et 7.5 (rendu de lignes, ✅) pour 8.4.

**Architecture** : Jolt reste confiné dans `src/physics/`, seul endroit qui inclut `<Jolt/...>`. Les headers publics (`include/physics/`) n'utilisent que glm.

| Statut | #   | Tâche                        | Détail                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                        |
| ------ | --- | ---------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| ✅     | 8.0 | **Intégration**              | Sous-module `lib/JoltPhysics`, options CMake (tests et samples désactivés), lien vers `prout_core`, `jolt.md`.                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                |
| ⬜     | 8.1 | **`PhysicsWorld`**           | Service pimpl possédé par `Application`, exposé dans `EngineContext`. Il remplace le stub `physicsSystem.hpp`. Initialisation (allocateur, factory, types, `TempAllocatorImpl`, `JobSystemThreadPool`). API : `createBody` / `createBodies`, `destroyBody`, `clear`, `step`, `readTransform`, `teleport`, forces. Conversions glm ↔ JPH dans `physicsConversions.hpp` (Euler XYZ ↔ quaternion). Le layer se déduit du type de mouvement (Static → `NON_MOVING`). Corrections dans `physicsLayers.cpp` : pas de `throw` dans un callback Jolt (Jolt est compilé sans exceptions, donc `std::terminate`), `std::format` avec `{}` au lieu de `%u`, et pas de collision entre deux `NON_MOVING`. |
| ⬜     | 8.2 | **Composant `RigidBody`**    | `std::optional<RigidBody>` dans `Entity`. Champs : type (Static, Kinematic, Dynamic), collider (`Box`, `Sphere` ou `Capsule`, avec un offset), masse, friction, restitution, dampings, facteur de gravité, capteur, CCD, verrouillage de la rotation, et un handle runtime non sérialisé. Sérialisé seulement s'il existe, donc sans changer la version du format. Inspecteur : Add / Remove, réglages, et un bouton « Fit to model » qui calcule l'AABB du modèle.                                                                                                                                                                                                                           |
| ⬜     | 8.3 | **Simulation**               | Au Play, créer les bodies. Dans `onFixedUpdate` : pousser les kinematics, `step`, puis recopier les transforms des bodies dynamiques actifs. Au Stop, vider le monde : le snapshot de 7.2 contient des handles runtime périmés. Modifications pendant le Play : `teleport` du body modifié, et supprimer une entité détruit son body. Scène de test : un sol statique et des cubes dynamiques, dont un tourné de 45°.                                                                                                                                                                                                                                                                         |
| ⬜     | 8.4 | **Debug draw des colliders** | Ajouter `addBox`, `addSphere` et `addCapsule` au `LineRenderer` (7.5). Colliders dessinés depuis les données du composant, donc visibles en Edit comme en Play ; aujourd'hui, l'`EditorLayer` ne dessine ses lignes qu'en Edit. Activables depuis l'éditeur.                                                                                                                                                                                                                                                                                                                                                                                                                                  |
| ⬜     | 8.5 | **Plus tard**                | Raycast et picking (`mUserData` = `EntityId`), événements de contact, `CharacterVirtual` (demande 7.3), `ConvexHull` et `MeshShape` depuis un `Model`, `JPH::DebugRenderer`, layers définis par chaque jeu plutôt que par le moteur.                                                                                                                                                                                                                                                                                                                                                                                                                                                          |

**Vérification** :

- 8.1 : le log d'initialisation de Jolt (nombre de threads) apparaît, et l'arrêt se fait proprement.
- 8.2 : un RigidBody survit à Save puis Open. Les scènes sans RigidBody se chargent sans changement.
- 8.3 : dans `ProutGame`, les cubes tombent et s'immobilisent sur le sol, et le cube tourné garde son orientation. Dans l'éditeur, on peut enchaîner Play / Stop sans fuite de bodies.
- 8.4 : les colliders sont visibles et alignés sur les modèles, en Edit comme en Play.

---

## Dette technique

Petits points connus, à traiter au fil de l'eau.

| Statut | Sujet                              | Détail                                                                                                                                                                                   | Fichiers                                            |
| ------ | ---------------------------------- | ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| 🚧     | Formes intégrées (ex-1.6)          | Le cube existe. Ajouter un plan et une sphère, utiles pour tester la physique (sol, collider sphère).                                                                                    | `modelBuilder.cpp`, `modelManager.cpp`              |
| ⬜     | `assert` en release (ex-0.7)       | Les `assert` disparaissent en release : les remplacer par une vérification qui loggue ou lève une erreur. Les `std::cout` sont déjà remplacés par `Log`.                                 | `shaderProgram.cpp`, `frameBuffer.cpp`              |
| ⬜     | Rotation en quaternion             | `Transform` stocke des angles d'Euler : gimbal lock, et des valeurs qui sautent autour de ±90° de tangage dans l'inspecteur. À envisager avec la physique, qui travaille en quaternions. | `transform.hpp/cpp`                                 |
| ⬜     | Cache de la matrice de `Transform` | Annoncé en 3.1 mais jamais fait (TODO dans `transform.hpp`).                                                                                                                             | `transform.hpp/cpp`                                 |
| ⬜     | État « bound » de `ShaderProgram`  | `bound_` reste vrai si un autre programme est bindé entre-temps (TODO dans `shaderProgram.cpp`).                                                                                         | `shaderProgram.cpp`                                 |
| ⬜     | Logs                               | Écrire dans un fichier, et indiquer l'emplacement de l'appel (`std::source_location`).                                                                                                   | `log.hpp`                                           |
| ⬜     | Rattacher un objet à un autre      | `Light::followCamera` est un cas particulier ; à remplacer par une hiérarchie de transforms (parenting).                                                                                 | `light.hpp`                                         |
| ⬜     | Binding point de l'UBO caméra      | Le `0` est écrit dans trois fichiers : en faire une constante publique de `CameraUBO`.                                                                                                   | `cameraUBO.cpp`, `renderer.cpp`, `lineRenderer.cpp` |
| ⏸️     | Version d'OpenGL                   | Contexte 4.1 et GLSL 4.10. La 4.3 permettrait les SSBO, `layout(binding = …)` et `glObjectLabel` (TODO dans `shader.cpp` et `shaderProgram.cpp`), mais exclurait macOS, limité à la 4.1. | `window.cpp`, shaders                               |

---

## Résumé visuel

```
Phases 0–5 ✅  fondations, rendu, ressources
      │
      ├──► Phase 6  extensions rendu (indépendantes de 7 et 8)
      │
      └──► Phase 7  runtime ─────────────────────► Phase 8  physique
             7.1 ✅ ID d'entité ─────────────────► 8.5 picking, contacts
             7.2 ✅ Play / Stop ─────────────────► 8.3 simulation
             7.3 ✅ pipeline d'input ────────────► 8.5 CharacterVirtual
             7.4 ✅ pas fixe ──┬─────────────────► 8.3 simulation
                               └──► 7.6 Pause / Step
             7.5 ✅ lignes ──────────────────────► 8.4 debug draw

  Dépendances rendu (phase 6) :
  6.5 ✅ normal map ──┐
  4.2 ✅ lumières   ──┴──► 6.11 ✅ PBR ──┬──► 6.12 IBL
  6.4    skybox (cubemap) ───────────────┘
  6.1 ✅ FBO ──┬──► 6.2 post-process
               ├──► 6.3 shadow mapping
               └──► 6.13 HDR (avec 6.11 ✅)
```
