# 低甲狗（Low Armor Hound）UE 整合说明（阶段 A + B）

已完成资产导入、材质、动画资产与预览角色，可进入阶段 C（敌人逻辑接入）。

## 1. 资产目录

根目录：`/Game/Characters/LowArmorHound`

```text
Content/Characters/LowArmorHound/
├─ Meshes/
│  ├─ SK_LowArmorHound                  # 骨骼网格（1 材质槽，21,384 顶点）
│  ├─ SK_LowArmorHound_Skeleton         # 骨架（含 LowArmorHound_Rig 组，共 25 项）
│  └─ SK_LowArmorHound_PhysicsAsset     # 自动生成的物理资产
├─ Textures/
│  ├─ T_LowArmorHound_BC                # BaseColor，sRGB，TC_Default
│  ├─ T_LowArmorHound_ORM               # R=AO G=Roughness B=Metallic，线性，TC_Masks
│  ├─ T_LowArmorHound_N                 # DirectX 法线，线性，TC_Normalmap
│  └─ T_LowArmorHound_E                 # 眼睛自发光，sRGB
├─ Materials/
│  └─ M_LowArmorHound                   # 单槽不透明材质
├─ Animations/
│  ├─ A_LowArmorHound_*                 # 8 个 AnimSequence（30 FPS）
│  ├─ BS_LowArmorHound                  # 2D BlendSpace：X=Speed(0~500)，Y=Direction
│  ├─ ABP_LowArmorHound                 # 移动状态机 + DefaultSlot + EventGraph
│  └─ AM_LowArmorHound_*                # 5 个一次性动作 Montage
└─ Preview/
   └─ BP_LowArmorHoundPreview           # 可操控预览角色（继承 BP_ThirdPersonCharacter）
```

## 2. 导入时修正项（与源资产说明不同之处）

- **统一缩放**：FBX 原始单位为米且 UE 旧 FBX 导入不会自动换算，导入时使用
  `ImportUniformScale = 100` 并开启 `ForceFrontXAxis`，网格实际尺寸为：
  长 217 cm、宽 63 cm、高 132.5 cm，正面朝 `+X`，脚底在原点。
- **动画统一缩放**：8 个动作使用同样的 `ImportUniformScale = 100`，与网格骨架一致。
- **ORM 未内嵌**：`SK_LowArmorHound.fbx` 只内嵌 BC / E / DirectX 法线，ORM 为外部贴图单独导入。
- **法线**：UE 使用 `T_LowArmorHound_N_DirectX_UE.png`，不是 `_N_OpenGL`。
- **循环**：`Idle`、`Walk`、`Run` 已勾选 `Loop`；其余动作不循环。

材质 `M_LowArmorHound` 接线：

- BC → Base Color
- ORM.R → Ambient Occlusion，ORM.G → Roughness，ORM.B → Metallic
- DirectX 法线 → 与平面法线按 0.4 混合（Normal Strength≈0.4）→ Normal
- E × 3.0 → Emissive Color

## 3. 动画清单（UE 内时长）

| 资产 | 时长 | 循环 | 说明 |
|---|---:|---|---|
| `A_LowArmorHound_Idle` | 3.00s | 是 | 待机 |
| `A_LowArmorHound_Walk` | 1.07s | 是 | 行走 |
| `A_LowArmorHound_Run` | 0.67s | 是 | 奔跑 |
| `A_LowArmorHound_Attack_Bite` | 0.90s | 否 | 撕咬 |
| `A_LowArmorHound_Attack_Pounce` | 1.43s | 否 | 扑击 |
| `A_LowArmorHound_Hit_React` | 0.70s | 否 | 受击 |
| `A_LowArmorHound_Death` | 1.57s | 否 | 死亡（末帧保持倒地） |
| `A_LowArmorHound_Howl_Spawn` | 2.17s | 否 | 嚎叫/出场 |

## 4. 动画蓝图与蒙太奇

`ABP_LowArmorHound`：

- 沿用模板的通用 Character 移动逻辑（EventGraph 读取 CharacterMovement 的速度与加速度）；
- 移动状态机 `Locomotion`：`Idle` 与 `Walk / Run` 之间按 `ShouldMove` 切换；
- `Walk / Run` 使用 `BS_LowArmorHound`，采样点：Idle@0、Walk@150、Run@400；
- 输出链带 `DefaultSlot`（`DefaultSlot` 槽位），可播放 Montage；
- 已移除模板中面向人形的 ControlRig 节点，编译状态 `BS_UP_TO_DATE`。

