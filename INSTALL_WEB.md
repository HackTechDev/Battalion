# Préparer une version web

Ce didacticiel installe de quoi compiler du C et de l'OpenGL pour le navigateur, le vérifie avec un petit programme, puis compile le jeu, avec le son, les sauvegardes et la manette.

| Outil | Rôle |
|---|---|
| [Emscripten](https://emscripten.org) | Compile le C en WebAssembly, que le navigateur exécute |
| [gl4es](https://github.com/ptitSeb/gl4es) | Traduit l'ancien OpenGL du jeu (`glBegin`, listes d'affichage, `glPushAttrib`) pour WebGL |

Les commandes ont été essayées le 22 décembre 2026 sous Linux, avec Emscripten 7.0.5, gl4es 1.1.7 (`afa2a34`) et Chromium.

> **Licence** : `README.txt` interdit de distribuer une version modifiée sans l'accord de l'auteur. Un essai sur votre ordinateur ne pose pas de problème ; demandez cet accord avant de mettre le jeu en ligne.

## 1. Préparer l'ordinateur

Il faut environ 2 Go de libre et une connexion à Internet.

```sh
sudo apt install git cmake make python3 ffmpeg
```

Tout le reste va dans un dossier à part, hors du dépôt du jeu :

```sh
mkdir -p ~/battalion-web
cd ~/battalion-web
```

## 2. Installer Emscripten

```sh
git clone --depth 1 https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
cd ..
```

Pour reprendre exactement la version essayée, remplacez `latest` par `7.0.5`.

Puis, **dans chaque nouveau terminal** :

```sh
source ~/battalion-web/emsdk/emsdk_env.sh
emcc --version
```

La dernière commande doit afficher un numéro de version.

## 3. Compiler gl4es

```sh
cd ~/battalion-web
git clone --depth 1 https://github.com/ptitSeb/gl4es.git
cd gl4es
emcmake cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DNOX11=ON -DNOEGL=ON -DSTATICLIB=ON
cmake --build build -j4
cd ..
ls gl4es/lib/libGL.a
```

Le fichier `gl4es/lib/libGL.a` doit exister.

## 4. Essayer avec un cube

Ce programme utilise ce dont le jeu a besoin : une liste d'affichage, `glPushAttrib`, le brouillard et GLUT.

```sh
mkdir -p ~/battalion-web/essai
cd ~/battalion-web/essai
```

Enregistrez-y ce texte sous le nom `essai.c` :

```c
#include <GL/gl.h>
#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>

void initialize_gl4es(void);

static GLuint cube;
static float angle;

static void draw(void)
{
    float fog[4] = {0.7, 0.7, 1, 1};

    glClearColor(0.7, 0.7, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-0.8, 0.8, -0.6, 0.6, 1, 50);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0, 0, -5);
    glRotatef(angle, 1, 1, 0);
    glPushAttrib(GL_ENABLE_BIT | GL_FOG_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FOG);
    glFogi(GL_FOG_MODE, GL_LINEAR);
    glFogfv(GL_FOG_COLOR, fog);
    glFogf(GL_FOG_START, 3);
    glFogf(GL_FOG_END, 8);
    glCallList(cube);
    glPopAttrib();
    glutSwapBuffers();
    angle += 1;
}

int main(int argc, char ** argv)
{
    int i, a, b, s;
    float p[3];

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(640, 480);
    glutCreateWindow("essai");
    setenv("LIBGL_USEVBO", "0", 1);
    initialize_gl4es();

    cube = glGenLists(1);
    glNewList(cube, GL_COMPILE);
    glBegin(GL_QUADS);
    for (i = 0; i < 6; i++)
	{
	a = (i / 2 + 1) % 3;
	b = (i / 2 + 2) % 3;
	s = (i % 2) ? 1 : -1;
	glColor3f(i & 1, (i >> 1) & 1, i > 2);
	p[i / 2] = s;
	p[a] = -1; p[b] = -1; glVertex3fv(p);
	p[a] = 1;  glVertex3fv(p);
	p[b] = 1;  glVertex3fv(p);
	p[a] = -1; glVertex3fv(p);
	}
    glEnd();
    glEndList();
    printf("OpenGL : %s\n", glGetString(GL_VERSION));

    glutDisplayFunc(draw);
    glutIdleFunc(glutPostRedisplay);
    glutMainLoop();
    return(0);
}
```

Deux lignes sont propres au web, juste après `glutCreateWindow()` :

- `initialize_gl4es()` démarre gl4es ; il faut l'appeler avant toute fonction OpenGL.
- `LIBGL_USEVBO` à `0` est indispensable : sans lui, la page s'arrête sur « must use array buffers when using element buffer ».

Compilez, puis lancez un petit serveur :

```sh
emcc essai.c -I../gl4es/include ../gl4es/lib/libGL.a -sFULL_ES2=1 -lglut -o essai.html
python3 -m http.server 8000 --bind 127.0.0.1
```

Ouvrez <http://127.0.0.1:8000/essai.html> : un cube coloré tourne sur un fond bleu clair. `Ctrl+C` arrête le serveur.

## 5. Compiler le jeu

Depuis le dépôt du jeu, dans un terminal où Emscripten est activé (étape 2) :

```sh
make web
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

Ouvrez <http://127.0.0.1:8000/> : la démo démarre. Appuyez sur `Espace` pour le menu, puis jouez comme dans la version normale ([HOW_TO_PLAY.md](HOW_TO_PLAY.md)).

- `./buildBattalion.sh` compile en même temps cette version et celle de Linux.
- `./buildBattalion.sh --web --run` fait la même chose en une commande : il active Emscripten lui-même et vérifie que les outils sont là. `EMSDK`, `GL4ES` et `PORT` changent leurs chemins et le port.
- Le résultat est dans `web/`, que git ignore. `make webclean` l'efface.
- Si gl4es est ailleurs : `make web GL4ES=/chemin/vers/gl4es`.
- `tests/web/run.sh` vérifie la page dans un navigateur : voir [tests/README.md](tests/README.md).
- `Échap` ne quitte pas le jeu, une page ne pouvant pas se fermer elle-même. Avec l'option « Souris », cette touche libère le pointeur .

## En cas de problème

| Ce qui se passe | Que faire |
|---|---|
| `ffmpeg: not found` | `sudo apt install ffmpeg`, puis recommencez `make web` |
| `emcc: command not found` | Relancez `source ~/battalion-web/emsdk/emsdk_env.sh` dans ce terminal |
| `undefined symbol: initialize_gl4es` | Vérifiez le chemin de `libGL.a` dans la commande `emcc` |
| La page reste vide quand on ouvre le fichier directement | Passez par le serveur et l'adresse `http://127.0.0.1:8000/` |
| « must use array buffers… » | La ligne `setenv("LIBGL_USEVBO", "0", 1)` manque, ou vient après `initialize_gl4es()` |
| Le cube n'apparaît pas | Ouvrez la console du navigateur (`F12`) et vérifiez que WebGL est activé |

## Particularités et limites

| Sujet | Ce qu'il faut savoir |
|---|---|
| Son | Il ne commence qu'à la première touche ou au premier clic, comme l'exigent les navigateurs, et s'arrête quand la page est cachée |
| Poids | Environ 3,6 Mo, dont 0,9 Mo de musique : `make web` la compresse en MP3 avec `ffmpeg`, et la page la décompresse au démarrage |
| Sauvegardes | Elles sont dans le stockage du navigateur (IndexedDB), pour l'adresse de la page : un autre navigateur, un autre port ou une fenêtre privée ont les leurs. Effacer les données du site les supprime |
| Changer de navigateur | Le bouton en forme de disquette, hors d'une partie, exporte les scores, les réglages, la campagne et les villes dans un fichier, et les importe. L'import remplace tout ce que le navigateur avait gardé. Voir ci-dessous pour l'ordinateur |
| Partie en cours | Son score n'est pas enregistré si vous fermez la page avant la fin ; la campagne, elle, se reprend au début de la ville |
| Manette | Le navigateur ne la voit qu'après l'appui sur un de ses boutons |
| Doigts | Sur un téléphone ou une tablette, un stick et des boutons apparaissent sur l'image dès que l'on touche l'écran, et disparaissent quand on se sert du clavier. Le menu, les choix et l'éditeur se touchent directement. Pour un seul joueur ; tenez l'appareil à l'horizontale |
| Sans connexion | Après une première visite, le navigateur garde le jeu et le montre même quand le site ne répond pas. Le bouton « Installer » du navigateur (« Ajouter à l'écran d'accueil » sur un téléphone) en fait une application. Il faut une adresse en `https`, ou `127.0.0.1` comme ici |
| Plein écran | Le bouton en haut à gauche, ou `F11` ; `Échap` en sort |

Le fichier exporté est une archive `tar`, que la version pour ordinateur peut reprendre. Ces commandes **remplacent** les scores et réglages du même nom :

```sh
tar xf battalion-sauvegardes.tar -C ~                                          # du navigateur à l'ordinateur
tar cf battalion-sauvegardes.tar -C ~ .config/battalion .local/share/battalion  # l'inverse, puis « Importer »
```

La manette et les doigts n'ont été essayés que simulés, et la page que dans Chromium.

Au démarrage, la console affiche une fois `OpenGL error 0x502`, qui vient de gl4es, et quelques `INVALID_ENUM` : aucun effet n'a été constaté sur l'image.

La fluidité dépend de la carte graphique. Pendant les essais, sans carte graphique, le jeu affichait de 30 à 37 images par seconde en 960 × 600.

## Tout enlever

Rien n'est installé ailleurs que dans ce dossier, sauf les paquets de l'étape 1. Vérifiez que vous n'y avez rien ajouté à garder, puis :

```sh
rm -rf ~/battalion-web
```
