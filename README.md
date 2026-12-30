# Gelthan ⚔️

**El paladín de escritorio que te avisa cuando OpenCode termina una tarea.**

Gelthan es una pequeña mascota animada para Windows que se comunica con OpenCode ejecutado en WSL. Pica piedra mientras trabajas, invoca la Luz Sagrada al terminar, muestra la respuesta y te deja continuar la conversación con el agente.

> Versión 1.4 · Antes llamado OpenCode Buddy.

## Qué hace

- Aparece en reposo desde que se inicializa el plugin de OpenCode.
- Seis animaciones: reposo, aburrimiento, minería, Luz Sagrada, conversación y escucha. Todas comienzan y terminan en el mismo fotograma.
- Tras 120 segundos en reposo sin interactuar con Gelthan, muestra la animación de aburrimiento. No se activa mientras trabaja o muestra una conversación.
- Ventana de conversación con una pestaña independiente por sesión raíz de OpenCode.
- Tres temas seleccionables: **Forja**, **Espectral** y **Pergamino**. La selección se recuerda.
- Cada pestaña conserva su respuesta, su borrador y el destino del siguiente mensaje. Las actualizaciones de otras sesiones no sobrescriben tu texto.
- Las sesiones activas, las completadas y las que tienen errores se distinguen en la pestaña. Asterisco = respuesta nueva; … = trabajo o envío en curso; ✓ = respuesta; ! = incidencia.
- Arrastre de la mascota, posición guardada y sonido opcional proporcionado por ti.
- Sin servicios externos propios, sin claves adicionales ni modelo separado para resumir.

## Instalación (Windows 10/11 x64 + WSL)

1. Cierra OpenCode cuando no esté trabajando y cierra también la mascota anterior con clic derecho o `./Gelthan.exe --stop` (si utilizas OpenCode Buddy: `./OpenCodeBuddy.exe --stop`).
2. Descarga y extrae el ZIP de la release en una carpeta **normal de Windows** (por ejemplo `C:\Users\TU_USUARIO\Downloads\Gelthan`).
3. Desde WSL, entra en esa carpeta (adapta la ruta):

   ```bash
   cd "/mnt/c/Users/TU_USUARIO/Downloads/Gelthan"
   bash install.sh
   ```

   El instalador detecta la versión de OpenCode. Si ya tenías el plugin gestionado por el instalador anterior, lo retira y configura Gelthan. No sobrescribe otros plugins. El ejecutable debe quedar en Windows, no en un directorio exclusivo de Linux.

4. Reinicia OpenCode completamente. Si utilizas un servicio persistente, reinícialo también cuando no tenga tareas activas.
5. Comprueba el reposo (debería aparecer al iniciar OpenCode), el modo aburrido y la demo antes de una tarea real:

   ```bash
   ./Gelthan.exe --start
   ./Gelthan.exe --preview-bored
   ./Gelthan.exe --demo
   ```

   El modo `--preview-bored` muestra el aburrimiento sin esperar dos minutos, siempre que no haya una tarea o conversación abierta. Haz clic sobre el paladín para volver al reposo o al chat si hay pestañas. La demo muestra tres sesiones ficticias; no invoca OpenCode ni envía instrucciones. Cierra cualquier sesión real antes de ejecutar la demo: esta sustituye las pestañas de la mascota en memoria.

El instalador escribe el plugin `gelthan.js` en la carpeta de plugins de OpenCode, respetando `OPENCODE_CONFIG_DIR` y `XDG_CONFIG_HOME`. Para OpenCode 1.x instala el adaptador V1; para 2.x instala el adaptador V2. La detección se puede forzar con `bash install.sh ./Gelthan.exe 1` (o `2`). El arranque automático se vincula a la inicialización del plugin, no al inicio de Windows. Si OpenCode usa un servicio persistente ya iniciado, reinícialo para cargar el plugin nuevo. Esta versión ha sido probada con simulaciones locales; queda validar el comportamiento integral en Windows.

### Si vienes de una versión anterior

