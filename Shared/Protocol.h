#pragma once

#include "World/ObjectTypes.h"
#include "Items/ItemTypes.h"

constexpr short PORT = 3500;

constexpr int MAX_PLAYERS = 50;
constexpr int MAX_NAME_LEN = 20;

constexpr int BUF_SIZE = 200;

constexpr float PLAYER_MOVE_SPEED = 5.0f;

constexpr float JUMP_POWER = 8.0f;
constexpr float GRAVITY = 20.0f;

enum PACKET_TYPE
{
    C2S_LOGIN,
    C2S_MOVE,
    C2S_MOVE_START,
    C2S_MOVE_STOP,
    C2S_ROTATE,
    C2S_JUMP,
    C2S_PLAYER_STATE,       // 플레이어의 움직임 전송
    C2S_SHOOT,
    C2S_OPEN_ITEM_BOX,

    S2C_LOGIN_RESULT,

    S2C_AVATAR_INFO,
    S2C_ADD_OBJECT,
    S2C_REMOVE_OBJECT,
    S2C_MOVE_OBJECT,
    S2C_ROTATE,
    // 점프 애니메이션 시 구현 필요
    // S2C_JUMP
    S2C_DAMAGE,
    S2C_OPEN_ITEM_BOX_RESULT,
    C2S_START_PURIFICATION,
    C2S_REQUEST_PURI_SYRINGE,
    S2C_PURI_SYRING_RESULT,
    S2C_INVENTORY_STATE,
    C2S_SET_EQUIPPED,
    S2C_SET_EQUIPPED_RESULT,
    C2S_SET_BARRIER_STATE,
    S2C_BARRIER_STATE,
    C2S_SET_CHIP_SLOT,
    S2C_SET_CHIP_SLOT_RESULT,
};

enum DIRECTION
{
    UP,
    DOWN,
    LEFT,
    RIGHT
};

// Todo : 몬스터 타입 정의 필요
enum MONSTER_TYPE
{
};

enum class OpenItemBoxStatus : std::uint8_t
{
    Success = 0,
    NotFound = 1,       // 다른 플레이어가 먼저 수령한 경우도 포함
    NotItemBox = 2,
    TooFar = 3,
    RewardFailed = 4
};

enum class ChipEquipStatus : std::uint8_t
{
    Success = 0,
    InvalidSlot = 1,
    InvalidItem = 2,
    NotOwned = 3,
    PowerExceeded = 4
};

#pragma pack(push, 1)

struct C2S_Login
{
    unsigned char size;
    PACKET_TYPE type;

    char username[MAX_NAME_LEN];
};

struct C2S_Move
{
    unsigned char size;
    PACKET_TYPE type;

    DIRECTION direction;

    float yaw;
};

struct C2S_Rotate
{
    unsigned char size;
    PACKET_TYPE type;

    int playerId;
    float yaw;
};

struct C2S_Jump
{
    unsigned char size;
    PACKET_TYPE type;
};

struct C2S_PlayerState
{
    unsigned char size;
    PACKET_TYPE type;

    float x;
    float y;
    float z;

    float yaw;
    bool isGrounded; // 클라이언트 접지 상태. 서버의 권위 상태를 덮어쓰지 않음
};

// 패킷 전송용 벡터 데이터. 연산 후 vec3 구조체로 변환할 것
struct Vec3
{
    float x;
    float y;
    float z;
};

struct C2S_Shoot
{
    unsigned char size;
    PACKET_TYPE type;

    int playerId;

    Vec3 direction;
};

// 플레이어는 접속 세션으로 구분, 요청에는 상자 ID만 보냄
struct C2S_OpenItemBox
{
    unsigned char size;
    PACKET_TYPE type;
    int objectId;
};

struct C2S_StartPurification
{
    unsigned char size;
    PACKET_TYPE type;
};

//정화 주사기 사용 요청
struct C2S_RequestPuriSyringe
{
    unsigned char size;
    PACKET_TYPE type;
};

//정화주사기 계산 후
struct S2C_PuriSyringResult
{
    unsigned char size;
    PACKET_TYPE type;
    std::uint64_t quantity;
};

struct S2C_LoginResult
{
    unsigned char size;
    PACKET_TYPE type;
    bool success;
};

struct S2C_AvatarInfo
{
    unsigned char size;
    PACKET_TYPE type;

    int playerId;

    float x;
    float y;
    float z;

    float yaw;
    float mutation;
    float moveSpeed;
};

struct S2C_AddObject
{
    unsigned char size;
    PACKET_TYPE type;

    int objectId;
    Kimgane::Shared::World::ObjectType objectType;
    char username[MAX_NAME_LEN];

    float x;
    float y;
    float z;

    float yaw;