Montage：

| Montage | 播放长度 | Blend In / Out | 特殊设置 / 通知 |
|---|---:|---|---|
| `AM_LowArmorHound_Attack_Bite` | 0.90s | 0.08 / 0.12 | `AttackHitWindow`（Montage Notify Window，0.34s 起持续 0.10s） |
| `AM_LowArmorHound_Attack_Pounce` | 1.43s | 0.10 / 0.18 | `PounceLaunch`（0.47s），`AttackHitWindow`（0.76s 起持续 0.10s） |
| `AM_LowArmorHound_Hit_React` | 0.70s | 0.05 / 0.10 | 无 |
| `AM_LowArmorHound_Death` | 1.57s | 0.08 / 0 | `EnableAutoBlendOut=false`，播完保持倒地姿势，需 `StopAnimMontage` 才恢复 |
| `AM_LowArmorHound_Howl_Spawn` | 2.17s | 0.20 / 0.25 | 无 |

通知使用内置 `AnimNotify_PlayMontageNotify` / `AnimNotify_PlayMontageNotifyWindow`，
阶段 C 可直接绑定 `OnPlayMontageNotifyBegin` / `OnPlayMontageNotifyEnd`。

## 5. 预览方式

`BP_LowArmorHoundPreview` 继承 `BP_ThirdPersonCharacter`，已配置：

- Mesh = `SK_LowArmorHound`，AnimClass = `ABP_LowArmorHound`
- Mesh 相对胶囊 Z = -65（脚底贴地），胶囊半径 50 / 半高 65
- `MaxWalkSpeed = 400`，`AutoPossessPlayer = Player0`

把该蓝图拖入任意关卡并 PIE：

| 输入 | 效果 |
|---|---|
| W/A/S/D | 四足移动（自动 Idle→Walk→Run 混合） |
| 1 | 撕咬 `Attack_Bite` |
| 2 | 扑击 `Attack_Pounce` |
| 3 | 受击 `Hit_React` |
| 4 | 死亡 `Death`（倒地保持） |
| 5 | 嚎叫/出场 `Howl_Spawn` |
| 0 | 停止当前 Montage，回到移动/待机 |

> 注意：预览用的是 `BP_ThirdPersonCharacter` 的玩家输入与镜头，仅用于资产预览，不是最终敌人实现。

## 6. 阶段 C：敌人战斗与 AI 接入

### 6.1 代码结构（`Source/TDGame/Enemies/`）

| 文件 | 职责 |
|---|---|
| `TDEnemyTypes.h` | `ETDEnemyAIState` 状态枚举；`ITDEnemyAttackTarget` 受击目标接口（玩家已实现，后续基地/塔可直接实现） |
| `TDEnemyDataAsset.h/.cpp` | 数据资产：血量、护甲、移速、攻击伤害/距离/冷却、扑击参数、搜索范围、尸体时间、各动作 Montage |
| `TDEnemyCharacter.h/.cpp` | 通用敌人本体：属性、`TakeDamage`（护甲减伤）、Montage 通知窗口命中、扑击位移、受击、死亡/尸体清理、注册表上报 |
| `TDEnemyAIController.h/.cpp` | 索敌与导航驱动：优先带 `TDEnemyTarget` 标签的目标，否则玩家；`MoveToActor` 走 NavMesh + RVO 避让；中距离随机扑击 |
| `TDEnemyRegistrySubsystem.h/.cpp` | 世界级存活敌人注册表：数量统计、最近敌人查询、死亡事件广播 |
| `TDEnemySpawner.h/.cpp` | 波次刷怪器：在导航网格可达点生成、支持手动 `StartWave(N)` / `StartAutoWaves()`、波次间隔与清波事件 |
| `TDGameCharacter.h/.cpp` | 实现 `ITDEnemyAttackTarget`，`ApplyEnemyDamage` 扣 `UTDVitalsComponent` 血量 |

### 6.2 新增资产

