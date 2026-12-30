# SandPandaViewer

*[English version](README.md)*

**SandPandaViewer** affiche en 3D les simulations granulaires produites par
[SandPanda](https://github.com/francoisludewig/SandPanda) : grains et container, image par image ou en
animation. Il permet d'exporter la vue courante en image, ou une série d'images en vidéo.

> SandPandaViewer fait partie d'une suite de cinq logiciels (voir [L'écosystème SandPanda](#lécosystème-sandpanda)).
> Les détails techniques sont dans l'annexe [docs/TECHNIQUE.md](docs/TECHNIQUE.md).

## Fonctionnalités

- **Chargement d'une simulation terminée** : on choisit le dossier, puis l'image de départ, l'image de
  fin et le pas entre les images. Le chargement se fait en arrière-plan, en parallèle, avec une barre
  de progression annulable.
- **Affichage 3D (OpenGL)** des sphères et des parois : plans, disques, cônes, coudes. Une bande
  colorée sur chaque sphère rend sa rotation visible.
- **Container** affiché plein, en fil de fer, ou masqué.
- **Navigation** dans le temps (image précédente ou suivante, lecture, arrêt, retour au début, pas
  réglable) et dans l'espace (rotation, translation, zoom à la souris).
- **Export de l'image courante** en PNG, JPEG ou BMP.
- **Export vidéo** en MP4 (H.264) : nombre d'images par seconde, image de départ, image de fin et pas
  entre les images. L'export garde le point de vue courant.

## Compilation

Prérequis :
- Qt 6 (modules `widgets`, `openglwidgets`, `concurrent`) avec `qmake` ;
- OpenGL, GLU et GLUT ;
- `ffmpeg` dans le `PATH` pour l'export vidéo (`sudo apt install ffmpeg`).

```bash
git clone https://github.com/francoisludewig/SandPandaViewer.git
cd SandPandaViewer
mkdir build && cd build
qmake ../SandPandaViewer.pro
make -j
make install        # dans ~/.local : exécutable, lanceur .desktop et icône
```

Pour une installation pour tous les utilisateurs : `qmake PREFIX=/usr/local ../SandPandaViewer.pro`
puis `sudo make install`.

## Utilisation

1. Lancer `sandpandaviewer`, cliquer sur **Open** et choisir le dossier d'une simulation (celui qui
   contient `Out/`).
2. Choisir les images à charger : première, dernière et pas.
3. Naviguer :

| Action | Commande |
|---|---|
| Tourner la vue | glisser avec le bouton gauche |
| Déplacer la vue | double-cliquer puis glisser |
| Zoomer | molette |
| Réinitialiser la vue | clic sur le bouton du milieu |
| Image précédente / suivante | boutons **−** / **+** |
| Animation | **Play** / **Stop** ; **Reset** revient à la première image |
| Pas de l'animation | champ **Step** |
| Affichage du container | liste **Full / Line / No Container** |

4. Exporter avec **Export Image** ou **Export Video**.

## L'écosystème SandPanda

```mermaid
flowchart LR
    D["SandPandaDesign<br/>conception du dispositif"] -->|"Export/"| S["SandPanda<br/>simulation DEM"]
    Q["SandPandaScheduler<br/>file d'attente"] -->|lance| S
    S -->|"Out/"| V["SandPandaViewer<br/>visualisation"]
    S -->|"Out/"| A["SandPandaAnalytics<br/>post-traitement"]
    S -->|"Start_stop/"| D
```

| Logiciel | Rôle |
|---|---|
| [SandPandaDesign](https://github.com/francoisludewig/SandPandaDesign) | Interface graphique : construction du container, des grains et choix des paramètres |
| [SandPanda](https://github.com/francoisludewig/SandPanda) | Moteur de simulation DEM |
| [SandPandaScheduler](https://github.com/francoisludewig/SandPandaScheduler) | File d'attente de simulations sur un serveur de calcul |
| **SandPandaViewer** | Visualisation 3D, export d'images et de vidéos |
| [SandPandaAnalytics](https://github.com/francoisludewig/SandPandaAnalytics) | Post-traitement : compacité, énergie, convection |

## Développements en cours

- Affichage des forces de contact : tubes entre les centres des grains, de section proportionnelle à
  la force. Les contacts ne sont proposés au chargement que s'ils ont été détectés —
  [PR #2](https://github.com/francoisludewig/SandPandaViewer/pull/2).

## Auteur

François Ludewig.

## Licence

Aucune licence n'est encore définie pour ce dépôt. En l'absence de licence, le code peut être consulté,
mais tous les droits restent réservés à l'auteur.
