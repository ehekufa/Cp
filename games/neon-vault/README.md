# Neon Vault

A native 3D escape game. Collect the three amber energy cells, avoid the patrol
and reach the gate before oxygen runs out. The exit turns green once powered.

- **WASD / arrows**: move
- **R**: restart after a win or loss
- **Esc**: quit

Run `./neon-vault` from the packaged game directory (requires a Linux desktop
with OpenGL). Sound is optional; the two included original loops switch when
the gate powers up. All simulation and music synthesis are implemented in Ran;
the C adapter handles Raylib rendering, input and audio playback only.
