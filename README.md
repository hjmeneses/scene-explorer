# Scene Explorer

*Every scene and source in OBS as a tree, with search.*

Dock para **OBS Studio** que muestra todas tus escenas y fuentes como un explorador de archivos, con buscador. Sirve para responder rápido "¿en qué escena está esta fuente?".

*[English below](#english)*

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

A dock for **OBS Studio** that shows every scene and source as a file-manager-style tree, with search.

- **Full tree:** each scene with its sources, in Sources-list order; groups and nested scenes open like folders.
- **OBS icons:** each source shows its type's icon, taken from the current OBS theme.
- **Filters:** each source and scene lists its filters, in Filters-window order; disabled ones are grayed out and marked *off*. They are searchable by name. Double-click opens the Filters window; right-click enables or disables them.
- **Search:** filters as you type and opens the path to each match; ignores case and accents. **Enter** goes to the first match, **Esc** clears; typing on the tree also searches.
- **Go to a source:** double-click (or Enter) a scene to open it, or a source to open its scene and select it in the Sources list, groups included. In Studio Mode it uses the preview.
- **Status:** marks the **LIVE** scene (and **PREVIEW** in Studio Mode) and greys out hidden items.
- **Right-click:** show/hide, properties, filters, open a nested scene, expand/collapse all.
- Refreshes on its own while visible.

**Install:** download the package for your system (Windows `.zip`, macOS `.pkg`, Ubuntu `.deb`) from [Releases](https://github.com/hjmeneses/scene-explorer/releases), then enable it under **Docks → Scene Explorer**.

**Build:** like the official [OBS plugin template](https://github.com/obsproject/obs-plugintemplate) with Qt.

### Development Transparency & AI Disclosure

In compliance with the [OBS Project Resource Guidelines](https://obsproject.com/forum/resources/) and the [OBS AI/Machine Learning Policy](https://github.com/obsproject/obs-studio/blob/master/CONTRIBUTING.md#aimachine-learning-policy):

- **AI Assistance:** This plugin was developed with the assistance of AI coding tools for the C++/Qt implementation, CI, and documentation, under the author's direction, review, and testing.
- **Verification & Testing:** Tested in OBS Studio 33 on Windows with nested scenes, groups, hidden items, enabled and disabled filters, and several source types.

## License

GPL-2.0-or-later
