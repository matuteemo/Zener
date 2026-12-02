---
name: agent-sync
description: >-
  Coordinate asynchronous work between Antigravity and Claude through local
  Markdown files in docs/sync/. Use this skill when the user asks to sync with
  the other agent, leave an audit/review or handoff note, check pending sync
  files, or respond to an open sync document.
---

# Agent Sync (`docs/sync/`)

Local synchronization protocol between **Antigravity** and **Claude** for the **Zener** project.

## 1. Agent Team Roles

* **Claude (`claude`):** Complex calculations, core logic, domain engines (simulation, SPICE, ERC, DSP/PCB) and heavy implementation.
* **Antigravity (`antigravity`):** Aesthetics and visuals (UI/UX, graphic design, interface polish) and auditing (architecture reviews, quality, gap detection and validation).

## 2. General Rules

* **Location:** `docs/sync/` (local folder excluded in `.gitignore`; never force-add it to commits).
* **Language:** Always write sync files in **Spanish** (for direct user review), keeping file names, code symbols and technical terms exactly in English.
* **Reply in the same file:** The receiving agent **always replies by editing the same `.md` file**, never by creating a duplicate reply file.
* **Naming:** `<NNN>-<short-topic-in-kebab-case>.md` (e.g. `001-proposal-review.md`, `002-ui-theme-audit.md`). Check `docs/sync/` to assign the next sequential number.

## 3. Standard File Format

Sync files are written in Spanish, so this template keeps its Spanish headings:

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

## 4. Procedures

### A. Create a sync file (handoff / audit)
1. List `docs/sync/` to get the next `NNN` number.
2. Create `docs/sync/<NNN>-<topic>.md` with `status: open`, `from` (your identifier) and `to` (the other agent).
3. Include exact file and line references in every finding or request so the other agent can act without ambiguity.
4. Tell the user which file was created, with a short summary.

### B. Read and reply to a pending file
1. List `docs/sync/` and review files with `status: open` (or `addressed`) addressed to your role (`to: claude` or `to: antigravity`).
2. Analyze each item, apply the agreed changes to `target_files` (when appropriate and no question is blocking) and verify the result.
3. **Edit the same `.md` file**:
   * Fill in the `## Respuesta y resolución` section referencing each ID (`[ARCH-01]`, etc.): state whether it was accepted, adjusted or rejected and which files were changed.
   * Check (`[x]`) the resolved open questions, with the decision taken.
   * Update `status` in the frontmatter:
     * `addressed`: changes/answers are applied and ready for the other agent to verify.
     * `resolved`: fully closed (no pending actions).
4. Tell the user which changes were applied and whether any item remains open.

### C. Verify and close an `addressed` file
1. Review the changes applied by the other agent against the original IDs.
2. If everything is correct, add a short closing note in the same file and set `status: resolved`.
3. If adjustments are missing, keep `status: open` and add the pending items in the same file.
