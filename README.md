# Notepad++ Linux (port Qt5)

Port funcional de [Notepad++](https://github.com/notepad-plus-plus/notepad-plus-plus) a Linux, construido con Qt5.

## Origen

- Código fuente original clonado en `~/notepad-plus-plus-src` (shallow clone de `notepad-plus-plus/notepad-plus-plus`).
- Notepad++ original: C++/Win32 + Scintilla, licencia GPLv3. Este port mantiene el espíritu y la licencia GPLv3.

## Qué incluye (funcional)

- Editor multi-pestaña (abrir varias pestañas, mover, cerrar, cerrar otras/todas).
- Abrir/guardar/guardar como/guardar copia/guardar todo/recargar desde disco.
- Archivos recientes y restauración de sesión.
- Deshacer/rehacer, cortar/copiar/pegar, seleccionar todo.
- Duplicar/eliminar línea, mover línea arriba/abajo, comentar/descomentar (`Ctrl+/`), insertar fecha/hora.
- Buscar/reemplazar (siguiente/anterior, mayúsculas, palabra completa, envolver, contar, reemplazar todo).
- Ir a línea (`Ctrl+G`).
- Números de línea, resaltado de línea actual.
- Resaltado de sintaxis (propio, QSyntaxHighlighter) para: C, C++, Python, JavaScript, TypeScript, Java, C#, Go, Rust, PHP, Bash, HTML, XML, CSS, JSON, Markdown, SQL, INI/Conf y texto normal.
- Detección de lenguaje por extensión.
- Ajuste de línea, mostrar espacios/fines de línea, zoom, pantalla completa.
- Estado: línea/columna, selección, lenguaje, codificación, EOL, zoom.
- Impresión (Qt PrintSupport).
- Arrastrar y soltar archivos.
- Argumentos por línea de comandos: `notepadpp-linux archivo1 archivo2`.
- Menú contextual de pestaña (cerrar/guardar/copiar ruta/abrir carpeta/solo lectura).
- Conversión EOL (LF/CRLF/CR) y selección de codificación (UTF-8/UTF-8 BOM/ISO-8859-1).
- Operaciones de texto: MAYÚSCULAS/minúsculas, trim espacios, eliminar líneas vacías/duplicadas, ordenar A-Z/Z-A.
- Indentar/desindentar selección, auto-indent al Enter.
- Buscar en archivos (Ctrl+Shift+F) con resultados.
- Configuración de fuente y tamaño de tabulación.

## Limitaciones frente al Notepad++ original (honesto)

El Notepad++ original es una app Win32 madura con ~20 años de desarrollo. Este port **no** es un reemplazo 1:1 byte-a-byte; es una base Linux nativa con las funciones núcleo:

- No usa Scintilla/Lexilla (usa `QPlainTextEdit` + resaltador propio). Faltan: folding, macros, multi-cursor avanzado, autocompletado, marcadores, etc.
- No incluye el sistema de plugins de Notepad++ (DLL Win32).
- No incluye todas las funciones avanzadas (column mode avanzado, macro recorder, function list, project panels, etc.).
- Codificación: lee/escribe UTF-8 (el original soporta muchas más).

Para un port "completo" absoluto se necesitaría portar/adaptar Scintilla, el sistema de plugins y cada diálogo; este proyecto deja la base lista para extender.

## Compilar

```bash
cd ~/notepadpp-linux
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
./build/notepadpp-linux
```

## Dependencias

- Qt5 Widgets + PrintSupport (`qt5-base` en Arch/CachyOS)
- CMake, g++ (C++17)

## Licencia

GPLv3 (compatible con el proyecto original Notepad++).
