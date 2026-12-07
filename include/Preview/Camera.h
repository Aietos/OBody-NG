#pragma once

// The preview's own camera. It's laid out and tagged like the game's free camera, in order for mods who hook to TFC to
// not conflict with OBody's live preview.
namespace Preview::Camera {
    // Switches the player's camera to our camera
    void Enter(RE::PlayerCamera* a_camera);

    // Switches back to a_state, unless something else switched the camera since
    bool Leave(RE::PlayerCamera* a_camera, RE::TESCameraState* a_state);

    bool IsOn(const RE::PlayerCamera* a_camera);

    // The pitch looks down when positive, the yaw is a heading
    void Place(const RE::NiPoint3& a_position, float a_pitch, float a_yaw);
}  // namespace Preview::Camera
