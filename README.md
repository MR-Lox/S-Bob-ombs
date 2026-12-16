<p align="center"><img src="docs/banner.svg" alt="S-Bob-ombs" width="100%"></p>

**S-Bob-ombs** est un portage PC **non officiel** de *Scott Pilgrim vs. The World: The Game* (version
Xbox 360), obtenu par recompilation statique avec le [SDK ReXGlue](https://github.com/rexglue/rexglue-sdk).

> [!IMPORTANT]
> Ce dépôt ne contient **aucun fichier du jeu** : ni données, ni exécutable, ni code généré. Il faut
> **votre propre exemplaire**, acheté sur Xbox 360. Le jeu est construit sur votre machine et ne doit
> pas être partagé. Projet sans lien avec les ayants droit du jeu ni avec Microsoft.

## Ce que ça apporte

| | |
|---|---|
| 🖥️ **Affichage** | Plein écran ou fenêtre, sans le cadre noir des téléviseurs |
| 🎛️ **Menu intégré** | `F1` ou bouton `Back`, dans le style pixel du jeu |
| 📺 **Effets rétro** | Scanlines, vignettage, bezel de télévision |
| ⏩ **Saut des logos** | Démarrage direct sur l'avis de sauvegarde |
| 🌍 **Langue** | Français, anglais, allemand, espagnol, italien, japonais |
| 🚪 **Sortie propre** | Quitter le jeu ferme la fenêtre |

<p align="center"><img src="docs/menu.svg" alt="Menu d'options" width="420"></p>

## Il vous faut

- Windows 10 ou 11 (64 bits) et une carte graphique Direct3D 12.
- Une manette **XInput** (type Xbox). Les autres ne sont pas reconnues.
- Le paquet du jeu copié depuis votre console : un gros fichier sans extension, dans
  `…\58410A2C\000D0000\`.
- Plusieurs Go libres et une connexion internet.

## Installation

1. Bouton **Code → Download ZIP**, puis décompressez dans un dossier simple (ex. `C:\S-Bob-ombs`).
2. Double-cliquez sur **`Installer.bat`**.
3. Confirmez que vous avez acheté le jeu, puis choisissez votre paquet.
4. Acceptez l'installation des outils manquants (Visual Studio Build Tools, LLVM).
5. Lancez **S-Bob-ombs** depuis le Bureau.

L'installeur télécharge le SDK ReXGlue 0.15.0 depuis sa publication officielle et vérifie son
empreinte.

## Nettoyage après installation

- Les fichiers temporaires de compilation sont supprimés automatiquement (gardés en cas d'échec).
- L'installeur **propose**, sans jamais l'imposer, de désinstaller les outils qu'il a lui-même
  installés, de supprimer votre paquet Xbox 360 et de supprimer le kit. La réponse par défaut est non.
- Si le paquet est votre seule copie du jeu, gardez-le.

## Icône

Le jeu reçoit une icône « SP ». Pour utiliser la vôtre, placez un fichier `scott.ico` dans
`project\src` **avant** de lancer `Installer.bat`.

## En cas de problème

- Si la compilation échoue, son journal est dans `%LOCALAPPDATA%\S-Bob-ombs-build\build.log`
- Seule la version du jeu pour laquelle le portage a été écrit est acceptée.
- Désinstaller : supprimez `%LOCALAPPDATA%\Programs\S-Bob-ombs` et le raccourci (copiez d'abord le
  sous-dossier `user` pour garder vos sauvegardes).

> [!NOTE]
> Jeune projet : l'installation a été testée sur une machine disposant déjà des outils de
> compilation. L'installation automatique de ces outils reste à éprouver.

## In short (English)

Unofficial static-recompilation PC port kit for the Xbox 360 game. **No game files included**: you need
your own purchased copy. Run `Installer.bat`, pick your XBLA package, and the game is built locally.

## Sous le capot

| Fichier | Rôle |
|---|---|
| `project/src/main.cpp` | Réglages du runtime et fermeture du jeu |
| `project/src/options_menu.cpp` | Menu `F1` et effets d'écran |
| `project/src/scott_pilgrim_hooks.cpp` | Saut des logos, en mémoire |
| `installer/Stfs.cs` | Extraction vérifiée du paquet Xbox Live |

Merci à l'équipe de **ReXGlue**, sans qui ce projet n'existerait pas.