- `Content/Characters/LowArmorHound/Data/DA_LowArmorHound`
  - 血量 30、护甲 0（低甲）、移速 560（略快于玩家 500，持续跑也能追上）、攻击伤害 8、攻击距离 165、攻击冷却 1.1s
  - 受击冷却 2.5s；扑击概率 0.35、距离 220~420、扑击速度 900、伤害 ×1.4
  - 搜索范围 6000；尸体保留 3s；关联 5 个 Montage；`bUseSpawnHowl` 当前关闭（出场立即追击，可再开启 2.17s 嚎叫前摇）
- `Content/Characters/LowArmorHound/BP_LowArmorHound`
  - 父类 `ATDEnemyCharacter`，挂 `SK_LowArmorHound` + `ABP_LowArmorHound`，胶囊半径 50 / 半高 65
- `Content/Characters/LowArmorHound/Preview/BP_LowArmorHoundSpawner`
  - 父类 `ATDEnemySpawner`，`EnemyClass` 已指向 `BP_LowArmorHound`

### 6.3 关卡导航

- `Lvl_ThirdPerson` 已添加 `NavMeshBoundsVolume_Playground`，覆盖范围约 X/Y ±2500、Z -500~1100。
- 关卡内自动生成 `RecastNavMesh`，`AverageLayersPerTile` 调为 8 以避免平台分层时的瓦片数量警告。
- 后续换图或扩展地图时，需要在新地图内放置 `NavMeshBoundsVolume` 并保证覆盖可行走区域。

### 6.4 使用方式

1. **刷怪**：把 `BP_LowArmorHoundSpawner` 拖入关卡：
   - 勾选 `bAutoStartOnBeginPlay` 自动开波；或关卡蓝图/GameMode 调用 `StartWave(N)` / `StartAutoWaves()`。
   - `EnemiesPerWave` 每组数量，`TotalWaves` 波数（0 为无限），`SpawnInterval` 同波间隔，`WaveCooldown` 波间间隔。
2. **索敌**：默认追玩家；如需优先攻击基地/塔，给目标 Actor 加 `TDEnemyTarget` 标签并实现 `ITDEnemyAttackTarget`（或挂 `UTDVitalsComponent`）。
3. **玩家攻击敌人**：对敌人调用 `UGameplayStatics::ApplyDamage` 或 `ApplyDamage`；敌人会按护甲减伤、触发受击 Montage（冷却 2.5s）或死亡。
4. **命中窗口**：`AttackHitWindow` 通知触发时结算伤害；`PounceLaunch` 触发扑击位移。玩家血量通过 HUD 可见变化。

### 6.5 已实测（PIE）

- 在 `Lvl_ThirdPerson` 中临时放置刷怪器，Run 2 只低甲狗：正常通过 NavMesh 寻找玩家、靠近、撕咬，玩家 HUD 血量由 100 降到 0。
- 编辑器重启后 `NavMeshBoundsVolume` / `RecastNavMesh` 仍正常加载。
- 敌人受击/死亡逻辑已接入通用伤害链，等玩家战斗攻击或塔防伤害接入后即可触发。

### 6.6 AI 追击调优与修复记录

