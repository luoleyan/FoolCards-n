# FoolCards-n Blender 5.3 3D 资产追踪清单（M4 / G4）

- **生成工具版本**：`Blender 5.3.1`
- **生成脚本**：[generate_foolcards_assets.py](Scripts/generate_foolcards_assets.py)
- **单位与朝向规范**：Metric Centimeters（`scale_length = 0.01`，1 Blender Unit = 1 UE cm）；`+Z` 向上、`+X` 朝向对手方、`+Y` 向右（左→中→右三场地）。
- **FBX 导出参数**：`apply_unit_scale=True`, `apply_scale_options='FBX_SCALE_ALL'`, `global_scale=1.0`, `axis_forward='X'`, `axis_up='Z'`, `mesh_smooth_type='FACE'`, `embed_textures=False`。

| 资产名 | 源文件 (`.blend`) | 导出文件 (`.fbx`) | UE 目标路径 | 尺寸 (X×Y×Z cm) | 顶点数 | 三角面数 | UV 通道 | 材质槽 | 说明 |
| --- | --- | --- | --- | --- | ---: | ---: | ---: | --- | --- |
| `SM_FoolCard` | `Art/Blender/Source/SM_FoolCard.blend` | `Art/Blender/Exports/SM_FoolCard.fbx` | `/Game/Meshes/SM_FoolCard` | 14.6 × 10.0 × 0.28 | 98 | 192 | 1 | `MI_CardFront, MI_CardBack, MI_CardEdgeGold` | Rounded Tarot playing card (14.6x10.0x0.28 cm), planar edge-to-edge front/back UVs + beveled gilded rim. |
| `SM_FoolTabletop` | `Art/Blender/Source/SM_FoolTabletop.blend` | `Art/Blender/Exports/SM_FoolTabletop.fbx` | `/Game/Meshes/SM_FoolTabletop` | 141.2 × 241.2 × 16.85 | 744 | 1412 | 1 | `MI_TableWoodFrame, MI_TableVelvetFelt, MI_TableBrassTrim, MI_ArenaPlateInlay` | 2.5D Fate Theater tabletop (140x240x14 cm), playing felt at Z=0, brass lane dividers and 3 recessed lane inlays. |
| `SM_FoolDeckShoe` | `Art/Blender/Source/SM_FoolDeckShoe.blend` | `Art/Blender/Exports/SM_FoolDeckShoe.fbx` | `/Game/Meshes/SM_FoolDeckShoe` | 17.5 × 12.6 × 5.975 | 328 | 628 | 1 | `MI_ShoeWood, MI_ShoeBrass, MI_DeckStackSide` | Theater wooden & brass card deck shoe (17.5x12.5x6.0 cm) with gilded internal deck block, bottom at Z=0. |
| `SM_FoolDiscardTray` | `Art/Blender/Source/SM_FoolDiscardTray.blend` | `Art/Blender/Exports/SM_FoolDiscardTray.fbx` | `/Game/Meshes/SM_FoolDiscardTray` | 18.0 × 13.0 × 2.4 | 248 | 476 | 1 | `MI_DiscardSlate, MI_DiscardBrass` | Low-profile public discard pile tray (18.0x13.0x2.8 cm) with recessed slate floor and beveled brass walls. |
| `SM_ArenaPedestalPlaque` | `Art/Blender/Source/SM_ArenaPedestalPlaque.blend` | `Art/Blender/Exports/SM_ArenaPedestalPlaque.fbx` | `/Game/Meshes/SM_ArenaPedestalPlaque` | 36.0 × 58.0 × 1.375 | 176 | 328 | 1 | `MI_PlaqueSlate, MI_PlaqueInnerGlow, MI_PlaqueBrass` | Arena center stage pedestal plaque (36.0x58.0x1.6 cm) framing the 2 public cards with brass rim and subtle cyan glow. |
