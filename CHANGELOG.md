# Cambios

## 1.4.0 — Gelthan en reposo

- Arranque automático al inicializar OpenCode, sin requerir una primera tarea.
- Animación de reposo y aburrimiento tras 120 segundos consecutivos de inactividad en reposo.
- Al ocultar el chat, Gelthan deja de hablar y conserva las conversaciones; vuelve a trabajar si hay otra tarea activa.
- Las respuestas tardías de un diálogo ocultado no lo reabren por sorpresa.
- Seis ciclos de 13 fotogramas, con extremos RGBA idénticos; las cuatro animaciones existentes conservan el diseño y los píxeles originales.
- Documentación de personalización de sprites, validación estricta del build y herramienta opcional de cierre de bucles.
- Previsualización local de aburrimiento con `--preview-bored`.

## 1.3.0 — Gelthan

- Nuevo nombre, protocolo y migración del plugin anterior.
- Chat con una pestaña independiente por sesión, título, estado y borrador.
- Envíos y confirmaciones asociados al turno original mediante nonce.
- Tres temas persistentes: Forja, Espectral y Pergamino.
- Demo de tres sesiones sin conexión a OpenCode.
- Avisos visibles por fallos al recuperar respuestas y por caducidad.
- Continúa el arrastre, la posición guardada y el sonido WAV opcional.
- Tests simulados de sesiones concurrentes, aislamiento de borradores y errores.

## 1.2.0

- Luz Sagrada, conversación y escucha.
- Ventana con respuesta real y envío a OpenCode (una sesión visible).

## 1.1.0

- Arrastre, posición guardada y WAV personalizado.

## 1.0.0

- Mascota de notificaciones, animación de trabajo y aviso de finalización.
