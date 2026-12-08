# KHARVOX THIEF · Community VR controls

Community modifications for **Uncharted 4: A Thief’s End** and an experimental port for **Uncharted: The Lost Legacy** in *Uncharted: Legacy of Thieves Collection*. Requires a legally obtained PC copy of the game and a compatible KHARVOX THIEF 1.3 installation.

The unified launcher can start either campaign. The current patch adds cross-body sidearm handling, long-gun handling behind the shoulder, eligible fast switches, one-handed ledge shooting and automatic sidearm reload while hanging. [Complete control guide in Spanish](docs/controles-vr.md)

**Original project and credit.** KHARVOX THIEF was created by Cactus and published by CactusVRStudios. Thanks to Cactus and the upstream contributors for the VR mod and for inviting community testing. This is a community contribution. Official upstream releases and integration decisions remain with the maintainers. [Original KHARVOX THIEF repository](https://github.com/CactusVRStudios/KHARVOX-THIEF)

## What changed

- Optional gesture climbing in Full VR, with native character animations. Adds continuous lateral travel, deliberate transfers, grip confirmation, climbing down and a push to climb over a ledge.
- Two-arm jumps from standing, running and sliding. Adds sideways impulse with a fixed, headset-relative direction and diagonal input from a planted piton.
- Physical bar swing and release to jump. Physical swimming strokes and a two-grip reach to request the game’s water exit. Hand-over-hand pulls for an attached ground rope.
- A left-handed layout that keeps standard movement and turning sticks. The original full-swap layout remains available.
- Camera attachment adjustments for swimming, crouching and traversal. A Pimax pause guard defers menu-image copies while headset input is unavailable.
- Cinema support includes stereo submission on Pimax, feathered edges and menu pointer size compensation. The local test build also exercised earlier full-body and Frame Generation recovery changes. Their complete 1.3 integration depends on the matching base release.

- Backports Cactus's [v1.4 attic toy-pistol fix](https://github.com/CactusVRStudios/KHARVOX-THIEF/releases/tag/v1.4). The toy pistol uses the game's native reload and cocking behavior.
- Ledge shooting preserves the support hand’s native grip, follows the weapon hand, and uses the rendered muzzle for the projectile ray when available. It retains the original aim trigger and corrects handedness when a sidearm is drawn again.
- The sidearm gesture is across the torso, with no added holster model. The long-gun gesture is behind the weapon-side shoulder. Weapons and the rifle strap are hidden during the holstering animation.

The final play configuration uses the game’s own dive and duel buttons. Experimental free-arm climbing and shadow comparisons were separate tests. The shadow flicker remains unresolved.

## The Lost Legacy

- The dedicated launcher starts Chloe’s campaign directly. Select **Full VR** and enable **Escalada por gestos (experimental)** to activate the gesture controls.
- The port routes climbing, two-arm jumping, bar swing, swimming, water exit and ground-rope pulls through The Lost Legacy’s controller path. The game’s animations and diving controls still apply.
- In Full VR with a left-handed layout, Chloe's pistol retains the drawn left-hand attachment and the initial palm and weapon pose when the right hand takes support. The tester confirmed in the headset that the pistol remained visible, could fire and sat in the hands. The holster gesture is unchanged.
- The head anchor also covers walking in shallow water, which the game reports as a separate movement mode. Package verification passed. This camera change still needs headset confirmation.
- Stereo cinematics can reuse the most recent stereo pair for up to 45 ms when a renderable frame arrives without layers. This targets short gaps seen in the OpenXR logs. In-headset confirmation is pending.
- Package and game-version verification passed for both campaigns. Simulated input checks passed for the two-arm jump, swimming strokes and the request to exit the water. A simulated OpenXR check confirmed that short cinema gaps are filled and that expired or hidden frames stay empty. Piton transfers, bar swing and rope pulls still need scene-by-scene headset testing.

## Files and testing

- [Gesture guide in Spanish](docs/Uncharted-VR-1.3-Guia-de-gestos.png)
- [Corrections and extras in Spanish](docs/Uncharted-VR-1.3-Correcciones-y-Extras.png)
- [Source and build notes](BUILD.md)
- [Independent stick-layout patch](patches/keep-standard-left-handed-sticks.patch)
- [Unified launcher source patch](patches/lost-legacy-launcher-1.3.patch)

The local final launcher passed package, profile and game-version verification. The game and headset were not launched during that verification. Headset behavior varies by scene and runtime.

## License and distribution

The original copyright notice and MIT license are reproduced in [LICENSE](LICENSE). The source snapshot contains the community OpenXR-layer changes and their gesture recognizers. The full local launcher bundles separately licensed runtimes and assets. This source package does not include that launcher, the game, save data, NVIDIA runtimes or third-party assets. Dependencies obtained separately retain their own licenses.
