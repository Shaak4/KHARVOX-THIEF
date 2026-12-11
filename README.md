![KHARVOX THIEF](assets/branding/kharvox-thief-banner.png)

# KHARVOX THIEF

An OpenXR VR mod for **UNCHARTED: Legacy of Thieves Collection** on Windows. Play **A Thief’s End** and **The Lost Legacy** with stereoscopic rendering, headset tracking and motion controllers, or use **3D Cinema Game** to play on a virtual 3D screen.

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

## Features

- Fully playable first-person VR mode
- Manual reloads
- Physical melee interactions
- Stereoscopic cutscenes
- Room-scale VR with six degrees of freedom (6DoF)
- Left Hand Mode

## Requirements

You need a legally obtained copy of **UNCHARTED: Legacy of Thieves Collection**. The mod had been developed for the Steam version. Compatibility with the Epic Games Store version and other versions is unknown.

[Installation](#installation) · [Controller bindings](#controller-bindings) · [Building from source](#building-from-source)

## Installation

1. Install the PC game and connect your headset.
2. Extract the release ZIP to a writable folder, open `KHARVOX-THIEF`, and run `ThiefLauncher.exe`.
3. Pick your VR game options and hit the **Start** button within the launcher.

**Do not start the game in Steam first!** The launcher will load it for you.

**3D Cinema Game** requires either a gamepad, such as an Xbox or PlayStation controller, or a Steam Frame Controller.

## Controller bindings

With the default layout, move with the **left stick** and turn with the **right stick**. Pull the weapon-hand trigger to fire. Squeeze the grip at your weapon-side shoulder to draw or holster. With **Manual reload** enabled, take ammo from the opposite shoulder and bring it to the weapon.

The attic toy pistol in *A Thief’s End* uses the game’s own reload. Release the trigger, then squeeze and release the grip on your weapon hand away from your shoulder.

| Left controller | Right controller |
| --- | --- |
| ![Default left controller bindings](assets/controller-panels/left-controller.png) | ![Default right controller bindings](assets/controller-panels/right-controller.png) |

Both **Left Hand Mode** layouts put the weapon and holster on the left. Move with the right stick and turn with the left. **Full Button Swap** also swaps the face buttons. **Stick swap only** keeps the face buttons in place. Vehicles, mounted guns and lockpicking keep their usual controls. Open **Help** in the launcher for diagrams matching your selected layout.

## Launcher settings

| Launcher tab | Settings |
| --- | --- |
| **Rendering** | Choose first-person **Full VR** or play on a virtual screen in **3D Cinema Game**. **Stereoscopic Cinema** adds depth to rendered cutscenes in Full VR. Raise **Render target scale** for a sharper image or lower it for better performance. **DLSS Frame Generation (2×)** generates an extra frame between rendered frames. **Disable Cracktro** skips the startup intro. |
| **Movement** | Choose crouch behavior, movement direction, and snap or smooth turning. Select your **Left Hand Mode** layout here. Increase **Stick deadzone** if you move or turn with the sticks at rest. Adjust **Index grip pressure** to set how firmly you must squeeze an Index controller to activate its grip. |
| **VR Options** | **Body Visibility** in Full VR defaults to **Body IK**, which shows your tracked arms and hands. Choose **Hands Only** to hide sleeves and accessories and see just your hands. **Virtual gunstock** steadies a two-handed long gun near your shoulder. **Fast weapon switch** speeds up stick-based weapon changes in *A Thief’s End*. **Original Gun Accuracy** uses the game’s weapon spread. Enable **Manual reload** for physical reloading. **Gun Laser** defaults to on and shows the laser with a two-handed grip in Full VR. In 3D Cinema Game the laser is always enabled. Toggle **Game HUD** to show or hide in-game indicators. |
| **Cheats** | **God Mode** protects against damage. **Infinite Ammo** preserves reserve ammo. **No Reload** lets you keep firing. **Stealth Mode** makes enemies less likely to see you. They can still hear you. |

For troubleshooting, turn on **Enable Logging** under **Rendering**, reproduce the issue, then select **Help → Open logs**.

## Building from source

The native mod uses CMake 3.24 or newer, a Windows x64 C++20 toolchain and the Windows SDK. The CMake project expects these dependencies in the local source tree before configuration.

| Local directory | Upstream source |
| --- | --- |
| `third_party/openxr` | [Khronos OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK) |
| `third_party/safetyhook` | [SafetyHook](https://github.com/cursey/safetyhook) with [Zydis](https://github.com/zyantific/zydis) |
| `third_party/ngx` | [NVIDIA DLSS SDK](https://github.com/NVIDIA/DLSS) |
| `third_party/renderdoc` | [RenderDoc application header](https://github.com/baldurk/renderdoc/blob/v1.x/renderdoc/api/app/renderdoc_app.h) |
| `third_party/circle` | Selected components from [KHARVOX CIRCLE](https://github.com/CactusVRStudios/KHARVOX-CIRCLE) arranged under the paths in `CMakeLists.txt` |

The public tree contains the mod and launcher source. Building the packaged launcher also requires the local runtime payload and assets. Use a release package to play.

## Support

[![Support Cactus VR Studios on Ko-fi](assets/branding/ko-fi-support.png)](https://ko-fi.com/cactusvrstudios)

## Community VR 1.3 changes

[Community add-on sources, illustrated Spanish guides, and integration notes](community-vr-1.3/README.md).