    int maxHp; // 0이면 HP바를 사용하지 않음. (현재 타 player)
    int currentHp;
    float mutation; // 플레이어 변이 수치
    float moveSpeed;
};

struct S2C_RemoveObject
{
    unsigned char size;
    PACKET_TYPE type;

    int objectId;
};

struct S2C_MoveObject
{
    unsigned char size;
    PACKET_TYPE type;

    int objectId;

    float x;
    float y;
    float z;
    
    float yaw;
    float mutation; // 플레이어 변이 수치
    float moveSpeed;
};

struct S2C_Rotate
{
    unsigned char size;
    PACKET_TYPE type;

    int objectId;
    float yaw;
};

struct S2C_Damage
{
    unsigned char size;
    PACKET_TYPE type;

    int attackerId;
    int targetId;
    int damage;    // 이번에 실제 적용된 데미지
    int maxHp;
    int currentHp; // 데미지 적용 후 체력
};

struct S2C_OpenItemBoxResult
{
    unsigned char size;
    PACKET_TYPE type;
    int objectId;
    OpenItemBoxStatus status;
    // 실패 시 None/0/0 성공 시 보상과 지급 계산 후 서버의 총 보유 수량
    Kimgane::Shared::Items::ItemId itemId;
    std::uint32_t quantity;
    std::uint64_t totalQuantity;
};

struct C2S_SetChipSlot
{
    unsigned char size;
    PACKET_TYPE type;
    std::uint32_t requestId;
    std::uint8_t slotIndex;
    Kimgane::Shared::Items::ItemId itemId;
};

struct S2C_SetChipSlotResult
{
    unsigned char size;
    PACKET_TYPE type;
    std::uint32_t requestId;
    ChipEquipStatus status;
    Kimgane::Shared::Items::ItemId chips[Kimgane::Shared::Items::CHIP_SLOT_COUNT];
};

enum class EquipTarget : std::uint8_t
{
    Equipment,
    Chip
};

struct C2S_SetEquipped
{
    unsigned char size;
    PACKET_TYPE type;
    EquipTarget target;
    std::uint8_t slotIndex; // 장비는 머리~무기 0~3, 칩은 0~2임
    Kimgane::Shared::Items::ItemId itemId; // None이면 해제 요청임
};

struct S2C_SetEquippedResult
{
    unsigned char size;
    PACKET_TYPE type;
    EquipTarget target;
    std::uint8_t slotIndex;
    Kimgane::Shared::Items::ItemId itemId; // 요청한 아이템 ID임
    Kimgane::Shared::Items::EquipStatus status;
};

// 전체 보유 목록에 들어가는 아이템 한 종류의 상태임
struct InventoryItemState
{
    Kimgane::Shared::Items::ItemId itemId; // 아이템 종류 식별용
    std::uint64_t quantity; // 장착 중인 개수를 포함한 총 보유 수량임
};

// 로그인 직후 본인에게 보내는 인벤토리 전체 상태임
// 수량 0인 아이템도 포함함. 클라는 기존 수량에 더하지 말고 받은 값으로 교체하면 됨
struct S2C_InventoryState
{
    unsigned char size;
    PACKET_TYPE type;
    InventoryItemState items[8]; // 현재 정의된 8종의 ID와 보유 수량임
    // 머리·상체·하체·무기 순서로 장착된 ID임. 빈 슬롯은 None임
    Kimgane::Shared::Items::ItemId equipment[Kimgane::Shared::Items::EQUIPMENT_SLOT_COUNT];
    // 칩 슬롯 1~3에 장착된 ID임. 빈 슬롯은 None임
    Kimgane::Shared::Items::ItemId chips[Kimgane::Shared::Items::CHIP_SLOT_COUNT];
};

// 수신 버퍼와 1바이트 크기 필드에 담을 수 있는지 확인함
static_assert(sizeof(S2C_InventoryState) <= BUF_SIZE);
static_assert(sizeof(S2C_InventoryState) <= 255);

// 방벽 전개·해제 및 전개 중 방향 갱신 요청. 플레이어는 접속 세션으로 식별함.
struct C2S_SetBarrierState
{
    unsigned char size;
    PACKET_TYPE type;

    bool isActive;
    float yaw; // 방벽이 바라보는 수평 방향 (라디안). 캐릭터 회전과 별개임.
};

// 해당 플레이어의 방벽 상태. 위치는 기존 플레이어 위치 동기화를 사용함.
struct S2C_BarrierState
{
    unsigned char size;
    PACKET_TYPE type;

    int objectId; // 방벽을 전개한 플레이어 ID
    bool isActive;
    float yaw; // 방벽이 바라보는 수평 방향 (라디안)
};

#pragma pack(pop)

