# 维修站贴图生成提示词

使用内置 GPT 生图工具生成五张基色图。原图位于本目录，UE 纹理及地图使用的材质位于 `Content/Maps/ServiceDepot/Materials/GPT`。

废弃维修站沿用这五张基色图和原有法线。UE 材质按世界坐标混合 Wasteland 目录下的 Ground107 和 PaintedMetal009 纹理，表现墙皮剥落、返潮、木材变色和钢件锈蚀。地面的湿斑同时控制颜色和粗糙度，钢件按氧化程度调整金属度。

## 混凝土地面 · `T_DepotGPT_Concrete_BaseColor.png`

Use case: photorealistic-natural. Generate ONE square repeatable PBR Base Color texture for a real old industrial vehicle repair depot concrete floor, about a 2 by 2 meter surface sample. Directly down orthographic, flat neutral diffuse cross-polarized light, medium gray slightly warm cement, scattered fine stone aggregate, subtle trowel abrasion, tiny pores, and understated diffuse oil discoloration spread evenly. Believable mostly intact used floor. The whole square is texture edge-to-edge, seamless periodic matching opposite edges with no borders. Actual scanned albedo style, spectrally neutral, no rendered shadows, ambient occlusion, specular, baked highlights, objects, seams or large distinctive cracks, lettering, frames, or swatches. 1:1 aspect ratio.

## 抹灰墙 · `T_DepotGPT_Wall_BaseColor.png`

Use case: photorealistic-natural. Generate ONE square repeatable PBR Base Color texture for old plaster-coated concrete repair-depot interior walls under neutral diffuse cross-polarized light. Front-on orthographic, grayish off-white weathered cement render, fine granular surface, restrained chipped spots and small dull moisture stains evenly distributed, realistic and moderately low contrast at about a 1.5 by 1.5 meter scale. Keep fairly even tone throughout, no baseboard, no exposed patterned masonry. Fill entire square edge to edge, seamless repeat wrapping opposite edges, no vignette, shadows, specular, baked AO, objects, graphics or text. Scan-like, 1:1.

## 裸钢 · `T_DepotGPT_Steel_BaseColor.png`

Use case: photorealistic-natural. Generate ONE square repeatable PBR Base Color texture of oxidized gunmetal gray industrial mild steel sheet for frames, beams and service machinery. Front-on orthographic cross-polarized scan, flat even neutral diffuse illumination. Over a one-meter square, close, subtle directional wear, short fine scratches, darker oxidation freckles, moderate dusty dark charcoal gray, a small amount of subdued warm rust distributed in tiny specks. Avoid major stains, strong contrast, brand marks, welds, joints, borders, plate edges, bolts, reflections, highlights, shadows or AO. Entire square image is the raw base-color material, seamless repeat wrapping opposite edges, 1:1.

## 旧木板 · `T_DepotGPT_Wood_BaseColor.png`

Use case: photorealistic-natural. Generate ONE square seamless PBR Base Color texture of the sawn face of aged pine lumber, for window barricade planks and freight crates inside a vehicle repair depot. Orthographic front-on sample, about 1.6 meters across. Grain goes horizontally left to right, ash brown and muted tawny beige, a few understated small knots, fine parallel fibers, shallow saw marks, no repeated rows of boards, no gaps, nails or end grain. Actual diffuse cross-polarized albedo quality. Even brightness, no shadows, gloss, baked AO, graphics, border or reference cards. Surface fills the square edge to edge and grain connects across opposing edges for continuous repetition. 1:1.

## 安全黄涂装钢 · `T_DepotGPT_Safety_BaseColor.png`

Use case: photorealistic-natural. Generate one square edge-to-edge PBR base-color tile of aged mustard yellow industrial safety painted steel for vehicle repair lift posts. Flat orthographic cross-polarized albedo scan. Workmanlike muted golden yellow coating, largely intact, very fine scratches, sparse small brown chips and tiny gray steel pinpricks, slightly scuffed in distributed patches. Manage medium subdued colors, even light across the entire 1 meter texture. Real 1980s workshop equipment surface. Continuously seamless periodic texture with wrapping matched edges. No text, stripes, logos, warning symbols, object shape, edges of post, bolts, panel seams, bright highlights or deep shadows, no vignette. Square 1:1 raw base-color.
