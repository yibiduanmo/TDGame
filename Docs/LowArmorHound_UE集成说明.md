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