- Utiliza la **nueva carpeta completa**: no basta con copiar el EXE. Ejecuta `bash install.sh` y reinicia OpenCode.
- Copia tu propio sonido `jobs-done.wav` a la carpeta de Gelthan si deseas mantenerlo.
- La posición anterior se conserva a propósito usando la ruta de configuración local heredada.
- La v1.4 añade comandos nuevos al protocolo. Evita ejecutar al mismo tiempo el EXE antiguo y el nuevo: cierra el antiguo y reinstala el plugin. El instalador también intenta detener la instancia configurada anteriormente. Conserva el WAV opcional junto al nuevo ejecutable.

## Uso

| Acción | Resultado |
| --- | --- |
| Clic izquierdo en reposo o durante el trabajo | Abre las sesiones conservadas si existen; sin sesiones, reinicia la cuenta de aburrimiento y permanece en reposo. |
| Clic en una pestaña | Cambia a esa conversación sin perder el borrador anterior. |
| Responder / clic izquierdo al conversar | Activa el campo editable y la animación de escucha. |
| Enviar | Envía únicamente a la sesión seleccionada. |
| Forja / Espectral / Pergamino (botón superior derecho) | Cambia al siguiente tema y guarda la elección. |
| Flechas en la barra de pestañas | Navega entre grupos de tres pestañas cuando hay más. |
| Cerrar pestaña | Quita la pestaña seleccionada; si está trabajando o enviando, oculta la ventana sin cancelar la tarea. |
| X de la ventana | Oculta la conversación sin borrar los borradores; Gelthan vuelve a reposo o a minería si hay una tarea activa. |
| Arrastrar el paladín | Cambia y guarda la posición. |
| Clic derecho sobre el paladín | Cierra Gelthan. |

Las pestañas se crean para las sesiones raíz observadas por el plugin; no para subagentes. Se conserva la última respuesta por sesión, no todo el historial. Una sesión que empieza antes de cargar el plugin puede no aparecer hasta un nuevo evento. No se cambia automáticamente la pestaña seleccionada mientras la ventana esté abierta. Las respuestas nuevas en otras pestañas se marcan con un asterisco. Hasta 128 sesiones en memoria; tres pestañas visibles por página en el ancho inicial. Puedes cerrar las que ya no uses.

Al ocultar una conversación, una respuesta tardía de ese mismo turno no fuerza su reapertura. Podrás volver a leerla al hacer clic en Gelthan; una finalización nueva sí puede abrir el chat automáticamente. El reloj de aburrimiento se reinicia al interactuar, cerrar el chat o volver al reposo tras una actividad. Gelthan permanece visible aunque no tenga pestañas; el clic derecho lo cierra y `--hide` lo oculta explícitamente.

Si una respuesta no está disponible o ha caducado, verás el estado correspondiente. Los permisos de respuesta caducan a los 30 minutos, para evitar que un diálogo antiguo envíe instrucciones sin querer. Consulta OpenCode antes de volver a enviar si se perdió una confirmación. No hay reintentos automáticos de instrucciones.

### Sonido opcional

Pon un archivo WAV PCM de tu elección, llamado `jobs-done.wav`, junto a `Gelthan.exe`. Si no existe o no puede reproducirse, Gelthan usa el sonido estándar del sistema. El repositorio y las releases **no incluyen sonidos ni recursos de terceros**. No publiques sonidos de videojuegos de los que no tengas autorización.

### Comandos manuales

```bash
./Gelthan.exe --start         # Arranca en reposo (también al abrir el EXE)
./Gelthan.exe --preview-bored # Previsualiza aburrimiento sin esperar 120 segundos
./Gelthan.exe --demo          # Tres conversaciones de ejemplo sin conexión
./Gelthan.exe --work prueba   # Estado de trabajo manual
./Gelthan.exe --done prueba   # Luz Sagrada y espera de respuesta (no hay SDK en modo manual)
./Gelthan.exe --hide          # Limpia la interfaz y oculta la mascota
./Gelthan.exe --stop          # Cierra el proceso
./Gelthan.exe --mute
./Gelthan.exe --unmute
./Gelthan.exe --reset-position
./Gelthan.exe --duration 10  # Límite del aviso si sigue esperando y el chat no se abre
bash install.sh --uninstall
```

