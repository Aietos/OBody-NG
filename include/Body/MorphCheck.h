#pragma once

// Racemenu's ApplyBodyMorphs morphs the actor's meshes in place, which fails silently on some setups (a
// Racemenu/SSE Engine Fixes bug). Nothing changes until the armor is attached again, which always morphs.
// The body changes made in OBody's menu are checked a few frames later, and the actor's 3D model is updated when
// Racemenu didn't morph them. Distribution and ORefit aren't checked,
// since an update there would stutter traversing the open world.
namespace Body::MorphCheck {
    // Call right before the ApplyBodyMorphs that shows the change
    void Watch(RE::Actor* a_actor, std::string_view a_change);

    // The change that was being tracked didn't happen after all
    void Forget(RE::Actor* a_actor);

    // Once a frame
    void Update();
}  // namespace Body::MorphCheck
