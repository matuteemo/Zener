## Why

The graph shows one signal at a time, so the user cannot compare the input of an amplifier with its output. `@developer` asked for it on 2026-12-23, after building an amplifier with a gain of 4.

## What Changes

* **Second signal:** a selector *Compare with* next to the current one plots a second signal in the same graph, with its own color and latest value.
* **Scale:** signals with the same unit share the scale, so their amplitudes can be compared. A signal with another unit has its own scale, on the right.

`@developer` approved this in chat, ordered the tests and the implementation together, and let `@claude` do it because `@antigravity` has no quota.

**Out of scope:** more than two signals, cursors, trigger and scale controls. They belong to the two-channel oscilloscope of the MVP.

## Capabilities

### New Capabilities

None.

### Modified Capabilities

- `ui`: signal graph with a second signal, and its selector.

## Impact

* **Code:** `modules/ui`. The session, the schemas and the worker do not change.
