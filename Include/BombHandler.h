#pragma once

namespace BombHandler {

    extern bool heartstoneHit;
    extern RE::Actor* chainExplosionCause;

    void DestroyBomb(RE::TESObjectREFRPtr a_objectRef);

    // a_objectRef: the object exploding
    // a_cause: the actor who caused the object to explode
    int Explode(RE::TESObjectREFRPtr a_objectRef, RE::Actor* a_cause);

}