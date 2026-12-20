#include "Body/MorphCheck.h"

#include "Body/Body.h"

#include <boost/unordered/concurrent_flat_map.hpp>

namespace {
    struct MorphedMesh {
        RE::NiPointer<RE::BSGeometry> geometry;
        RE::NiPointer<RE::NiSkinPartition> partition;
    };

    struct Watched {
        RE::ActorHandle actor;
        std::string change;
        std::vector<MorphedMesh> meshes;
        int framesLeft{0};
    };

    // Racemenu's in place update reaches the mesh by the next task phase
    constexpr int kFramesToWait{5};

    boost::concurrent_flat_map<RE::FormID, Watched> g_watched;
    bool g_loggedInPlace{false};

    // Racemenu keeps the unmorphed vertices of each mesh it morphed as SHAPEDATA, and gives the mesh a new skin
    // partition each time it morphs it in place
    std::vector<MorphedMesh> GetMorphedMeshes(RE::Actor* a_actor) {
        std::vector<MorphedMesh> meshes;
        auto* const root{a_actor->Get3D(false)};

        if (!root) return meshes;

        RE::BSVisit::TraverseScenegraphGeometries(root, [&](RE::BSGeometry* a_geometry) {
            const auto& data{a_geometry->GetGeometryRuntimeData()};

            if (a_geometry->GetExtraData("SHAPEDATA") && data.skinInstance && data.skinInstance->skinPartition) {
                meshes.push_back({RE::NiPointer<RE::BSGeometry>{a_geometry}, data.skinInstance->skinPartition});
            }

            return RE::BSVisit::BSVisitControl::kContinue;
        });

        return meshes;
    }
}  // namespace

void Body::MorphCheck::Watch(RE::Actor* a_actor, const std::string_view a_change) {
    if (!a_actor || !a_actor->Is3DLoaded()) return;

    auto meshes{GetMorphedMeshes(a_actor)};

    if (meshes.empty()) return;

    g_watched.insert_or_assign(a_actor->GetFormID(),
                               Watched{a_actor->GetHandle(), std::string{a_change}, std::move(meshes), kFramesToWait});
}

void Body::MorphCheck::Forget(RE::Actor* a_actor) {
    if (a_actor) {
        g_watched.erase(a_actor->GetFormID());
    }
}

void Body::MorphCheck::Update() {
    if (g_watched.empty()) return;

    std::vector<std::pair<RE::ActorHandle, std::string>> failed;

    g_watched.erase_if([&](auto& a_entry) {
        auto& watched{a_entry.second};

        if (--watched.framesLeft > 0) return false;

        bool attached{false};
        bool updated{false};

        for (const auto& mesh : watched.meshes) {
            // A mesh with no parent was replaced by re-equipping the armor, which always applies the morphs
            if (!mesh.geometry->parent) continue;

            attached = true;
            const auto& data{mesh.geometry->GetGeometryRuntimeData()};

            if (!data.skinInstance || data.skinInstance->skinPartition.get() != mesh.partition.get()) {
                updated = true;
                break;
            }
        }

        if (updated && !g_loggedInPlace) {
            g_loggedInPlace = true;
            logger::info("Morphs: Racemenu updates bodies in place, they're checked after changes made in the menu");
        } else if (!updated && attached) {
            failed.emplace_back(watched.actor, watched.change);
        }

        return true;
    });

    for (auto& [handle, change] : failed) {
        Body::QueueMorphTask([handle, change] {
            const auto actor{handle.get()};

            if (!actor || !actor->Is3DLoaded()) return;

            logger::info("Morphs: Racemenu didn't update the body of {} in place after {}, its 3D model is updated",
                         actor->GetName(), change);
            actor->Update3DModel();
        });
    }
}
