#include "Preview/Camera.h"

namespace {
    // Same layout as FreeCameraState, since game code may read it as one
    struct State {
        const void* const* vtable;
        std::uint32_t refCount;
        std::uint32_t pad0C;
        RE::TESCamera* camera;
        RE::CameraState id;
        std::uint32_t pad1C;
        const void* const* inputVtable;
        bool inputEnabled;
        std::uint8_t pad29[7];
        RE::NiPoint3 translation;
        RE::BSTPoint2<float> rotation;
        RE::BSTPoint2<float> zUpDown;
        std::int16_t verticalDirection;
        bool useRunSpeed;
        bool lockToZPlane;
    };
    static_assert(sizeof(State) == sizeof(RE::FreeCameraState));
    static_assert(offsetof(State, translation) == offsetof(RE::FreeCameraState, translation));
    static_assert(offsetof(State, rotation) == offsetof(RE::FreeCameraState, rotation));

    void* Nothing() { return nullptr; }

    RE::NiMatrix3 GetMatrix(const State* a_this) {
        RE::NiMatrix3 rotation;
        rotation.EulerAnglesToAxesZXY(a_this->rotation.x, 0.0F, a_this->rotation.y);
        return rotation;
    }

    void GetRotation(const State* a_this, RE::NiQuaternion& a_rotation) {
        a_rotation = RE::NiQuaternion{GetMatrix(a_this)};
    }

    // The game leaves it to each camera state to place the camera node in its update
    void Update(const State* a_this, RE::BSTSmartPointer<RE::TESCameraState>&) {
        auto* const root{a_this->camera ? a_this->camera->cameraRoot.get() : nullptr};

        if (!root) return;

        RE::NiTransform transform;
        transform.rotate = GetMatrix(a_this);
        transform.translate = a_this->translation;
        root->local = root->parent ? root->parent->world.Invert() * transform : transform;

        RE::NiUpdateData updateData;
        root->Update(updateData);
    }

    void GetTranslation(const State* a_this, RE::NiPoint3& a_translation) { a_translation = a_this->translation; }

    template <class F>
    const void* Entry(F a_function) {
        return reinterpret_cast<const void*>(a_function);
    }

    // TESCameraState's vtable on SE and AE, where Update, GetRotation and GetTranslation are slots 3 to 5
    const std::array<const void*, 9> g_vtable{Entry(&Nothing), Entry(&Nothing),     Entry(&Nothing),
                                              Entry(&Update),  Entry(&GetRotation), Entry(&GetTranslation),
                                              Entry(&Nothing), Entry(&Nothing),     Entry(&Nothing)};

    // Every input handler function returns null, so CanProcess refuses all input
    const std::array<const void*, 8> g_inputVtable{Entry(&Nothing), Entry(&Nothing), Entry(&Nothing), Entry(&Nothing),
                                                   Entry(&Nothing), Entry(&Nothing), Entry(&Nothing), Entry(&Nothing)};

    State g_state{};

    RE::TESCameraState* AsCameraState() {
        return reinterpret_cast<RE::TESCameraState*>(&g_state);  // NOLINT(*-reinterpret-cast)
    }
}  // namespace

void Preview::Camera::Enter(RE::PlayerCamera* a_camera) {
    g_state.vtable = g_vtable.data();
    g_state.inputVtable = g_inputVtable.data();

    // Holding one reference keeps the game from ever freeing it
    if (g_state.refCount == 0) {
        g_state.refCount = 1;
    }

    g_state.camera = a_camera;
    g_state.id = RE::CameraState::kFree;

    // Where the camera looks along its second axis
    if (const auto* const root{a_camera->cameraRoot.get()}) {
        const auto& rotate{root->world.rotate};
        g_state.translation = root->world.translate;
        g_state.rotation.x = -std::asin(std::clamp(rotate.entry[2][1], -1.0F, 1.0F));
        g_state.rotation.y = std::atan2(rotate.entry[0][1], rotate.entry[1][1]);
    }

    a_camera->SetState(AsCameraState());
}

bool Preview::Camera::Leave(RE::PlayerCamera* a_camera, RE::TESCameraState* a_state) {
    if (!a_state || !IsOn(a_camera)) return false;

    a_camera->SetState(a_state);

    return true;
}

bool Preview::Camera::IsOn(const RE::PlayerCamera* a_camera) {
    return a_camera && a_camera->currentState.get() == AsCameraState();
}

void Preview::Camera::Place(const RE::NiPoint3& a_position, const float a_pitch, const float a_yaw) {
    g_state.translation = a_position;
    g_state.rotation.x = a_pitch;
    g_state.rotation.y = a_yaw;
}
