// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

/**
    A C++ API for other SKSE plugins to work with OSkin. Copy this header into your project as it is.

    This header is under the MIT License, found at the end of this file, so any mod can include it whatever its own
    license. The rest of OSkin is under GPL-3.

    It uses CommonLibSSE's `RE::Actor`, so include CommonLibSSE first.

    After SKSE sends your plugin `kPostPostLoad`, send OSkin a `RequestInterface` message:
    ```
        OSkin::API::RequestInterface request{};
        request.version = OSkin::API::InterfaceVersion::Latest;
        request.oskinInterface = &yourOSkinInterface;
        SKSE::GetMessagingInterface()->Dispatch(OSkin::API::RequestInterface::type, &request, sizeof(request),
                                                "OSkin");
    ```
    When OSkin is installed and supports that version, it writes its interface through `oskinInterface` before
    `Dispatch` returns. Otherwise the pointer stays as it was. The interface is valid until the game exits.

    Skins are called by their name. A skin is either a pack (a folder in `Data\Textures\OSkin`) or a mix of packs made
    in OSkin's menu.

    Only add methods at the end of `IInterface`, and raise `InterfaceVersion` when you do, so plugins built with an
    older copy of this header keep working.
*/
namespace OSkin::API {
    // v1 has OpenMenu and GetPreviewCopyTarget. v2 adds all the methods after them
    enum class InterfaceVersion : std::uint32_t { Invalid = 0, v1 = 1, v2 = 2, Latest = v2 };

    // How your menu was showing the NPC when you open OSkin's menu on them, so OSkin's preview can show them the same
    // way. Leave size as it is, it lets OSkin add fields at the end later
    struct MenuState {
        std::uint32_t size{sizeof(MenuState)};
        // Your preview brought a copy of the NPC to the player
        bool broughtToPlayer{false};
        // Your preview showed the NPC wearing their clothes
        bool clothed{true};
        // Your preview had a light on the NPC
        bool lit{false};
        // The mouse cursor position in the game window, in pixels. Negative if you don't know it
        float cursorX{-1.0f};
        float cursorY{-1.0f};
    };

    // Added in v2. The parts of a skin, like in OSkin's config
    enum class Part : std::uint32_t {
        Diffuse = 0,
        Normal = 1,
        Subsurface = 2,
        Specular = 3,
        Head = 4,
        HeadNormal = 5,
        Teeth = 6,
        Ears = 7,
        FemaleGenitals = 8,
        MaleGenitals = 9
    };

    // Added in v2. OSkin calls Visit once for each name. The name is only valid during that call, so copy it if you
    // need to keep it
    class INameVisitor {
    public:
        virtual void Visit(const char* a_name) = 0;
    };

    class IInterface {
    public:
        // The version of the interface you got. It can be newer than the one you asked for
        virtual InterfaceVersion GetVersion() = 0;

        // Opens OSkin's menu on the actor, the same way it opens on the NPC in the crosshair. a_state is how your menu
        // was showing them, or null. If it returns true, close your menu in the same frame. It returns false if the
        // menu can't open, for example when SKSE Menu Framework isn't installed, or for an actor OSkin doesn't skin.
        // Call it from the main thread, for example from an SKSE Menu Framework window
        virtual bool OpenMenu(RE::Actor* a_actor, const MenuState* a_state) = 0;

        // If the actor is the copy that OSkin's menu spawned to preview an NPC, returns that NPC, otherwise null. A mod
        // that changes actors as they load can use it to give the copy what the NPC has. Safe from any thread
        virtual RE::Actor* GetPreviewCopyTarget(RE::Actor* a_actor) = 0;

        // The methods below were added in v2, so request v2 or later to use them. You can call them from any thread.
        // When you change an actor's skin, OSkin remembers it right away and keeps it in the save. Called from the main
        // thread, the textures change right away. From other threads, they change a moment later on the main thread

        // Gives Visit the actor's skin, picked in the menu or given by the rules. The name is empty if the actor has
        // the game's skin, if OSkin doesn't skin them, or if the rules only gave them some parts (see GetPartPack)
        virtual void GetSkin(RE::Actor* a_actor, INameVisitor& a_visitor) = 0;

        // True if the actor's skin was picked by hand, in the menu or with SetSkin. A picked skin stays until
        // FollowRules or Reroll is called, even when the game's skin was picked
        virtual bool IsSkinPickedByHand(RE::Actor* a_actor) = 0;

        // Gives Visit the pack that this part of the actor's skin comes from. The name is empty if the part keeps the
        // game's texture. If the pack has no file for this part, the game's texture stays too
        virtual void GetPartPack(RE::Actor* a_actor, Part a_part, INameVisitor& a_visitor) = 0;

        // Gives the actor a skin, the same as picking it in the menu. An empty or null name gives them the game's skin.
        // Returns false if no pack or mix has that name, or if OSkin doesn't skin this actor. It doesn't check that the
        // skin fits the actor's sex and body, GetSkinsFor gives the ones that do
        virtual bool SetSkin(RE::Actor* a_actor, const char* a_skin) = 0;

        // Removes the skin picked by hand, so the actor gets their skin from the rules again. It's the same skin they
        // had before the pick
        virtual void FollowRules(RE::Actor* a_actor) = 0;

        // Removes the skin picked by hand and gives the actor new random picks from the rules, like the re-roll in the
        // menu
        virtual void Reroll(RE::Actor* a_actor) = 0;

        // Puts OSkin's textures back on the actor. Use it if your mod changed their textures
        virtual void ReapplySkin(RE::Actor* a_actor) = 0;

        // False for actors OSkin never gives skins to, like children, creatures and the preview copies of OSkin's and
        // OBody's menus
        virtual bool IsSkinnable(RE::Actor* a_actor) = 0;

        // Gives Visit the names of all packs and mixes, including packs that only have parts like teeth, ears or
        // genitals
        virtual void GetSkinNames(INameVisitor& a_visitor) = 0;

        // Gives Visit the skins the menu offers this actor, the ones that fit their sex and body, in the menu's order.
        // Gives nothing if OSkin doesn't skin them
        virtual void GetSkinsFor(RE::Actor* a_actor, INameVisitor& a_visitor) = 0;

        // Gives Visit the names of all packs
        virtual void GetPackNames(INameVisitor& a_visitor) = 0;
    };

    struct RequestInterface {
        static constexpr std::uint32_t type = 0x05C1A001;

        InterfaceVersion version;
        // OSkin sets it to its interface
        IInterface** oskinInterface;
    };
}  // namespace OSkin::API

/*
MIT License

Copyright (c) 2026 Aietos and OSkin contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
