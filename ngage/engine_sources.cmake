# engine_sources.cmake - engine files (src/liberty) that compile for the N-Gage
# in fixed point. Included by the top-level CMakeLists.txt (target gta3_engine).
#
# Generated from a full fixed-point compile of src/liberty, then edited:
# extend this list as each part of the float conversion lands. Platform and
# graphics-API specific files (skel/*, OpenAL/Miles audio, CdStreamDC/Posix,
# PS2 frontend/alpha test, D3D/GL pipelines, post effects) are left out on
# purpose: the N-Gage port replaces them. Partly converted files are left out
# until they compile (PedDebug, Pickups, WeaponEffects: renderer/HUD calls).

set(GTA3_ENGINE_SOURCES
  # animation
  src/liberty/animation/AnimBlendAssocGroup.cpp
  src/liberty/animation/AnimBlendClumpData.cpp
  src/liberty/animation/AnimBlendSequence.cpp
  src/liberty/animation/Bones.cpp
  # audio
  src/liberty/audio/AudioCollision.cpp
  src/liberty/audio/AudioScriptObject.cpp
  src/liberty/audio/DMAudio.cpp
  src/liberty/audio/sampman_null.cpp
  # buildings
  src/liberty/buildings/Building.cpp
  src/liberty/buildings/Treadable.cpp
  # collision
  src/liberty/collision/ColBox.cpp
  src/liberty/collision/ColLine.cpp
  src/liberty/collision/ColModel.cpp
  src/liberty/collision/ColPoint.cpp
  src/liberty/collision/ColSphere.cpp
  src/liberty/collision/ColTriangle.cpp
  src/liberty/collision/Collision.cpp
  src/liberty/collision/TempColModels.cpp
  src/liberty/collision/VuCollision.cpp
  # control
  src/liberty/control/NameGrid.cpp
  src/liberty/control/OnscreenTimer.cpp
  src/liberty/control/PowerPoints.cpp
  src/liberty/control/Replay.cpp
  src/liberty/control/ScriptDebug.cpp
  # core
  src/liberty/core/Accident.cpp
  src/liberty/core/CdStream.cpp
  src/liberty/core/Clock.cpp
  src/liberty/core/Debug.cpp
  src/liberty/core/Directory.cpp
  src/liberty/core/FileMgr.cpp
  src/liberty/core/IniFile.cpp
  src/liberty/core/Lists.cpp
  src/liberty/core/MenuScreens.cpp
  src/liberty/core/Pools.cpp
  src/liberty/core/Profile.cpp
  src/liberty/core/References.cpp
  src/liberty/core/Stats.cpp
  src/liberty/core/SurfaceTable.cpp
  src/liberty/core/TimeStep.cpp
  src/liberty/core/User.cpp
  src/liberty/core/World.cpp
  src/liberty/core/obrstr.cpp
  # entities
  src/liberty/entities/Dummy.cpp
  src/liberty/entities/Physical.cpp
  # modelinfo
  src/liberty/modelinfo/BaseModelInfo.cpp
  src/liberty/modelinfo/MloModelInfo.cpp
  src/liberty/modelinfo/ModelIndices.cpp
  src/liberty/modelinfo/ModelInfo.cpp
  src/liberty/modelinfo/TimeModelInfo.cpp
  # objects
  src/liberty/objects/CutsceneHead.cpp
  src/liberty/objects/CutsceneObject.cpp
  src/liberty/objects/DummyObject.cpp
  src/liberty/objects/Object.cpp
  src/liberty/objects/ObjectData.cpp
  src/liberty/objects/ParticleObject.cpp
  src/liberty/objects/Projectile.cpp
  # peds
  src/liberty/peds/CivilianPed.cpp
  src/liberty/peds/CopPed.cpp
  src/liberty/peds/EmergencyPed.cpp
  src/liberty/peds/Gangs.cpp
  src/liberty/peds/Ped.cpp
  src/liberty/peds/PedAI.cpp
  src/liberty/peds/PedChat.cpp
  src/liberty/peds/PedFight.cpp
  src/liberty/peds/PedIK.cpp
  src/liberty/peds/PedPlacement.cpp
  src/liberty/peds/PedRoutes.cpp
  src/liberty/peds/PedType.cpp
  src/liberty/peds/PlayerPed.cpp
  src/liberty/peds/Population.cpp
  # renderer
  src/liberty/renderer/Console.cpp
  src/liberty/renderer/Glass.cpp
  src/liberty/renderer/Instance.cpp
  src/liberty/renderer/RenderBuffer.cpp
  src/liberty/renderer/TexList.cpp
  # rw
  src/liberty/rw/ClumpRead.cpp
  src/liberty/rw/MemoryHeap.cpp
  src/liberty/rw/MemoryMgr.cpp
  src/liberty/rw/NodeName.cpp
  src/liberty/rw/RwHelper.cpp
  src/liberty/rw/RwMatFX.cpp
  src/liberty/rw/TexturePools.cpp
  src/liberty/rw/TxdStore.cpp
  # save
  src/liberty/save/Date.cpp
  src/liberty/save/MemoryCard.cpp
  # text
  src/liberty/text/Pager.cpp
  src/liberty/text/Text.cpp
  # vehicles
  src/liberty/vehicles/Automobile.cpp
  src/liberty/vehicles/Boat.cpp
  src/liberty/vehicles/HandlingMgr.cpp
  src/liberty/vehicles/Transmission.cpp
  src/liberty/vehicles/Vehicle.cpp
  # weapons
  src/liberty/weapons/BulletInfo.cpp
  src/liberty/weapons/Explosion.cpp
  src/liberty/weapons/ProjectileInfo.cpp
  src/liberty/weapons/ShotInfo.cpp
  src/liberty/weapons/Weapon.cpp
  src/liberty/weapons/WeaponInfo.cpp
)
