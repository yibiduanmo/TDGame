# 低甲狗（Low Armor Hound）模型与动画资产说明

对应 `Docs/GDD.md` 中的群刷小怪「低甲狗（群）」。本目录只包含**模型、材质贴图、骨骼蒙皮与动作资产**，不包含任何 UE 代码或蓝图逻辑。

## 1. 设计定位

- **轻甲/低甲可读性**：躯干与四肢大面积裸露，仅佩戴铆钉皮项圈、细胸带和骨饰小骷髅吊坠；与后续「大盾」和重甲 Boss 在轮廓上有明显区分。
- **群怪辨识度**：瘦削猛兽体态、前倾长吻、琥珀竖瞳发光眼、后掠鬃刺、红色爪痕战纹、高翘脏辫式尾，俯视夜景或中距离下仍有清楚剪影。
- **适合成群刷怪**：全身合并为**一个 Skinned Mesh、一个材质槽、一套 2048² 图集**，减少成群时的材质切换开销。所有动作原地播放（In-place），方便由 UE 移动组件统一驱动位移。
- **尺寸（米制）**：鼻尖至尾尖约 `2.16 m`（含上翘尾），肩背高约 `1.0 m`，耳尖高约 `1.34 m`。相对真实野狗略放大，便于塔防镜头识别；导入后可直接在角色网格组件上统一缩放。
- **LOD0 网格规模**：约 `32,244` 三角面、Blender 侧 `16,420` 顶点（UE 因拆 UV/法线接缝后顶点数会增加），24 根骨骼。UE 5.8 可开启骨骼网格 Nanite；若后续同屏数量极大，再基于本模型做 Decimate LOD 即可。

## 2. 文件结构

```text
ArtAssets/LowArmorHound/
├─ LowArmorHound.blend                 # Blender 源文件：已打包贴图、骨骼蒙皮、8个Action与NLA、摄影棚灯光
├─ Export/
│  ├─ SK_LowArmorHound.fbx             # 推荐主网格：绑定姿势，不含动画
│  ├─ SK_LowArmorHound_AllAnims.fbx    # 备选：网格 + 全部8个动画Stack
│  └─ Anims/                          # 推荐的单动作FBX（均含骨骼/蒙皮便于独立预览）
│     ├─ A_LowArmorHound_Idle.fbx
│     ├─ A_LowArmorHound_Walk.fbx
│     ├─ A_LowArmorHound_Run.fbx
│     ├─ A_LowArmorHound_Attack_Bite.fbx
│     ├─ A_LowArmorHound_Attack_Pounce.fbx
│     ├─ A_LowArmorHound_Hit_React.fbx
│     ├─ A_LowArmorHound_Death.fbx
│     └─ A_LowArmorHound_Howl_Spawn.fbx
├─ Textures/
│  ├─ T_LowArmorHound_BC.png               # 2048 Base Color（sRGB）
│  ├─ T_LowArmorHound_ORM.png              # R=AO, G=Roughness, B=Metallic（关闭sRGB）
│  ├─ T_LowArmorHound_N_DirectX_UE.png     # 给UE用 DirectX 法线（关闭sRGB）
│  ├─ T_LowArmorHound_N_OpenGL.png         # 给Blender/通用OpenGL管线用法线
│  └─ T_LowArmorHound_E.png                # 眼睛自发光图（其余区域为黑）
└─ Preview/
   ├─ 01_Hero_ThreeQuarter.png         # 静态三分之四美图（纯绑定站姿）
   ├─ 02_Side_Profile.png              # 侧面轮廓
   ├─ 03_Front_Silhouette.png          # 正面剪影
   ├─ 04_Head_And_Gear_Detail.png      # 头部、项圈、皮具与骨饰特写
   ├─ ActionSheets/                    # 8个动作各6帧分解图
   └─ Animations/                      # 8个动作的 MP4 循环/单次预览视频
```

所有 FBX 均经过独立 Blender 重导入检查：骨骼 24 根、网格可蒙皮、各动作存在有效位移与旋转曲线，`root` 骨位移始终为 0。校验记录见 `Export/verification_report.json`。

## 3. 动画清单与建议用法

统一 **30 FPS**、原地动画。`Idle / Walk / Run` 首尾闭合可无缝循环（文件含闭合帧）；导入 UE 后请在 Anim Sequence 资产里勾选 **Loop Animation**。

