# Add an opt-in left-handed layout with standard thumbsticks

Thanks to Cactus and the KHARVOX THIEF contributors for creating the mod and inviting community testing.

This draft adds **Keep standard sticks** as a separate Full VR layout. The weapon and holster move to the left while movement stays on the physical left stick and turning stays on the right. Existing saved layouts retain their behavior. The launcher describes the binding and hides diagrams designed for the other layouts.

The source is based on upstream 1.4 and retains its attic toy gun reload correction. The diff passed whitespace checks. The local Circle dependency lacks the controller fields required by the current upstream test suite, so the full mapper test requires the matching dependency tree. Headset and in-game prompt verification are pending.

The broader movement and Pimax experiments are available separately in the community source branch.
