// The one list of mesh assets. FROZEN: change it only through the lead.
// C++ includes this file; Tools/blender/make_kit.py reads the same rows as text. One row per line.
//
// GLOAM_MESH(Name, SizeX, SizeY, SizeZ, Pivot, StandIn, Material, Collision)
//   Size      centimetres, +X is forward
//   Pivot     Base = centre of the bottom face, Top = centre of the top face, Centre = middle
//   StandIn   engine shape used when the asset is missing: Box, Ball, Tube, Cone, or None (draw nothing)
//   Material  main material slot (EGloamMat); a mesh may add more slots named after other EGloamMat entries
//   Collision Solid = one UCX box, Frame = UCX posts that leave the opening clear, Off = none
// Asset path: /Game/Meshes/<Name>.<Name>

// Rooms
GLOAM_MESH(SM_FloorSlate, 400, 400, 20, Top, Box, Slate, Solid)
GLOAM_MESH(SM_FloorSilt, 400, 400, 20, Top, Box, Silt, Solid)
GLOAM_MESH(SM_FloorGrate, 400, 400, 20, Top, Box, Brass, Solid)
GLOAM_MESH(SM_WallSlate, 40, 400, 320, Base, Box, Slate, Solid)
GLOAM_MESH(SM_WallPipes, 40, 400, 320, Base, Box, Slate, Solid)
GLOAM_MESH(SM_WallLow, 40, 400, 60, Base, Box, Slate, Solid)
GLOAM_MESH(SM_WallArch, 40, 400, 320, Base, None, Slate, Frame)
GLOAM_MESH(SM_CornerPost, 56, 56, 330, Base, Box, Slate, Solid)
GLOAM_MESH(SM_CornerLow, 56, 56, 70, Base, Box, Slate, Solid)
GLOAM_MESH(SM_Pillar, 90, 90, 320, Base, Tube, Slate, Solid)
GLOAM_MESH(SM_ArenaGate, 40, 400, 300, Base, Box, Brass, Solid)
// Props
GLOAM_MESH(SM_LanternStand, 50, 50, 220, Base, Tube, Brass, Solid)
GLOAM_MESH(SM_GrowthCluster, 120, 120, 90, Base, Ball, Teal, Off)
GLOAM_MESH(SM_GrowthTall, 90, 90, 220, Base, Cone, Teal, Solid)
GLOAM_MESH(SM_SiltMound, 180, 180, 40, Base, Ball, Silt, Off)
GLOAM_MESH(SM_BookPile, 80, 70, 50, Base, Box, Cloth, Off)
GLOAM_MESH(SM_BrokenDial, 160, 160, 60, Base, Tube, Brass, Solid)
GLOAM_MESH(SM_Telescope, 240, 120, 200, Base, Box, Brass, Solid)
GLOAM_MESH(SM_SpecimenCrate, 90, 90, 90, Base, Box, Cloth, Solid)
// Interactive
GLOAM_MESH(SM_ArrivalPlate, 360, 360, 12, Base, Tube, Brass, Off)
GLOAM_MESH(SM_DescentHatch, 360, 360, 60, Base, Tube, Brass, Off)
GLOAM_MESH(SM_SeaChest, 80, 120, 55, Base, Box, Brass, Solid)
GLOAM_MESH(SM_SeaChestLid, 80, 120, 28, Base, Box, Brass, Off)
GLOAM_MESH(SM_SealedCabinet, 90, 140, 230, Base, Box, Slate, Solid)
GLOAM_MESH(SM_UnwoundClock, 100, 160, 300, Base, Box, Brass, Solid)
GLOAM_MESH(SM_VigilLamp, 90, 90, 200, Base, Tube, Brass, Solid)
GLOAM_MESH(SM_TinkersBench, 110, 220, 120, Base, Box, Cloth, Solid)
GLOAM_MESH(SM_MurkyFont, 160, 160, 110, Base, Tube, Slate, Solid)
GLOAM_MESH(SM_LootSatchel, 40, 40, 30, Base, Box, Cloth, Off)
GLOAM_MESH(SM_LootFilings, 30, 30, 16, Base, Cone, Brass, Off)
GLOAM_MESH(SM_LootTonic, 18, 18, 36, Base, Tube, Amber, Off)
GLOAM_MESH(SM_WarmMote, 24, 24, 24, Centre, Ball, Amber, Off)
// Effect shapes
GLOAM_MESH(SM_FxShell, 100, 100, 100, Centre, Ball, Glow, Off)
GLOAM_MESH(SM_FxRing, 100, 100, 4, Centre, Tube, Glow, Off)
GLOAM_MESH(SM_FxDisc, 100, 100, 2, Centre, Tube, Veil, Off)
GLOAM_MESH(SM_FxPatchA, 100, 100, 7, Centre, Tube, Silt, Off)
GLOAM_MESH(SM_FxPatchB, 100, 100, 7, Centre, Tube, Silt, Off)
GLOAM_MESH(SM_FxPatchC, 100, 100, 7, Centre, Tube, Silt, Off)
GLOAM_MESH(SM_FxBeam, 100, 100, 100, Centre, Box, Glow, Off)
GLOAM_MESH(SM_FxShard, 20, 6, 6, Centre, Box, Glow, Off)
GLOAM_MESH(SM_FxDart, 46, 18, 18, Centre, Ball, Glow, Off)
GLOAM_MESH(SM_FxLodestar, 120, 120, 120, Centre, Ball, Brass, Off)
GLOAM_MESH(SM_FxOrreryBall, 44, 44, 44, Centre, Ball, Brass, Off)
// Wizard
GLOAM_MESH(SM_WizTorso, 44, 56, 62, Base, Box, Cloth, Off)
GLOAM_MESH(SM_WizSkirt, 60, 64, 78, Top, Cone, Cloth, Off)
GLOAM_MESH(SM_WizHead, 30, 28, 34, Base, Ball, Shell, Off)
GLOAM_MESH(SM_WizHood, 42, 40, 46, Base, Cone, Cloth, Off)
GLOAM_MESH(SM_WizArm, 18, 18, 58, Top, Tube, Cloth, Off)
GLOAM_MESH(SM_WizLeg, 20, 20, 80, Top, Tube, Cloth, Off)
GLOAM_MESH(SM_WizLantern, 22, 22, 36, Top, Tube, Amber, Off)
GLOAM_MESH(SM_HeldLampstaff, 26, 26, 170, Centre, Tube, Brass, Off)
GLOAM_MESH(SM_HeldBrassRod, 12, 12, 90, Centre, Tube, Brass, Off)
GLOAM_MESH(SM_HeldTuningFork, 10, 24, 110, Centre, Box, Brass, Off)
GLOAM_MESH(SM_HeldLens, 8, 36, 52, Centre, Tube, Glass, Off)
GLOAM_MESH(SM_HeldTideGlobe, 30, 30, 30, Centre, Ball, Glass, Off)
GLOAM_MESH(SM_HeldLogbook, 10, 30, 38, Centre, Box, Cloth, Off)
// Siltling
GLOAM_MESH(SM_SiltlingBody, 76, 60, 34, Centre, Ball, Silt, Off)
GLOAM_MESH(SM_SiltlingLeg, 10, 10, 34, Top, Tube, Shell, Off)
GLOAM_MESH(SM_SiltlingJaw, 28, 32, 16, Centre, Box, Teal, Off)
// Brass Usher
GLOAM_MESH(SM_UsherBody, 50, 72, 82, Base, Box, Brass, Off)
GLOAM_MESH(SM_UsherHead, 34, 34, 44, Base, Tube, Brass, Off)
GLOAM_MESH(SM_UsherArm, 20, 20, 80, Top, Tube, Brass, Off)
GLOAM_MESH(SM_UsherLeg, 22, 22, 84, Top, Tube, Brass, Off)
GLOAM_MESH(SM_UsherMaul, 40, 34, 130, Centre, Box, Slate, Off)
// Wick Angler
GLOAM_MESH(SM_AnglerBody, 112, 70, 72, Centre, Ball, Shell, Off)
GLOAM_MESH(SM_AnglerFin, 50, 44, 6, Centre, Box, Teal, Off)
GLOAM_MESH(SM_AnglerTail, 70, 10, 52, Centre, Box, Shell, Off)
GLOAM_MESH(SM_AnglerLure, 64, 14, 44, Centre, Ball, Amber, Off)
// Chime Tender
GLOAM_MESH(SM_ChimeRobe, 64, 64, 124, Base, Cone, Cloth, Off)
GLOAM_MESH(SM_ChimeHead, 30, 30, 38, Base, Ball, Shell, Off)
GLOAM_MESH(SM_ChimeArm, 16, 16, 66, Top, Tube, Cloth, Off)
GLOAM_MESH(SM_ChimeBell, 46, 46, 58, Top, Cone, Brass, Off)
// Swellcap
GLOAM_MESH(SM_SwellcapStem, 50, 50, 52, Base, Tube, Shell, Off)
GLOAM_MESH(SM_SwellcapCap, 104, 104, 60, Base, Ball, Teal, Off)
GLOAM_MESH(SM_SwellcapFoot, 26, 18, 16, Top, Box, Shell, Off)
// Glass Heron
GLOAM_MESH(SM_HeronBody, 92, 50, 52, Centre, Ball, Brass, Off)
GLOAM_MESH(SM_HeronNeck, 16, 16, 82, Base, Tube, Brass, Off)
GLOAM_MESH(SM_HeronHead, 64, 24, 28, Centre, Cone, Glass, Off)
GLOAM_MESH(SM_HeronLeg, 10, 10, 104, Top, Tube, Brass, Off)
GLOAM_MESH(SM_HeronWing, 76, 10, 42, Centre, Box, Glass, Off)
// Old Meridian (boss)
GLOAM_MESH(SM_MeridianCore, 160, 160, 160, Centre, Ball, Brass, Off)
GLOAM_MESH(SM_MeridianRingOuter, 380, 380, 24, Centre, None, Brass, Off)
GLOAM_MESH(SM_MeridianRingInner, 280, 280, 20, Centre, None, Brass, Off)
GLOAM_MESH(SM_MeridianLeg, 56, 56, 210, Top, Tube, Brass, Off)
GLOAM_MESH(SM_MeridianEye, 64, 64, 64, Centre, Ball, Amber, Off)
// The Underbloom (boss)
GLOAM_MESH(SM_BloomRoot, 360, 360, 120, Base, Ball, Silt, Off)
GLOAM_MESH(SM_BloomStalk, 130, 130, 260, Base, Tube, Shell, Off)
GLOAM_MESH(SM_BloomCrown, 320, 320, 160, Base, Cone, Teal, Off)
GLOAM_MESH(SM_BloomHeart, 90, 90, 90, Centre, Ball, Amber, Off)
GLOAM_MESH(SM_BloomVine, 60, 60, 300, Base, Cone, Teal, Off)

