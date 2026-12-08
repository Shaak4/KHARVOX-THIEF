# Build and integration notes

Build the add-on layer as a Windows x64 DLL with MSVC, the Windows SDK, Khronos OpenXR headers, and SafetyHook with its Zydis dependency. Obtain the dependencies from their respective upstream projects. The base mod’s build instructions document those dependencies. [KHARVOX THIEF upstream build instructions](https://github.com/CactusVRStudios/KHARVOX-THIEF#building-from-source)

Compile `src/layer.cpp` into `PimaxCinemaXR.dll` with C++20 or newer. The final configuration defines `THIEF_INTEGRATED_CINEMA_EDGE`, `THIEF_MANUAL_CLIMB_NATIVE_ANIMATION`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `XR_USE_PLATFORM_WIN32`, `XR_USE_GRAPHICS_API_D3D12`, and `XR_NO_PROTOTYPES`. Match the SafetyHook library and CRT linkage. When using the amalgamated static SafetyHook build, define `ZYDIS_STATIC_BUILD` and `ZYCORE_STATIC_BUILD`. Leave `THIEF_MANUAL_CLIMB_FREE_ARMS` and `THIEF_SHADOW_DIAGNOSTICS` undefined for the final configuration.

The bridge is specific to the tested KHARVOX THIEF 1.3 Windows proxy. It checks instruction signatures before installing hooks. The launcher enables the OpenXR layer and passes `THIEF_EXPERIMENTAL_HAND_CLIMB=1` when gestures are selected in Full VR for either campaign. Earlier or newer releases may require a source port.

The [launcher patch](patches/lost-legacy-launcher-1.3.patch) applies from the root of the KHARVOX THIEF 1.3 source tree used for the port. The reference source archive has SHA-256 `b7d316bf580085ac16952f3960ed56985bd3bba1026fb28d9c178a6140b4e726`.

```sh
git apply --check --ignore-space-change lost-legacy-launcher-1.3.patch
git apply --ignore-space-change lost-legacy-launcher-1.3.patch
```

Compile the C# launcher with `/define:THIEF_COLLECTION_EDITION,THIEF_SIDE_HOLSTER_EDITION,THIEF_ARMED_LEDGE_EDITION` for the unified build. It exposes two campaign buttons, the cross-body weapon gestures and the experimental armed ledge mode. Gesture climbing and ledge shooting are enabled by the existing Full VR gesture checkbox. The ledge reload exception also works in Full VR with gesture climbing disabled.

Use the rebuilt layer with the matching base proxy and manifest. When repackaging the launcher locally, replace the `pimax-cinema/PimaxCinemaXR.dll` payload entry and update its recorded size and SHA-256. The public tree contains the source changes. The matching runtime payload is obtained separately.

For the left-handed pistol in The Lost Legacy, keep the calibrated dominant palm and the complete 48-byte weapon transform when accepting native support. The transform contains separate 16-byte scale, rotation and translation fields. Preserve the dominant fingers and keep the newly captured support fingers. Restore the owned pistol's left-hand attachment from the simulation update while the weapon is drawn or aiming. The entry points and stack layout used by this layer are specific to the tested 1.3 proxy. A 1.4 port needs to implement the same behavior in its own grip and weapon update paths.

For upstream integration, start with the gesture recognizers in the headers. Connect them to upstream’s native input and camera functions on the target branch. The separate stick-layout patch changes the mapper, launcher labels and regression assertions without depending on the OpenXR layer. The base commit used to prepare that patch is in `patches/tested-base.txt`. Before proposing it, rebase or apply it to the current upstream branch and run the upstream input checks.
