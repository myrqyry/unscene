# Shared inspector component

This directory is the canonical source for the GPL-3.0-or-later inspector
transform form consumed by Unscene and Aftermarket. The Aftermarket repository
vendors a revision-pinned copy, so either plugin builds and installs alone,
without fetching a network dependency or loading the other module.

The component owns native Qt controls, staged transform values, exact
untouched-field precision and transform serialization. Hosts own selected item
identity, collection validity, presentation, preset storage and native undo.
Do not move host-specific state into this directory.

When updating the component, run the Unscene inspector unit and native probes,
commit the source, then sync the exact revision into Aftermarket using its
shared-inspector sync script; run its build and native inspector probe too.
Existing preset formats remain unchanged.