// ================================================================ VERSION TWO: world and things (package 9 makes these)
// Biome sets. The code builds the names as SM_<Set>_<Part>. Drowned Halls keep the pieces above.
// Kelp
GLOAM_MESH(SM_Kelp_Floor, 400, 400, 20, Top, Box, Basalt, Solid)
GLOAM_MESH(SM_Kelp_FloorAlt, 400, 400, 20, Top, Box, Kelp, Solid)
GLOAM_MESH(SM_Kelp_FloorPath, 400, 400, 20, Top, Box, Basalt, Solid)
GLOAM_MESH(SM_Kelp_Wall, 40, 400, 320, Base, Box, Basalt, Solid)
GLOAM_MESH(SM_Kelp_WallAlt, 40, 400, 320, Base, Box, Kelp, Solid)
GLOAM_MESH(SM_Kelp_WallLow, 40, 400, 60, Base, Box, Basalt, Solid)
GLOAM_MESH(SM_Kelp_Pillar, 90, 90, 320, Base, Tube, Basalt, Solid)
GLOAM_MESH(SM_Kelp_Light, 60, 60, 220, Base, Tube, Kelp, Solid)
GLOAM_MESH(SM_Kelp_Big, 260, 200, 240, Base, Box, Kelp, Solid)
GLOAM_MESH(SM_Kelp_Tall, 110, 110, 280, Base, Cone, Kelp, Solid)
GLOAM_MESH(SM_Kelp_Low, 160, 160, 70, Base, Ball, Basalt, Solid)
GLOAM_MESH(SM_Kelp_Clutter, 120, 120, 30, Base, Ball, Kelp, Off)
GLOAM_MESH(SM_Kelp_Breakable, 80, 80, 90, Base, Tube, Kelp, Solid)
// Boiler
GLOAM_MESH(SM_Boiler_Floor, 400, 400, 20, Top, Box, Rust, Solid)
GLOAM_MESH(SM_Boiler_FloorAlt, 400, 400, 20, Top, Box, Steel, Solid)
GLOAM_MESH(SM_Boiler_FloorPath, 400, 400, 20, Top, Box, Rust, Solid)
GLOAM_MESH(SM_Boiler_Wall, 40, 400, 320, Base, Box, Rust, Solid)
GLOAM_MESH(SM_Boiler_WallAlt, 40, 400, 320, Base, Box, Steel, Solid)
GLOAM_MESH(SM_Boiler_WallLow, 40, 400, 60, Base, Box, Rust, Solid)
GLOAM_MESH(SM_Boiler_Pillar, 90, 90, 320, Base, Tube, Rust, Solid)
GLOAM_MESH(SM_Boiler_Light, 60, 60, 220, Base, Tube, Steel, Solid)
GLOAM_MESH(SM_Boiler_Big, 260, 200, 240, Base, Box, Steel, Solid)
GLOAM_MESH(SM_Boiler_Tall, 110, 110, 280, Base, Cone, Steel, Solid)
GLOAM_MESH(SM_Boiler_Low, 160, 160, 70, Base, Ball, Rust, Solid)
GLOAM_MESH(SM_Boiler_Clutter, 120, 120, 30, Base, Ball, Steel, Off)
GLOAM_MESH(SM_Boiler_Breakable, 80, 80, 90, Base, Tube, Steel, Solid)
// Reef
GLOAM_MESH(SM_Reef_Floor, 400, 400, 20, Top, Box, Coral, Solid)
GLOAM_MESH(SM_Reef_FloorAlt, 400, 400, 20, Top, Box, Bone, Solid)
GLOAM_MESH(SM_Reef_FloorPath, 400, 400, 20, Top, Box, Coral, Solid)
GLOAM_MESH(SM_Reef_Wall, 40, 400, 320, Base, Box, Coral, Solid)
GLOAM_MESH(SM_Reef_WallAlt, 40, 400, 320, Base, Box, Bone, Solid)
GLOAM_MESH(SM_Reef_WallLow, 40, 400, 60, Base, Box, Coral, Solid)
GLOAM_MESH(SM_Reef_Pillar, 90, 90, 320, Base, Tube, Coral, Solid)
GLOAM_MESH(SM_Reef_Light, 60, 60, 220, Base, Tube, Bone, Solid)
GLOAM_MESH(SM_Reef_Big, 260, 200, 240, Base, Box, Bone, Solid)
GLOAM_MESH(SM_Reef_Tall, 110, 110, 280, Base, Cone, Bone, Solid)
GLOAM_MESH(SM_Reef_Low, 160, 160, 70, Base, Ball, Coral, Solid)
GLOAM_MESH(SM_Reef_Clutter, 120, 120, 30, Base, Ball, Bone, Off)
GLOAM_MESH(SM_Reef_Breakable, 80, 80, 90, Base, Tube, Bone, Solid)
// Star
GLOAM_MESH(SM_Star_Floor, 400, 400, 20, Top, Box, Starstone, Solid)
GLOAM_MESH(SM_Star_FloorAlt, 400, 400, 20, Top, Box, Brass, Solid)
GLOAM_MESH(SM_Star_FloorPath, 400, 400, 20, Top, Box, Starstone, Solid)
GLOAM_MESH(SM_Star_Wall, 40, 400, 320, Base, Box, Starstone, Solid)
GLOAM_MESH(SM_Star_WallAlt, 40, 400, 320, Base, Box, Brass, Solid)
GLOAM_MESH(SM_Star_WallLow, 40, 400, 60, Base, Box, Starstone, Solid)
GLOAM_MESH(SM_Star_Pillar, 90, 90, 320, Base, Tube, Starstone, Solid)
GLOAM_MESH(SM_Star_Light, 60, 60, 220, Base, Tube, Brass, Solid)
GLOAM_MESH(SM_Star_Big, 260, 200, 240, Base, Box, Brass, Solid)
GLOAM_MESH(SM_Star_Tall, 110, 110, 280, Base, Cone, Brass, Solid)
GLOAM_MESH(SM_Star_Low, 160, 160, 70, Base, Ball, Starstone, Solid)
GLOAM_MESH(SM_Star_Clutter, 120, 120, 30, Base, Ball, Brass, Off)
GLOAM_MESH(SM_Star_Breakable, 80, 80, 90, Base, Tube, Brass, Solid)
// More for the Drowned Halls
GLOAM_MESH(SM_Halls_Statue, 120, 120, 300, Base, Tube, Slate, Solid)
GLOAM_MESH(SM_Halls_Bookcase, 60, 220, 260, Base, Box, Wood, Solid)
GLOAM_MESH(SM_Halls_Table, 200, 110, 90, Base, Box, Wood, Solid)
GLOAM_MESH(SM_Halls_Rubble, 200, 200, 60, Base, Ball, Slate, Off)
GLOAM_MESH(SM_Halls_Urn, 60, 60, 90, Base, Tube, Brass, Solid)
GLOAM_MESH(SM_Halls_FloorWorn, 400, 400, 20, Top, Box, Slate, Solid)
GLOAM_MESH(SM_Halls_FloorMosaic, 400, 400, 20, Top, Box, Slate, Solid)
// Interactive
GLOAM_MESH(SM_SpecimenLid, 90, 90, 14, Base, Box, Wood, Off)
GLOAM_MESH(SM_TraderBarge, 180, 320, 220, Base, Box, Wood, Solid)
GLOAM_MESH(SM_TraderFolk, 70, 80, 170, Base, Tube, Cloth, Off)
GLOAM_MESH(SM_BeastNest, 220, 220, 140, Base, Ball, Bone, Solid)
GLOAM_MESH(SM_WispLantern, 40, 40, 60, Centre, Ball, Amber, Off)
GLOAM_MESH(SM_VaultDoor, 50, 400, 320, Base, Box, Brass, Solid)
GLOAM_MESH(SM_Shrine, 130, 130, 210, Base, Tube, Slate, Solid)
// Hazards, flush with the floor
GLOAM_MESH(SM_HazardVent, 160, 160, 14, Base, Tube, Rust, Off)
GLOAM_MESH(SM_HazardSnare, 180, 180, 24, Base, Ball, Kelp, Off)
GLOAM_MESH(SM_HazardShards, 160, 160, 90, Base, Cone, Crystal, Off)
GLOAM_MESH(SM_HazardCoil, 110, 110, 150, Base, Tube, Brass, Solid)
GLOAM_MESH(SM_HazardRift, 200, 200, 8, Base, Tube, Glow, Off)
// Debris, thrown about when something breaks
GLOAM_MESH(SM_BitWood, 40, 10, 6, Centre, Box, Wood, Off)
GLOAM_MESH(SM_BitPot, 22, 18, 5, Centre, Box, Shell, Off)
GLOAM_MESH(SM_BitGlass, 20, 12, 3, Centre, Box, Glass, Off)
GLOAM_MESH(SM_BitStone, 24, 20, 16, Centre, Box, Slate, Off)
GLOAM_MESH(SM_BitMetal, 26, 14, 4, Centre, Box, Brass, Off)
// Small harmless animals
GLOAM_MESH(SM_CritterCrab, 26, 32, 12, Base, Ball, Shell, Off)
GLOAM_MESH(SM_CritterFish, 30, 8, 12, Centre, Ball, Steel, Off)
GLOAM_MESH(SM_CritterMoth, 18, 26, 4, Centre, Box, Amber, Off)
GLOAM_MESH(SM_CritterRat, 34, 12, 12, Base, Ball, Fur, Off)

// Rows for creatures (package 4) and for held weapons (package 8) are in their own files.
#include "GloamMeshListWorld3.inl"
#include "GloamMeshListWorld4.inl"
#include "GloamMeshListWorld5.inl"
#include "GloamMeshListVigils.inl"
#include "GloamMeshListFoes.inl"
#include "GloamMeshListHeroes.inl"
#include "GloamMeshListBosses.inl"
#include "GloamMeshListGatekeepers.inl"
#include "GloamMeshListDeepKeepers.inl"
#include "GloamMeshListSeaKeepers.inl"
#include "GloamMeshListPractice.inl"
#include "GloamMeshListSide.inl"
#include "GloamMeshListArt4b.inl"
#include "GloamMeshListHomeThings.inl"
#include "GloamMeshListArms6.inl"

#include "GloamMeshListVigilGear.inl"
#include "GloamMeshListReach.inl"
#include "GloamMeshListAurora.inl"

#include "GloamMeshListFamiliars.inl"
