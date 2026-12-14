#pragma once
// v13: the Rust co-op core (crates/coop, src/ffi.rs). Keep these structs in step with ffi.rs;
// scit_coop_abi() checks their sizes at start and co-op stays off if they differ.
// All calls from the game thread. Strings in commands are UTF-8, not NUL-terminated (data/len).
#include <cstdint>

extern "C" {

struct ScVec3 { float x, y, z; };
struct ScWhere { int16_t episode, level; uint8_t hard; };

struct ScFrameIn {
    double now;
    uint64_t my_id;
    ScWhere at;
    uint8_t in_level, in_menus, airborne, at_exit, loopback;
    ScVec3 feet;
    float yaw;
    int32_t lives;          // -1: unknown
    ScVec3 exit_pos;
    uint32_t game_stamp, hard_version;
};

enum : uint8_t { kScPresent = 1, kScCheckpoint = 2, kScCreature = 3, kScExtraLife = 4 };
struct ScElem { uint32_t index; uint8_t kind, had; ScVec3 pos; };

enum : uint32_t {
    kScSend = 1, kScSetPresence = 2, kScAccept = 3, kScClose = 4, kScCollectPresent = 5, kScMarkElement = 6,
    kScSetRespawn = 7, kScStartLevel = 8, kScTeleport = 9, kScSetLives = 10, kScSound = 11, kScNotify = 12, kScLog = 13,
};
struct ScCmd {
    uint32_t kind, index;
    uint64_t peer;
    ScWhere at;
    uint8_t reliable;
    uint32_t bits;
    int32_t value;
    ScVec3 pos;
    float yaw, secs;
    const uint8_t* data;
    uint32_t len;
};

struct ScStatus {
    uint32_t state;          // 0 idle, 1 inviting, 2 joining, 3 connected
    uint8_t leader, partner_known, partner_in_level;
    ScWhere partner_at;
    uint64_t partner;
    ScVec3 partner_pos;
    char name[32];
};

struct ScCoop;
int32_t scit_coop_abi(uint32_t frame, uint32_t elem, uint32_t cmd, uint32_t status);
ScCoop* scit_coop_new();
void scit_coop_free(ScCoop*);
int32_t scit_coop_poisoned(ScCoop*);
void scit_coop_set_level(ScCoop*, ScWhere at, ScVec3 start, const ScElem* elems, uint32_t n);
void scit_coop_clear_level(ScCoop*);
void scit_coop_packet(ScCoop*, const uint8_t* data, uint32_t len);
void scit_coop_invite(ScCoop*, uint64_t id, const char* name);
void scit_coop_join(ScCoop*, uint64_t id, const char* name);
void scit_coop_leave(ScCoop*);
void scit_coop_frame(ScCoop*, const ScFrameIn* in, const uint8_t* flags, uint32_t n);
int32_t scit_coop_next(ScCoop*, ScCmd* out);
void scit_coop_status(ScCoop*, ScStatus* out);
int32_t scit_coop_view(ScCoop*, ScVec3* out);

} // extern "C"
