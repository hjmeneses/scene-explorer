# Scene Explorer

*Every scene and source in OBS as a tree, with search.*

Dock para **OBS Studio** que muestra todas tus escenas y fuentes como un explorador de archivos, con buscador. Sirve para responder rápido "¿en qué escena está esta fuente?".

*[English below](#english)*

![El dock con una búsqueda amplia (escena anidada "Overlay" dentro de Juego y Charla, escena al aire marcada) y buscando "cám": la misma fuente en tres escenas](images/scene-explorer.png)

## Qué hace

- **Árbol completo:** cada escena con sus fuentes, en el mismo orden que la lista de Fuentes. Los grupos y las escenas anidadas se abren como carpetas.
- **Íconos de OBS:** cada fuente lleva el ícono de su tipo, tomado del tema de OBS, así que cambia si cambias de tema.
- **Filtros:** los filtros de cada fuente y escena aparecen dentro de ella, en el orden de su ventana de Filtros; los apagados se ven en gris con la marca *apagado*. Se buscan por nombre como todo lo demás. Doble clic abre la ventana de filtros; clic derecho los activa o desactiva.
- **Buscador:** filtra mientras escribes y abre el camino hasta cada resultado. No distingue mayúsculas ni acentos: `cancion` encuentra "Canción". **Enter** va al primer resultado; **Esc** borra la búsqueda; escribir sobre el árbol también busca.
- **Ir a la fuente:** doble clic (o Enter) en una escena la abre; en una fuente abre su escena y la selecciona en la lista de Fuentes, también dentro de grupos. En Modo Estudio usa la vista previa, no el programa.
- **Estado:** marca la escena **EN VIVO** (y la de **VISTA PREVIA** en Modo Estudio) y muestra en gris lo que está oculto.
- **Clic derecho:** mostrar u ocultar, propiedades, filtros, abrir una escena anidada, expandir o contraer todo.
- Se actualiza solo mientras está visible.

## Instalación

Descarga el instalador de tu sistema (Windows `.zip`, macOS `.pkg`, Ubuntu `.deb`) en [Releases](https://github.com/hjmeneses/scene-explorer/releases). En Windows, descomprime el `.zip` en `C:\ProgramData\obs-studio\plugins\` con OBS cerrado. Luego actívalo en **Paneles → Explorador de escenas**.

### Compilar

Igual que la [plantilla oficial de plugins de OBS](https://github.com/obsproject/obs-plugintemplate), con Qt:

```powershell
cmake --preset windows-x64
cmake --build build_x64 --config RelWithDebInfo
```

Con OBS cerrado, copia `build_x64\rundir\RelWithDebInfo\scene-explorer.dll` a `C:\ProgramData\obs-studio\plugins\scene-explorer\bin\64bit\` y la carpeta `data` a `C:\ProgramData\obs-studio\plugins\scene-explorer\data\`. Actívalo en **Paneles → Explorador de escenas**.

## Transparencia y uso de IA

Siguiendo las [directrices de recursos de OBS](https://obsproject.com/forum/resources/) y la [política de IA de OBS Studio](https://github.com/obsproject/obs-studio/blob/master/CONTRIBUTING.md#aimachine-learning-policy):

- **Asistencia de IA:** Este plugin se desarrolló con apoyo de asistentes de programación de IA para la implementación en C++/Qt, CI y documentación, bajo dirección, revisión y pruebas del autor.
- **Verificación y pruebas:** Probado en OBS Studio 33 en Windows con escenas anidadas, grupos, fuentes ocultas, filtros activos y apagados, y varios tipos de fuente.

---

## English

A dock for **OBS Studio** that shows all your scenes and sources like a file manager, with search. It answers "which scene is this source in?" quickly.

![The dock with a broad search (nested scene "Overlay" inside Juego and Charla, on-air scene marked) and searching "cám": the same source in three scenes](images/scene-explorer.png)

<sub>Captured with OBS in Spanish; the dock follows the OBS language.</sub>

### What it does

- **Full tree:** each scene with its sources, in the same order as the Sources list. Groups and nested scenes open like folders.
- **OBS icons:** each source carries its type's icon, taken from the OBS theme, so it changes when you change themes.
- **Filters:** the filters of each source and scene appear inside it, in the order of its Filters window; disabled ones are greyed out and marked *off*. They are searched by name like everything else. Double-click opens the Filters window; right-click enables or disables them.
- **Search:** filters as you type and opens the path to each match. It ignores case and accents: `cancion` finds "Canción". **Enter** goes to the first match; **Esc** clears the search; typing on the tree searches too.
- **Go to a source:** double-click (or Enter) on a scene opens it; on a source it opens its scene and selects it in the Sources list, inside groups too. In Studio Mode it uses the preview, not the program.
- **Status:** marks the **LIVE** scene (and the **PREVIEW** one in Studio Mode) and greys out what is hidden.
- **Right-click:** show or hide, properties, filters, open a nested scene, expand or collapse all.
- It refreshes on its own while it is visible.

### Installation

Download the package for your system (Windows `.zip`, macOS `.pkg`, Ubuntu `.deb`) from [Releases](https://github.com/hjmeneses/scene-explorer/releases). On Windows, unzip the `.zip` into `C:\ProgramData\obs-studio\plugins\` with OBS closed. Then turn it on in **Docks → Scene Explorer**.

#### Build

Like the official [OBS plugin template](https://github.com/obsproject/obs-plugintemplate), with Qt:

```powershell
cmake --preset windows-x64
cmake --build build_x64 --config RelWithDebInfo
```

With OBS closed, copy `build_x64\rundir\RelWithDebInfo\scene-explorer.dll` to `C:\ProgramData\obs-studio\plugins\scene-explorer\bin\64bit\` and the `data` folder to `C:\ProgramData\obs-studio\plugins\scene-explorer\data\`. Turn it on in **Docks → Scene Explorer**.

### Development Transparency & AI Disclosure

In compliance with the [OBS Project Resource Guidelines](https://obsproject.com/forum/resources/) and the [OBS AI/Machine Learning Policy](https://github.com/obsproject/obs-studio/blob/master/CONTRIBUTING.md#aimachine-learning-policy):

- **AI Assistance:** This plugin was developed with the assistance of AI coding tools for the C++/Qt implementation, CI, and documentation, under the author's direction, review, and testing.
- **Verification & Testing:** Tested in OBS Studio 33 on Windows with nested scenes, groups, hidden items, enabled and disabled filters, and several source types.

## License

GPL-2.0-or-later
