# KHARVOX THIEF · Community VR controls

Community modifications for **Uncharted 4: A Thief’s End** and an experimental port for **Uncharted: The Lost Legacy** in *Uncharted: Legacy of Thieves Collection*. Requires a legally obtained PC copy of the game and a compatible KHARVOX THIEF 1.3 installation.

The unified launcher can start either campaign. The current patch adds cross-body sidearm handling, long-gun handling behind the shoulder, eligible fast switches, one-handed ledge shooting and automatic sidearm reload while hanging. [Complete control guide in Spanish](docs/controles-vr.md)

**Original project and credit.** KHARVOX THIEF was created by Cactus and published by CactusVRStudios. Thanks to Cactus and the upstream contributors for the VR mod and for inviting community testing. This is a community contribution. Official upstream releases and integration decisions remain with the maintainers. [Original KHARVOX THIEF repository](https://github.com/CactusVRStudios/KHARVOX-THIEF)

## Shaak4 community fork

KHARVOX THIEF was created by **CactusVRStudios**. Thanks to Cactus and the upstream contributors for building the mod and making the source available. This fork adds optional VR controls and targeted compatibility changes for *UNCHARTED: Legacy of Thieves Collection*. [Original project](https://github.com/CactusVRStudios/KHARVOX-THIEF)

The changes below are in the [community 1.3 branch](https://github.com/Shaak4/KHARVOX-THIEF/tree/community-vr-1.3). The unified launcher targets both *A Thief’s End* and *The Lost Legacy*. Choose **Full VR** and enable **Escalada por gestos (experimental)** for gesture traversal and motion steering. The [community 1.4 source branch](https://github.com/Shaak4/KHARVOX-THIEF/tree/community-vr-1.4) is a separate port. The latest 1.3 features listed here have yet to be verified on 1.4.

### Movement and traversal

- **Climbing.** Use the grip buttons to hold a ledge. Gesture left or right to traverse and return the hand to center or press grip to stop. Reach and make a deliberate impulse for transfers. Supports climbing down and a downward arm push to climb over a final ledge. The game supplies the character animations.
- **Jumping.** Lift both arms from standing, running or sliding. Lateral impulse gestures use a headset-relative direction, and a planted climbing piton supports diagonal jumps. Pimax uses a more deliberate jump threshold.
- **Bar swings.** Hold the grips, swing with physical motion and release to request a jump when the swing qualifies.
- **Grappling rope.** Climb by reaching higher, squeezing the grip and pulling down. Reach lower and move the gripping hand up to descend. Alternate hands to continue. Ground rope pulls use a separate hand-over-hand gesture.
- **Swimming.** Breaststroke motions supply forward input. Look down to dive, ahead to swim forward or up to surface while stroking. Use both grips and reach toward an edge to request the game's water-exit animation. Manual controls remain available.
- **Head and body alignment.** Camera corrections cover swimming, shallow-water walking, crouching, jumps, ledge catches, climb-up and swing animations. The crouch-to-stand transition releases the head correction gradually.

### Driving

- **Free arms and native grip.** Arms track independently when free. Press either grip while driving to put that hand into the original steering animation. Release it to restore arm tracking.
- **Physical steering.** Tilt one controller or rotate both hands together. The grip captures the neutral angle. A dead zone, smoothing and progressive response limit unintended steering. *A Thief’s End* also applies the requested axis at the final controller publish point.
- **Stick priority.** The stick can steer at any time and restores the original two-hand driving pose while active.
- **Direction indicator.** A small steering-wheel graphic sits low in the headset view and rotates with the hands. Both grips must be held. It hides when a grip is released or when the stick takes over. The public source draws an original wheel graphic in code.

### Weapons, interactions and stealth

- **Left-handed layout.** Keep standard stick placement while using the left hand for the weapon, or choose the full swap. Chloe’s left-handed pistol keeps its original palm, finger and weapon alignment when the right hand supports it. The left-hand attachment is repaired during the weapon update if needed.
- **Holstering and fast switching.** Reach across the torso for the sidearm, on the right side for left-handed play and the left side for right-handed play. Long guns remain behind the weapon-side shoulder. Compatible draws and direct slot changes use the faster native selection path. The weapon and supported rifle strap are hidden during the holstering animation.
- **Ledge combat.** Aim and fire with the tracked weapon hand while hanging. The other hand retains its native grip. The firing path uses the rendered muzzle when available and corrects handedness when redrawing a sidearm. Automatic sidearm reload is limited to the ledge context.
- **Attic toy pistol.** Includes Cactus's native toy-pistol reload and cocking fix backported from [upstream v1.4](https://github.com/CactusVRStudios/KHARVOX-THIEF/releases/tag/v1.4).
- **Interaction prompts.** Gameplay and combat prompts that use the keyboard `E` symbol for the standard interact action display the mapped VR face button when a supported controller profile is active. The community base also includes headset-centered interaction queries and HUD projection. Missing prompts in particular 6DoF scenes remain under investigation.
- **Tall-grass stealth.** The add-on checks the live crouch state and the game’s grass predicate before preserving visual concealment. Brief loss of the grass signal can be bridged at a stationary position with previously confirmed contact. Automatic room-scale locomotion is suppressed while crouched in confirmed grass, so headset movement cannot quietly relocate the player. Stick locomotion is available. Standing removes grass concealment and normal visual detection can resume.
- **Detection scope.** *A Thief’s End* also filters the guard-knowledge visual stimulus for a covered player. This extra path is specific to *A Thief’s End*. Hearing and scripted alerts retain native behavior.

### Cinematics, compatibility and source

- Stereo cinemas on Pimax, feathered edges with menu pointer compensation, and a pause guard for temporary loss of headset input. *The Lost Legacy* can briefly reuse a recent stereo cinema pair when OpenXR returns a renderable frame with no layers.
- The unified launcher includes both campaigns in one configuration. The matching 1.3 base contains the full-body and Frame Generation recovery work described in the community notes.
- Native duel controls remain in use. Experimental free-arm climbing and shadow comparisons were separate tests. Shadow flicker remains unresolved.

The user confirmed the tall-grass concealment, its standing behavior and Chloe’s left-handed pistol alignment in headset. The driving input and indicator have runtime log evidence. The public package’s gesture timing, road handling, rope descent and the newest indicator placement still need scene-by-scene headset testing. The repository provides source and integration instructions. [Spanish control guides and build notes](https://github.com/Shaak4/KHARVOX-THIEF/tree/community-vr-1.3/community-vr-1.3)

## Files and testing

- [Gesture guide in Spanish](docs/Uncharted-VR-1.3-Guia-de-gestos.png)
- [Corrections and extras in Spanish](docs/Uncharted-VR-1.3-Correcciones-y-Extras.png)
- [Source and build notes](BUILD.md)
- [Independent stick-layout patch](patches/keep-standard-left-handed-sticks.patch)
- [Unified launcher source patch](patches/lost-legacy-launcher-1.3.patch)

The local final launcher passed package, profile and game-version verification. The game and headset were not launched during that verification. Headset behavior varies by scene and runtime.

## License and distribution

The original copyright notice and MIT license are reproduced in [LICENSE](LICENSE). The source snapshot contains the community OpenXR-layer changes and their gesture recognizers. The full local launcher bundles separately licensed runtimes and assets. This source package does not include that launcher, the game, save data, NVIDIA runtimes or third-party assets. Dependencies obtained separately retain their own licenses.