## Arquitectura

```text
OpenCode (WSL)
   └─ plugin JavaScript (eventos y SDK local)
         ├─ estados de sesión y títulos
         ├─ lectura del último texto real del asistente
         ├─ archivos de intercambio UTF-16LE con nonce aleatorio
         └─ invocación del ejecutable Windows
                └─ Gelthan.exe: Win32 + pixel art + chat por pestañas
```

- El programa no tiene servidor web ni inicia ninguna conversación automáticamente.
- Las respuestas son texto plano, no HTML ejecutable; no se incluyen partes de razonamiento o tool calls.
- Los archivos transitorios están en `.gelthan-bridge/`, junto al ejecutable. Se eliminan al consumir o invalidar los intercambios cuando ambos lados siguen funcionando. Una interrupción abrupta puede dejar archivos privados en la carpeta: no la subas a GitHub.
- La identidad del turno se valida antes de enviar una instrucción. No se envían instrucciones automáticamente.
- El sonido, la posición y los temas son locales. Se conserva la antigua carpeta de posición `%LOCALAPPDATA%\OpenCodeBuddy` para compatibilidad; el tema se guarda allí también.

## Compilación y pruebas

El ejecutable es nativo x64, sin Python ni Node adicionales en Windows. El proceso de construcción se realiza desde un Linux/WSL x86-64. Requisitos:
- GCC, GNU assembler y GNU ld con soporte `i386pep`
- Python 3 y Pillow
- Node.js para las pruebas del plugin

```bash
python3 -m pip install Pillow
python3 build.py Gelthan.exe
bash test.sh
sha256sum Gelthan.exe
```

El build transforma las animaciones GIF originales en fotogramas BGRA premultiplicados y crea un PE x64 con imports Win32. La ventana usa controles nativos, botones pintados y paletas en `chat.inc`. Se puede ampliar o cambiar las paletas editando `palettes[]` y recompilando.

El ejecutable no está firmado digitalmente; Windows puede advertirlo. Comprueba el SHA-256 de la release y no desactives la protección de Windows.

## Personalización y creación de animaciones

Las animaciones se guardan en `assets/`. El archivo `idle.png` es la imagen de referencia del personaje (no se incorpora como animación). Se puede redibujar el arte o sustituir cualquiera de los seis GIF sin cambiar la máquina de estados.

| GIF | Estado de OpenCode / Gelthan | Fotogramas | Tiempo por fotograma | Duración del ciclo |
| --- | --- | ---: | ---: | ---: |
| `idle.gif` | Arranque / espera / chat oculto sin trabajo | 13 | 200 ms | 2,60 s |
| `bored.gif` | 120 s consecutivos en reposo sin interacción | 13 | 200 ms | 2,60 s |
| `working.gif` | Tarea en curso / minería | 13 | 140 ms | 1,82 s |
| `done.gif` | Finalización / Luz Sagrada | 13 | 140 ms | 1,82 s |
| `talking.gif` | Chat visible con respuesta | 13 | 140 ms | 1,82 s |
| `listening.gif` | Campo de respuesta activo | 13 | 140 ms | 1,82 s |

**Contrato de sprites (obligatorio para el build actual):**

