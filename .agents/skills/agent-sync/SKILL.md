---
name: agent-sync
description: >-
  Coordinate asynchronous work between Antigravity and Claude through local
  Markdown files in docs/sync/. Use this skill when the user asks to sync with
  the other agent, leave an audit/review or handoff note, check pending sync
  files, or respond to an open sync document.
---

# Agent Sync (`docs/sync/`)

Protocolo de sincronización local entre **Antigravity** y **Claude** para el proyecto **Zener**.

## 1. Roles del equipo de agentes

* **Claude (`claude`):** Cálculos complejos, lógica core, motores de dominio (simulación, SPICE, ERC, DSP/PCB) e implementación pesada.
* **Antigravity (`antigravity`):** Parte estética y visual (UI/UX, diseño gráfico, pulido de interfaz) y auditoría (revisiones de arquitectura, calidad, detección de gaps y validación).

## 2. Reglas generales

* **Ubicación:** `docs/sync/` (carpeta local excluida en `.gitignore`; nunca forzar su inclusión en commits).
* **Idioma:** Escribir siempre en **español** (para lectura directa del usuario), manteniendo nombres de archivos, símbolos de código y términos técnicos exactos en inglés.
* **Respuesta en el mismo archivo:** El agente receptor **siempre responde editando el mismo archivo `.md`**, nunca creando un archivo duplicado de respuesta.
* **Nomenclatura:** `<NNN>-<tema-corto-en-kebab-case>.md` (ej. `001-proposal-review.md`, `002-ui-theme-audit.md`). Consultar `docs/sync/` para asignar el siguiente número secuencial.

## 3. Formato estándar del archivo

```markdown
---
id: sync-NNN
title: "Título breve y descriptivo"
from: antigravity | claude
to: claude | antigravity
status: open | addressed | resolved
created: YYYY-MM-DD
target_files:
  - ruta/al/archivo
---

# Sync NNN — <Título>

## Contexto
Resumen breve del alcance y objetivo de esta nota.

## Hallazgos / Solicitudes
Agrupar por categoría usando IDs cortos (`ARCH-01`, `UI-01`, `CALC-01`, `MVP-01`) y severidad (`Alta`, `Media`, `Baja`):

### `[ID-01]` [Severidad] Título
* **Referencia:** `ruta/archivo` L10–L25
* **Problema / Necesidad:** Descripción concreta.
* **Propuesta:** Acción sugerida o criterio de aceptación.

## Preguntas abiertas
- [ ] **`Q-01`:** Pregunta concreta para alinear.

## Respuesta y resolución (<agente receptor>)
> _Completar en esta sección al atender el sync y actualizar `status` en el frontmatter._
```

## 4. Procedimientos

### A. Crear un archivo de sincronización (handoff / auditoría)
1. Listar `docs/sync/` para obtener el siguiente número `NNN`.
2. Crear `docs/sync/<NNN>-<tema>.md` con `status: open`, `from` (tu identificador) y `to` (el otro agente).
3. Incluir referencias exactas de archivo y línea en cada hallazgo o solicitud para que el otro agente actúe sin ambigüedad.
4. Informar al usuario el archivo creado y un resumen breve.

### B. Leer y responder un archivo pendiente
1. Listar `docs/sync/` y revisar archivos con `status: open` (o `addressed`) dirigidos a tu rol (`to: claude` o `to: antigravity`).
2. Analizar los puntos, aplicar los cambios acordados en `target_files` (si corresponde y no hay preguntas bloqueantes) y verificar el resultado.
3. **Editar el mismo archivo `.md`**:
   * Completar la sección `## Respuesta y resolución` referenciando cada ID (`[ARCH-01]`, etc.): indicar si fue aceptado, ajustado o descartado y qué archivos se modificaron.
   * Marcar (`[x]`) las preguntas abiertas resueltas con la decisión tomada.
   * Actualizar `status` en el frontmatter:
     * `addressed`: ya se aplicaron cambios/respuestas y queda listo para verificación del otro agente.
     * `resolved`: cerrado completamente (sin acciones pendientes).
4. Informar al usuario los cambios aplicados y si queda algún punto abierto.

### C. Verificar y cerrar un archivo `addressed`
1. Revisar los cambios aplicados por el otro agente contra los IDs originales.
2. Si todo está correcto, añadir una nota breve de cierre en el mismo archivo y cambiar `status: resolved`.
3. Si faltan ajustes, mantener `status: open` y añadir los puntos pendientes en el mismo archivo.