- `RecastNavMesh` 的 `RuntimeGeneration` 改为 **Dynamic**，运行时自动生成导航网格；`NavMeshBoundsVolume_Playground` + 刷怪器均已持久化在 `Lvl_ThirdPerson`。
- `TDEnemyAIController` **每帧 Tick**（`TickInterval = 0`），保证 `AddMovementInput` 直追兜底在 60 FPS 下每帧都能驱动 CharacterMovement。
- AI 逻辑：优先 `MoveToActor` 走 NavMesh；路径失败/中途停住时切换**直线转向追击**，并每秒重试 NavMesh，恢复后切回正常寻路。
- 敌人角色开启 `bCanWalkOffLedges`，玩家跳下平台/下层时能继续跟下。
- 刷怪器位置调整到平台顶面附近 `(0, 320, 215)`，避免敌人出生悬空导致初始寻路失败。
- `DA_LowArmorHound`：`MoveSpeed = 560`（> 玩家 500），`bUseSpawnHowl = false`（出场立即追击）。
- **NavMesh 运行时构建修复**：PIE 下 `RuntimeGeneration=Dynamic` 的 `RecastNavMesh` 虽然存在，但没有自动生成瓦片（`FindPathSync` 失败、`MoveToActor` 返回 Failed），之前因此触发直线兜底。现在在 `ATDEnemySpawner::BeginPlay` 中显式调用一次 `UNavigationSystemV1::Build()`（日志显示约 0.02s 完成），刷怪点也由 `K2_GetRandomReachablePointInRadius` 成功投影到 NavMesh。
- AI 追击接受半径调整为 `AttackRange * 0.5`，避免走到 `AttackRange` 边缘时误判“路径结束”。
- 实测：3 只低甲狗从不同导航网格点出生，`MoveToActor` 返回 `RequestSuccessful`、状态 `Moving`，全程走 NavMesh 路径，无直线兜底触发；约 8 秒击杀静止玩家。直接直线转向仅作为导航不可用时的后备。
- **追击脚不动修复**：`ABP_LowArmorHound` 的 `Locomotion/Walk / Run` 状态中，`BlendSpacePlayer` 的输入被反接为 `X=Direction、Y=GroundSpeed`。直线追击时 `Direction≈0`，`X=0` 始终采样到 `BS_LowArmorHound` 里的 `Idle` 样本，导致模型滑行、脚不动。已改为 `X=GroundSpeed、Y=Direction` 并重编译保存。
- **追击脚不动真正原因与修复（ShouldMove 依赖输入加速度）**：`ABP_LowArmorHound` 的 EventGraph 沿用模板逻辑 `ShouldMove = (GroundSpeed > 0.01) AND (GetCurrentAcceleration() != 0)`。敌人的 NavMesh 寻路（`MoveToActor` → `UPathFollowingComponent::FollowPathSegment` → `UCharacterMovementComponent::RequestDirectMove`，`bUseAccelerationForPaths` 默认关闭）用“请求速度”驱动位移，不会调用 `AddMovementInput`，`CharacterMovementComponent::Acceleration` 始终为 0；因此寻路追击时 `GroundSpeed=560` 但 `ShouldMove=false`，Locomotion 状态机停在 `Idle`，模型滑行、脚不动（只有触发直线兜底、走 `AddMovementInput` 时才会动）。已把 EventGraph 的 `ShouldMove` 改为仅由 `GroundSpeed > 0.01` 判定（删除加速度比较节点），重编译保存。PIE 实测：寻路追击时 `GroundSpeed=560 / ShouldMove=true`，停下后 `GroundSpeed=0 / ShouldMove=false`。
- **追击仍不跑动画的根因（BS_LowArmorHound 缺少运行时混合数据）**：`BS_LowArmorHound` 由脚本创建，从未在 BlendSpace 编辑器里打开过；UE 5.8 只有在 `SBlendSpaceEditor::Construct`（打开资产编辑器）或编辑器内属性修改时才调用 `UBlendSpace::ResampleData()`，所以资产的 `BlendSpaceData`（运行时线段/三角剖分数据）一直是空的。运行时 `UBlendSpace::GetSamplesFromBlendInput` 取不到任何样本，`AnimNode_BlendSpacePlayer` 的样本缓存为空，进入 `Walk / Run` 状态后没有可播放的姿势（状态机本身已正确切到 `Walk / Run`、`GroundSpeed=560`）。修复：在编辑器里打开 `BS_LowArmorHound` 触发重采样（采样点都在 Direction=0，自动按 1D Speed 轴生成线段：Idle@0、Walk@150、Run@400），再保存资产（文件由 4KB 变为 9KB）。实测修复后 `GetSamplesFromBlendInput((560, 45))` 返回 `A_LowArmorHound_Run = 1.00`。
- **追击朝向修复**：`BP_LowArmorHound` 在蓝图里覆盖了 `CharacterMovement.RotationRate`，但 Pitch/Yaw 写反（`Pitch=720, Yaw=0`），导致 `bOrientRotationToMovement` 无法绕 Yaw 旋转，胶囊朝向始终不变（PIE 实测追击时 `ActorYaw` 恒定 136°，而速度方向从 -151° 变到 -107°，朝向与移动方向偏差 73°~117°），表现为狗侧着滑行、头不朝追击方向。已在 BP 中把 `CharMoveComp.RotationRate` 改回 `(Pitch=0, Yaw=720, Roll=0)` 并重编译保存；`BP_LowArmorHoundPreview` 存在同样的错误覆盖，一并修正。修复后 PIE 实测追击时 `ActorYaw == VelYaw`（转向瞬间偏差 ≤5°，0.3s 内收敛），躯干朝向与移动方向一致。

