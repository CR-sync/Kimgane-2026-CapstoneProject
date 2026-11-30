# Asset List

외부 에셋의 출처, 라이선스, 사용 위치를 기록합니다. 포트폴리오와 발표 자료에 사용하기 위해 반드시 관리합니다.

## Policy

- 출처가 불명확한 에셋은 사용하지 않습니다.
- 라이선스가 프로젝트 목적에 맞는지 확인합니다.
- 수정한 에셋은 원본과 수정본을 구분합니다.
- 에셋을 추가하면 이 문서를 함께 업데이트합니다.

## Asset Table

| Asset Name | Type | Source | License | Usage | Modified | Owner | Note |
| --- | --- | --- | --- | --- | --- | --- | --- |
| TODO | Model / Texture / Sound / Font / Shader | TODO | TODO | TODO | No | TODO | TODO |
| Paperlogy-1.001 | Font | [Freesentation Paperlogy Font](https://freesentation.blog/paperlogyfont) | SIL Open Font License (OFL) | 타이틀/설정 UI 텍스트 렌더링용 폰트 | No | ymid0610 | `Assets/Fonts/Paperlogy-1.001/`, 원본 `Assets/Fonts/Paperlogy-1.001.zip`; TTF 9 weights, v1.001(2024-10-07). 글꼴 단독 판매 및 라이선스 변경 제외 사용 가능 |
| P02 Cyborg Player (P02_Player_Idle_LOD0.txt) | Model | 생성형 AI (Hyper3D Rodin Gen-2.5 공개 평가 키) + Blender 후처리 | 상용 사용 범위 미확인 (평가용 시제품, `LICENSE_NOTES_KO.md` 참고) | 플레이어 캐릭터 모델 (로컬/네트워크 플레이어 공용) | Yes | 김준해 | `Assets/P02_Cyborg_Player_Package/txt_dx/`. 팔을 내린 Idle 정지 자세, 미터 단위·LH +Y 위/+Z 정면·발바닥 원점, 높이 약 1.86m. `<TextureCoords0>` UV 포함(V 반전 완료). 원본 패키지(.blend, FBX, 리그, LOD1~3, 나머지 PBR 텍스처)는 레포 밖에 보관하고 실행에 필요한 파일만 커밋. 발표/포트폴리오 사용 전 Hyper3D 이용 조건 확인 필요 |
| P02_BaseColor.dds | Texture | 생성형 AI (Hyper3D Rodin Gen-2.5 공개 평가 키) | 상용 사용 범위 미확인 (위와 동일) | 플레이어 모델 BaseColor 텍스처 | Yes | 김준해 | `Assets/P02_Cyborg_Player_Package/textures/`. 원본 PNG(4096²)를 DDS(BC3_UNORM, 밉맵 13단계) 변환 |
| TestHouse.obj | Model | 직접 제작 (Unreal, Blender) | 자체 제작 (제한 없음) | 2층집 테스트 모델, ObjModelMesh 로더로 로드 | No | 김준해 | Unreal에서 직접 모델링 후 Blender에서 Obj 변환 후 Wavefront OBJ로 내보냄 |
| M06 Mutant Cyborg (M06_Mutant_Idle_LOD0.txt) | Model | P02 사이보그(Hyper3D Rodin Gen-2.5 공개 평가 키 생성물)를 Blender로 변형한 파생 모델 | 상용 사용 범위 미확인 (평가용 시제품 파생, `LICENSE_NOTES_KO.md` 참고) | 적 NPC 모델 | Yes | 김준해 | `Assets/M06_Mutant_Cyborg_Package/txt_dx/`. Idle 정지 자세, 미터 단위·LH +Y 위/+Z 정면·발바닥 원점, 높이 약 1.85m. `<TextureCoords0>` UV 포함(V 반전 완료). 원본 패키지(.blend, FBX, 리그, LOD1~3, 나머지 PBR 텍스처)는 레포 밖에 보관하고 실행에 필요한 파일만 커밋. 발표/포트폴리오 사용 전 Hyper3D 이용 조건 확인 필요 |
| M06_BaseColor.dds | Texture | P02 텍스처를 변형하고 새 부위 아틀라스 추가 (위와 동일 출처) | 상용 사용 범위 미확인 (위와 동일) | 적 NPC 모델 BaseColor 텍스처 | Yes | 김준해 | `Assets/M06_Mutant_Cyborg_Package/textures/`. 원본 PNG(4096²)를 DDS(BC3_UNORM, 밉맵 13단계) 변환 |
| S07 Supply Crate (ItemBox) | Model | 직접 제작 (GPT Astra + Blender) | 자체 제작 (제한 없음) | 아이템 박스 테스트 모델(Body+Lid, LOD0~3), TestHouse 옆에 임시 위치로 렌더링 테스트 | No | 김준해 | `Assets/ItemBox/obj/` (S07_Body_LOD0~3.obj, S07_Lid_LOD0~3.obj). 서버 아이템 박스 위치 패킷 미정이라 위치는 TestSceneSettings.h에 하드코딩. 1차 Blender export 시 UV V좌표가 뒤집혀 있어 v=1-v 적용해서 재변환함 |
| S07_BaseColor.dds | Texture | 직접 제작 (GPT Astra + Blender) | 자체 제작 (제한 없음) | 아이템 박스 BaseColor 텍스처 | Yes | 김준해 | `Assets/ItemBox/textures/`. 원본 PNG를 VS 이미지 편집기로 DDS(BC3_UNORM) 변환. 같이 만든 Normal_GL/DX, ORM, Roughness, Metallic, AO, Emissive는 아직 미사용 — 셰이더가 텍스처 슬롯 1개(BaseColor)만 지원해서, 멀티 텍스처(노멀맵 등) 지원 확장 후 적용 예정 |
| L02 Lunar Modular Kit | Model / Texture | 프로젝트 자체 제작 (Blender/Python 절차 모델링·아틀라스) | 프로젝트 자체 제작물; 기존 S07/달 지형 참조는 원본 조건 유지 | 달 폐허 기지 모듈·설비·엄폐·레벨 제작 | No (키트); 기존 S07 참조 별도 | Codex / ymid0610 작업 | `Assets/LunarKit/`; 39종 파츠·7종 조합·4 LOD·Blender 원본·8개 거점에 100개 인스턴스·기존 Box 1,240개. [사용법/범위](lunar-modular-kit.md) |
| P02 Mutation Intermediate (P02_Mutation_Idle_LOD0.txt) | Model | P02 사이보그(Hyper3D Rodin Gen-2.5 공개 평가 키 생성물)를 Blender로 변형한 파생 모델 (M06과 같은 계열) | 상용 사용 범위 미확인 (평가용 시제품 파생, P02/M06 `LICENSE_NOTES_KO.md` 참고) | 중간 변이(왼쪽 다리 변이) 플레이어 모델. 서버 변이 수치가 기준값(`MUTATION_APPEARANCE_THRESHOLD`, 임시 40) 이상이면 본인·다른 플레이어 외형을 이 모델로 전환 | Yes | 김준해 | `Assets/P02_Mutation_Intermediate_Package/txt_dx/` (LOD0~3). Idle 정지 자세, 미터 단위·LH +Y 위/+Z 정면·발바닥 원점, 높이 약 1.86m(P02와 동일 원점). `<TextureCoords0>` UV 포함. 원본 .blend·미리보기는 레포 밖 보관. 발표/포트폴리오 사용 전 Hyper3D 이용 조건 확인 필요 |
| P02_Mutation_BaseColor.dds | Texture | P02 장갑 텍스처와 변이 조직 색을 합친 아틀라스 (위와 동일 출처) | 상용 사용 범위 미확인 (위와 동일) | 중간 변이 플레이어 BaseColor 텍스처 | Yes | 김준해 | `Assets/P02_Mutation_Intermediate_Package/textures/`. 4096², DDS(BC1/DXT1, 밉맵 13단계) |
| NR01 Nerea Purifier | Model | 직접 제작 (GPT 6.1 Sol + Blender, 본인 스케치 기반) | 자체 제작 (제한 없음) | 정화기 설비 모델(LOD0~3), 스폰 서쪽에 배치·발판/경사로 충돌(로컬 모드) | No | 김준해 | `Assets/NR01_Nerea_Purifier_Package/obj/` (NR01_Purifier_LOD0~3.obj), ObjModelMesh로 로드. 처음 TXT로 받았다가 OBJ로 교체. 충돌 박스·경사로·F 상호작용 기준점은 `collision/`. 원본 .blend는 레포 밖 보관 |
| NR01_Purifier_BaseColor.dds | Texture | 직접 제작 (GPT 6.1 Sol + Blender) | 자체 제작 (제한 없음) | 정화기 BaseColor 텍스처 (표시등 색 포함) | Yes | 김준해 | `Assets/NR01_Nerea_Purifier_Package/textures/`. 2048², 원본 PNG를 DDS(BC3/DXT5, 밉맵 12단계)로 변환. PNG는 미포함 |
| HUD UI Icons (status-health/mutation/speed, quick-slot-normal/selected) | Texture | 생성형 AI (ChatGPT 이미지 생성, 2026-11-16) | 생성형 AI 출력물 (OpenAI 이용약관상 사용자에게 권리 귀속, 발표/포트폴리오 사용 전 약관 재확인) | 화면 HUD 상태 아이콘(HP·변이·이동속도)과 퀵슬롯 틀(기본·선택) | No | 김준해 | `Assets/Textures/UI/HUD/`. 1024² 투명 배경 PNG, 3D 텍스처와 달리 DDS로 변환하지 않고 WIC로 읽어 Direct2D로 그림(긴 변 2048px 초과 시에만 로드할 때 축소, 그 이하는 원본 유지) |
| Inventory Item Icons (hp-potion, chip, armor, purification-syringe) | Texture | 생성형 AI (ChatGPT 이미지 생성, 2026-11-16) | 생성형 AI 출력물 (위와 동일) | 하단 퀵슬롯·인벤토리 창 아이템 아이콘 | No | 김준해 | `Assets/Textures/UI/Inventory/`. 1024² 투명 배경 PNG, 로드 방식은 위와 동일. 퀵슬롯은 획득 순서대로 채움 |
| Inventory UI Package (Panels, Controls, Slots, Gauges, layout.json) | Texture | 생성형 AI 이미지 생성 도구 (2026-11-29). 슬롯 틀은 HUD 퀵슬롯 이미지 재사용 | 생성형 AI 출력물 (위와 동일) | I키 인벤토리 창·장비 장착 창·칩 장착 창 배경, 탭·버튼, 가방 슬롯, 전력 게이지 | No | 김준해 | `Assets/Textures/UI/Inventory/Inventory_PNG_Assets/`. RGBA straight alpha PNG, 로드 방식은 HUD와 동일. 배경 원본 크기: 인벤토리 1360×808, 장비 808×1360, 칩 1024×696. `layout.json`의 배치 좌표를 `Client/src/UI/InventoryUiSettings.h`에 옮겨 씀. 조립 미리보기(`Previews/`)와 제작 프롬프트는 레포 밖 보관 |
| Equipment·Chip Icons (helmet, lower-body-armor, assault-rifle, enemy-detection-chip-purple) | Texture | 생성형 AI (TODO: 생성 도구 기록) | 생성형 AI 출력물 (TODO: 도구 확인 후 기록) | 머리·하체 갑옷·무기·탐지 칩 아이템 아이콘 (인벤토리·퀵슬롯·장착 창) | No | 김준해 | `Assets/Textures/UI/Inventory/`. 1024² 투명 배경 PNG. `PlayerHudSettings::GetItemIconPath`에서 Shared `ItemId`(Helmet, LowerBodyArmor, AssaultRifle, DetectionChip)에 연결 |
| TRAPPIST-1e 2K Cubemap | Texture | [HYG 4.1](https://github.com/astronexus/HYG-Database/tree/c7f7f883fe678cc7680169a50ccd7dcc49b060ce/hyg)의 별 좌표 + AI 생성 은하수 질감 | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/) | TRAPPIST-1e 우주 배경용 큐브맵 | Yes | — | 2048×2048 6면, 밉맵 12단계를 담은 BC7 DDS 큐브맵. [면 순서와 출처](../Assets/Textures/Skybox/Trappist-1e-2K/README_KO.md) |
| Nerea Barrier Field | Model / Texture | 프로젝트 자체 제작 (Blender/Python) | 프로젝트 자체 제작물 | 능력칩 장벽 면 | Yes | — | `Assets/Models/nerea-barrier-field.obj` 12삼각형, `Assets/Textures/Barrier/nerea-barrier-field.dds` 2048² BC7 sRGB, straight alpha, 밉맵 12단계 |

## License Checklist

| 확인 항목 | 상태 |
| --- | --- |
| 상업적 사용 가능 여부 확인 | TODO |
| 저작자 표시 필요 여부 확인 | TODO |
| 수정 가능 여부 확인 | TODO |
| 재배포 가능 여부 확인 | TODO |
| 발표 영상 사용 가능 여부 확인 | TODO |

## Naming Rule

파일명은 영어로 작성하고 공백을 사용하지 않습니다.

```text
player_soldier.fbx
terrain_height_map.png
metal_wall_albedo.png
metal_wall_normal.png
```