| 动作 | FBX 文件后缀 | 时长 / 帧数 | 是否循环 | 表现与接入建议 |
|---|---|---:|---|---|
| 待机 `Idle` | `Idle` | 3.00s / 90帧 | 是 | 呼吸起伏、缓慢左右张望、耳部抽动、尾巴摆动 |
| 行走 `Walk` | `Walk` | 1.07s / 32帧 | 是 | 四足侧序步态，适合低速追击/巡弋 |
| 奔跑 `Run` | `Run` | 0.67s / 20帧 | 是 | 飞奔跑跳步态，脊背屈伸、尾巴后拖、耳朵后压；夜袭主力移动 |
| 撕咬 `Attack_Bite` | `Attack_Bite` | 0.93s / 28帧 | 否 | 抬头张口蓄力 → 前扑咬下并合嘴 → 甩头咬合 → 复位。建议伤害判定窗口约第 **11–12 帧**（约 0.37s） |
| 扑击 `Attack_Pounce` | `Attack_Pounce` | 1.47s / 44帧 | 否 | 下蹲蓄力 → 腾空扑前张嘴 → 落地砸咬 → 恢复。起跳约第 **14–16 帧**，落地咬合约第 **23–24 帧**；模型身体局部前移后会回到原点，实际冲刺位移建议之后由角色移动胶囊完成 |
| 受击 `Hit_React` | `Hit_React` | 0.73s / 22帧 | 否 | 侧向吃痛偏头、上身甩动、单前爪抬起、快速回稳 |
| 死亡 `Death` | `Death` | 1.60s / 48帧 | 否 | 踉跄侧倒、四肢收拢瘫软、侧躺停留，末帧保持倒地不会站起。倒地后延迟销毁尸体即可 |
| 嚎叫/出场 `Howl_Spawn` | `Howl_Spawn` | 2.20s / 66帧 | 否 | 压低前身蓄气后仰头长嚎、张口颤动，适合夜晚波次刷新或首次发现基地 |

> 骨骼命名已采用常见 UE 风格：`root, pelvis, spine_01, spine_02, neck, head, jaw, ear_l/r, tail_01..03, upperarm_l/r, lowerarm_l/r, hand_l/r, thigh_l/r, calf_l/r, foot_l/r`，方便以后接 AimOffset、LookAt 或骨骼插槽特效。

## 4. 导入 UE 的建议步骤

建议在 Content Browser 中手动导入（不需要任何 C++ 或 Python）：

1. **先导主网格** `Export/SK_LowArmorHound.fbx`：
   - 勾选 **Skeletal Mesh**，关闭 **Import Animations**（或动画数量为 0）。
   - 导入后会同时生成 Skeleton 资产（命名可能类似 `SK_LowArmorHound_Skeleton`）。
2. **再导 `Export/Anims/` 中的动作 FBX**：
   - 在 FBX Import Options 的 **Skeleton** 下拉框中明确选择上一步生成的同一个 Skeleton。
   - 只导入动画（不要为每个动作重复新建 Skeletal Mesh / Skeleton）。
   - 循环动作 `Idle / Walk / Run` 在导入后的 Anim Sequence 中勾选 **Loop Animation**。
   - 若想省事，也可直接导入 `SK_LowArmorHound_AllAnims.fbx` 一次拿到网格与 8 个 Stack，再把动画资产重命名为上面的规范名称。
3. **朝向**：Blender 源模型正面朝 `-Y`，按标准 FBX 轴向（Forward `-Z`、Up `Y`）导出，UE 默认 FBX 导入会自动转为角色正向。若以后换自定义导入旋转，保持所有动画 FBX 与主网格使用同一旋转设置即可。

## 5. 在 UE 中连接材质（一次即可）

`SK_LowArmorHound.fbx` 和 `SK_LowArmorHound_AllAnims.fbx` **已内嵌 BaseColor、UE DirectX 法线与自发光贴图**，UE 自动生成的初始材质通常已经带好这三项。手动分动作 FBX 主要传骨骼曲线，材质以主网格为准。

模型只有一个材质槽。为了让粗糙度、金属度与 AO 也完全正确，建议检查/完善自动生成的材质（或新建 `M_LowArmorHound`，`Surface / Opaque`）：

- `T_LowArmorHound_BC` → **Base Color**（Texture sRGB 保持开启）
- `T_LowArmorHound_ORM`（关闭 sRGB）拆 RGB：
  - R → **Ambient Occlusion**
  - G → **Roughness**
  - B → **Metallic**
- `T_LowArmorHound_N_DirectX_UE`（关闭 sRGB）→ **Normal**，可串一个标量 `Normal Strength`（建议 `0.4`）控制毛发凹凸强度。主 FBX 内嵌的就是这张 DirectX 法线；若你在别处手动引用了外部贴图，**不要在 UE 里用 `_N_OpenGL` 版本**，否则凹凸方向相反。
- `T_LowArmorHound_E` → 乘以标量约 **2.3～3.5** → **Emissive Color**（让竖瞳在夜间微微发亮，又不至于过曝成白团）。

Blender 源文件中同名材质已经接好贴图，贴图也已 Pack 进 `.blend`，可直接打开继续改模型或摆姿势。