- Lienzo de **352 × 352 píxeles**, cuadrado, idéntico en todos los fotogramas. El programa lo muestra a **224 × 224 píxeles** mediante vecino más cercano, conservando el pixel art.
- GIF animado, fondo transparente real, sin recuadros ni texto flotante. Usa hasta 255 colores opacos por fotograma y reserva una entrada para transparencia.
- Exactamente **13 fotogramas**, con bucle infinito (`loop=0`) y el tiempo fijo de la tabla. El programa usa los tiempos del contrato, no esperas arbitrarias en el GIF.
- **El fotograma 13 tiene que ser una copia exacta del fotograma 1**, incluidos transparencia, posición y colores. No basta con que las poses se parezcan. El build rechaza bucles cuyos extremos difieran.
- Diseña el movimiento para volver progresivamente a la pose inicial: sin teletransporte de manos, espada, silueta, suelo o cámara. Conserva la posición de los pies y el centro del personaje. Ejemplo: poses 1–7 para la ida, 6–1 para la vuelta; en minería, conserva el golpe y la recuperación hasta la pose inicial.
- Mantén el margen de seguridad en los bordes, la escala del personaje, el estilo de píxel, la misma paleta de armadura y la espada. El arte debe ser propio o contar con autorización para redistribuirlo.

### Flujo para creadores

1. Crea y exporta el GIF en un editor de pixel art, comprueba los 13 fotogramas y copia la pose inicial al último.
2. Opcionalmente, si tienes un GIF de 12 poses de 352 × 352 px y transparencia, el pequeño script incluido puede recomponerlo conservando los colores visibles y cerrando el ciclo:

   ```bash
   python3 tools/close_loop.py mi_animacion.gif assets/idle.gif --kind idle
   ```

   Por defecto las animaciones de gestos vuelven por las poses 1–7–1. Para minería, conserva las 12 poses de golpe y recuperación más la copia de la primera. Se puede seleccionar `--mode full` o `--mode return`. Si las poses consecutivas son idénticas, algunos exportadores fusionan fotogramas: usa poses intermedias distintas y valida los 13 fotogramas. El script exige rutas de entrada y salida distintas para no sobrescribir el original.

3. Ejecuta `python3 build.py Gelthan.exe`. Valida dimensiones, número de fotogramas, tiempos, transparencia, igualdad exacta de los fotogramas de inicio y final y convierte a fotogramas BGRA.
4. Prueba la animación en Windows con `--start`, `--preview-bored` y `--demo`; el modo demo permite ver minería, Luz Sagrada, conversación y escucha pulsando Responder. Para simular los 120 s reales, abre el modo reposo sin conversación y no interactúes durante dos minutos.
5. Para publicar una modificación, recompila el EXE, actualiza el SHA-256 y confirma que no contiene recursos privados o protegidos de terceros.

Los estados y su prioridad están en `choose_animation()` (archivo `buddy.c`); los bucles y tiempos se validan en `build.py`. Cambiar dimensiones o cantidad de fotogramas **requiere actualizar** el contrato del build, la documentación y las pruebas; no basta con sustituir el GIF.

### Código fuente

```text
buddy.c               # Proceso Windows, ventana transparente, animación y comandos
chat.inc              # Pestañas, conversaciones, temas y puente de envío
build.py              # Generación de assets e imports; compilación PE
install.sh            # Instala y migra el plugin en WSL
assets/               # Arte original de Gelthan
plugin/common.mjs     # Estados, mensajes y puente de sesiones
plugin/v1.mjs         # Adaptador OpenCode V1
plugin/v2.mjs         # Adaptador OpenCode V2
plugin/test*.mjs      # Pruebas simuladas de eventos y sesiones
test_native.c         # Pruebas de estado nativo con Win32 simulado
test.sh               # Pruebas de regresión
tools/close_loop.py   # Herramienta opcional para cerrar un bucle GIF
```

## Estado del proyecto

Versión experimental. Se han verificado compilación, estructura PE, estados nativos simulados y pruebas con sesiones concurrentes. Se han validado seis bucles con extremos RGBA idénticos y la transición de reposo a aburrimiento a los 120 segundos mediante reloj simulado. Falta validar en Windows la interfaz, el arranque automático y el flujo integral con OpenCode en WSL. La compatibilidad con otras versiones de OpenCode dependerá de sus SDK y eventos.

Antes de publicar un repositorio público, el propietario debe elegir la licencia que desea aplicar. No se ha asignado una licencia automáticamente.
