# SandPandaViewer — annexe technique

Ce document décrit les fichiers lus, l'architecture et les choix techniques de SandPandaViewer (branche
`main`). Pour une présentation générale, voir le [README](../README.md).

## Fichiers lus

SandPandaViewer lit le dossier `Out/` d'une simulation SandPanda :

| Fichier | Contenu utilisé |
|---|---|
| `Out/grain_<n>.txt` | une ligne par sphère : `n sp r x y z q0 q1 q2 q3 vx vy vz wx wy wz body nhb` |
| `Out/container_<n>.txt` | position, orientation et dimensions des parois |

Les fichiers sont comptés à partir de `grain_0.txt` tant que les numéros se suivent. La fenêtre de
chargement propose ensuite la première image, la dernière et le pas. L'ordre des sphères est fixé par le premier fichier lu.

## Architecture

```
main.cpp, mainwindow.*        fenêtre principale (boutons, liste d'affichage du container)
myglwidget.*                  rendu OpenGL, caméra, animation, export image et vidéo
loadrangedialog.*             choix des images à charger
exportvideodialog.*           paramètres de l'export vidéo
stripeonsphere.*              dessin d'une sphère avec sa bande de rotation
Repository/
  simulationloader.*          chargement en arrière-plan (QtConcurrent + QPromise)
  sphererepository.*          sphères : position, orientation et rayon par image
  containerrepository.*       parois par image
Model/                        sphère, plan, disque, cône, coude, vitesse
deploy/                       lanceur .desktop et icône pour l'installation Linux
```

### Chargement

Le chargement s'exécute dans un thread secondaire (`QtConcurrent::run`) et ne touche à aucun objet
graphique.
- **Grains** : les fichiers sont lus en parallèle, chaque fichier remplissant sa propre case, avec un
  analyseur numérique rapide (`std::from_chars`).
- **Progression** : elle est proportionnelle au volume de données lu.
- **Annulation** : elle arrête le chargement proprement.
- **Résultat** : les données (`SimulationData`) sont transférées d'un bloc au widget OpenGL à la fin.

### Rendu

- OpenGL en pipeline fixe, via `QOpenGLWidget`.
- Repère : un point (x, y, z) de la simulation est affiché en (y, z, −x) dans le repère OpenGL, de
  sorte que l'axe vertical z de la simulation apparaît vertical à l'écran.
- Chaque sphère est dessinée avec une bande colorée orientée par son quaternion, ce qui rend les
  rotations visibles.

### Export

- **Image** : `grabFramebuffer()` relance le rendu au point de vue courant et renvoie une image Qt,
  enregistrée en PNG, JPEG ou BMP.
- **Vidéo** : pour chaque image choisie, le rendu est envoyé en RGB brut sur l'entrée standard de
  `ffmpeg`, lancé par `QProcess`. Aucun fichier temporaire n'est écrit. Commande utilisée :

  ```
  ffmpeg -f rawvideo -pix_fmt rgb24 -s LxH -r FPS -i - -c:v libx264 -preset veryfast -crf 18 \
         -pix_fmt yuv420p -movflags +faststart sortie.mp4
  ```

  - La taille de la vidéo est celle de la zone OpenGL, ramenée à des dimensions paires.
  - L'animation est suspendue pendant l'export, puis l'image courante est restaurée.
  - L'export est annulable ; une vidéo interrompue est supprimée.

## Limites connues

- Les bodies (`particle_<n>.txt`) et les sphères creuses (`hollowBall_<n>.txt`) ne sont pas encore
  affichés.
- La vidéo a la résolution de la fenêtre. Pour une résolution fixe, il faudrait rendre dans un
  framebuffer hors écran de la taille voulue.
- Toutes les images choisies sont gardées en mémoire. Pour de très longues simulations, utiliser un
  pas entre les images.
- L'export vidéo nécessite `ffmpeg` dans le `PATH`.
