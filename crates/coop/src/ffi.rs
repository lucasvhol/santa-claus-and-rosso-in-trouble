//! The C ABI the proxy calls (header: native/net/scit_coop.h; keep both in step, `scit_coop_abi`
//! checks the struct sizes at start). Every entry point catches panics: after one, the core is
//! poisoned and every call does nothing, so co-op stops but the game goes on.

use std::ffi::{c_char, CStr};
use std::panic::{catch_unwind, AssertUnwindSafe};

use crate::core::{Cmd, Core, FrameIn, State};
use crate::proto::{ElemKind, Where};

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct ScVec3 {
    pub x: f32,
    pub y: f32,
    pub z: f32,
}

#[repr(C)]
#[derive(Clone, Copy, Default)]
pub struct ScWhere {
    pub episode: i16,
    pub level: i16,
    pub hard: u8,
}

#[repr(C)]
pub struct ScFrameIn {
    pub now: f64,
    pub my_id: u64,
    pub at: ScWhere,
    pub in_level: u8,
    pub in_menus: u8,
    pub airborne: u8,
    pub at_exit: u8,
    pub loopback: u8,
    pub feet: ScVec3,
    pub yaw: f32,
    pub lives: i32,
    pub exit_pos: ScVec3,
    pub game_stamp: u32,
    pub hard_version: u32,
    /// v14: my Santa's packed pose this frame (null / 0: none).
    pub pose: *const u8,
    pub pose_len: u32,
}

#[repr(C)]
pub struct ScElem {
    pub index: u32,
    pub kind: u8,
    pub had: u8,
    pub pos: ScVec3,
}

pub const CMD_SEND: u32 = 1;
pub const CMD_SET_PRESENCE: u32 = 2;
pub const CMD_ACCEPT: u32 = 3;
pub const CMD_CLOSE: u32 = 4;
pub const CMD_COLLECT_PRESENT: u32 = 5;
pub const CMD_MARK_ELEMENT: u32 = 6;
pub const CMD_SET_RESPAWN: u32 = 7;
pub const CMD_START_LEVEL: u32 = 8;
pub const CMD_TELEPORT: u32 = 9;
pub const CMD_SET_LIVES: u32 = 10;
pub const CMD_SOUND: u32 = 11;
pub const CMD_NOTIFY: u32 = 12;
pub const CMD_LOG: u32 = 13;
pub const CMD_WHO_IS: u32 = 14;

/// One command. `data` / `len`: the bytes to send, or UTF-8 text (presence, notice, log, sound
/// name), not NUL-terminated; valid until the next `scit_coop_next` call.
#[repr(C)]
pub struct ScCmd {
    pub kind: u32,
    pub index: u32,
    pub peer: u64,
    pub at: ScWhere,
    pub reliable: u8,
    pub bits: u32,
    pub value: i32,
    pub pos: ScVec3,
    pub yaw: f32,
    pub secs: f32,
    pub data: *const u8,
    pub len: u32,
}

#[repr(C)]
pub struct ScStatus {
    pub state: u32,
    pub leader: u8,
    pub partner_known: u8,
    pub partner_in_level: u8,
    pub partner_at: ScWhere,
    pub partner: u64,
    pub partner_pos: ScVec3,
    /// NUL-terminated, the game font's letters only.
    pub name: [c_char; 32],
}

/// v14: the partner now: place, facing and the two poses to blend (valid until the next frame call).
#[repr(C)]
pub struct ScPartner {
    pub pos: ScVec3,
    pub yaw: f32,
    pub f: f32,
    pub pose_a: *const u8,
    pub pose_a_len: u32,
    pub pose_b: *const u8,
    pub pose_b_len: u32,
}

pub struct Handle {
    core: Core,
    data: Vec<u8>,
    pose_a: Vec<u8>,
    pose_b: Vec<u8>,
    poisoned: bool,
}

fn w(a: ScWhere) -> Where { Where { episode: a.episode, level: a.level, hard: a.hard } }
fn sw(a: Where) -> ScWhere { ScWhere { episode: a.episode, level: a.level, hard: a.hard } }
fn v(a: ScVec3) -> [f32; 3] { [a.x, a.y, a.z] }
fn sv(a: [f32; 3]) -> ScVec3 { ScVec3 { x: a[0], y: a[1], z: a[2] } }

/// Runs `f` on a live handle; nothing after a panic.
fn with<R>(h: *mut Handle, none: R, f: impl FnOnce(&mut Handle) -> R) -> R {
    if h.is_null() {
        return none;
    }
    // SAFETY: the proxy passes back the pointer scit_coop_new gave it, from one thread.
    let h = unsafe { &mut *h };
    if h.poisoned {
        return none;
    }
    match catch_unwind(AssertUnwindSafe(|| f(h))) {
        Ok(r) => r,
        Err(_) => {
            h.poisoned = true;
            none
        }
    }
}

unsafe fn text(p: *const c_char) -> String {
    if p.is_null() {
        String::new()
    } else {
        CStr::from_ptr(p).to_string_lossy().into_owned()
    }
}

/// 1 when the proxy's structs are the ones this library was built with.
#[no_mangle]
pub extern "C" fn scit_coop_abi(frame: u32, elem: u32, cmd: u32, status: u32, partner: u32) -> i32 {
    use std::mem::size_of;
    (partner as usize == size_of::<ScPartner>()
        && frame as usize == size_of::<ScFrameIn>()
        && elem as usize == size_of::<ScElem>()
        && cmd as usize == size_of::<ScCmd>()
        && status as usize == size_of::<ScStatus>()) as i32
}

#[no_mangle]
pub extern "C" fn scit_coop_new() -> *mut Handle {
    catch_unwind(|| Box::into_raw(Box::new(Handle { core: Core::new(), data: Vec::new(), pose_a: Vec::new(), pose_b: Vec::new(), poisoned: false })))
        .unwrap_or(std::ptr::null_mut())
}

/// # Safety
/// `h` from `scit_coop_new`, not used afterwards.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_free(h: *mut Handle) {
    if !h.is_null() {
        let _ = catch_unwind(AssertUnwindSafe(|| drop(Box::from_raw(h))));
    }
}

/// 1 if a panic stopped co-op.
#[no_mangle]
pub extern "C" fn scit_coop_poisoned(h: *mut Handle) -> i32 {
    if h.is_null() {
        return 1;
    }
    // SAFETY: see `with`.
    unsafe { (*h).poisoned as i32 }
}

/// # Safety
/// `elems` points to `n` elements (or `n` is 0).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_set_level(h: *mut Handle, at: ScWhere, start: ScVec3, elems: *const ScElem, n: u32) {
    let list: Vec<(u32, ElemKind, [f32; 3], bool)> = if elems.is_null() || n == 0 {
        Vec::new()
    } else {
        std::slice::from_raw_parts(elems, n as usize)
            .iter()
            .filter_map(|e| Some((e.index, ElemKind::from_u8(e.kind)?, v(e.pos), e.had != 0)))
            .collect()
    };
    with(h, (), |h| h.core.set_level(w(at), v(start), &list));
}

#[no_mangle]
pub extern "C" fn scit_coop_clear_level(h: *mut Handle) {
    with(h, (), |h| h.core.clear_level());
}

/// # Safety
/// `data` points to `len` bytes.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_packet(h: *mut Handle, data: *const u8, len: u32) {
    if data.is_null() || len == 0 || len > 4096 {
        return;
    }
    let bytes = std::slice::from_raw_parts(data, len as usize);
    with(h, (), |h| h.core.packet(bytes));
}

/// # Safety
/// `name` is NUL-terminated UTF-8 (or null).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_invite(h: *mut Handle, id: u64, name: *const c_char) {
    let name = text(name);
    with(h, (), |h| h.core.invite(id, &name));
}

/// # Safety
/// As `scit_coop_invite`.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_join(h: *mut Handle, id: u64, name: *const c_char) {
    let name = text(name);
    with(h, (), |h| h.core.join(id, &name));
}

/// v16: may friends join me through Steam while I play alone (default yes).
#[no_mangle]
pub extern "C" fn scit_coop_set_open(h: *mut Handle, open: u8) {
    with(h, (), |h| h.core.set_open(open != 0));
}

/// # Safety
/// `name` is NUL-terminated UTF-8 (or null).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_set_name(h: *mut Handle, id: u64, name: *const c_char) {
    let name = text(name);
    with(h, (), |h| h.core.set_name(id, &name));
}

#[no_mangle]
pub extern "C" fn scit_coop_leave(h: *mut Handle) {
    with(h, (), |h| h.core.leave());
}

/// # Safety
/// `inp` valid; `flags` points to `n` bytes (bit 0 of each element given to set_level, in order).
#[no_mangle]
pub unsafe extern "C" fn scit_coop_frame(h: *mut Handle, inp: *const ScFrameIn, flags: *const u8, n: u32) {
    if inp.is_null() {
        return;
    }
    let i = &*inp;
    let fin = FrameIn {
        now: i.now,
        my_id: i.my_id,
        at: w(i.at),
        in_level: i.in_level != 0,
        in_menus: i.in_menus != 0,
        feet: v(i.feet),
        yaw: i.yaw,
        airborne: i.airborne != 0,
        lives: i.lives,
        at_exit: i.at_exit != 0,
        exit_pos: v(i.exit_pos),
        game_stamp: i.game_stamp,
        hard_version: i.hard_version,
        loopback: i.loopback != 0,
        pose: if i.pose.is_null() || i.pose_len == 0 || i.pose_len as usize > crate::proto::MAX_POSE {
            Vec::new()
        } else {
            std::slice::from_raw_parts(i.pose, i.pose_len as usize).to_vec()
        },
    };
    let fl: &[u8] = if flags.is_null() || n == 0 { &[] } else { std::slice::from_raw_parts(flags, n as usize) };
    with(h, (), |h| h.core.frame(&fin, fl));
}

/// The next command into `out`: 1, or 0 when there are none left.
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_next(h: *mut Handle, out: *mut ScCmd) -> i32 {
    if out.is_null() {
        return 0;
    }
    let got = with(h, None, |h| {
        let cmd = h.core.next_cmd()?;
        let mut c = ScCmd {
            kind: 0,
            index: 0,
            peer: 0,
            at: ScWhere::default(),
            reliable: 0,
            bits: 0,
            value: 0,
            pos: ScVec3::default(),
            yaw: 0.0,
            secs: 0.0,
            data: std::ptr::null(),
            len: 0,
        };
        h.data.clear();
        match cmd {
            Cmd::Send { to, reliable, data } => {
                c.kind = CMD_SEND;
                c.peer = to;
                c.reliable = reliable as u8;
                h.data = data;
            }
            Cmd::SetPresence(s) => {
                c.kind = CMD_SET_PRESENCE;
                h.data = s.into_bytes();
            }
            Cmd::Accept(id) => {
                c.kind = CMD_ACCEPT;
                c.peer = id;
            }
            Cmd::Close(id) => {
                c.kind = CMD_CLOSE;
                c.peer = id;
            }
            Cmd::CollectPresent { index } => {
                c.kind = CMD_COLLECT_PRESENT;
                c.index = index;
            }
            Cmd::MarkElement { index, bits } => {
                c.kind = CMD_MARK_ELEMENT;
                c.index = index;
                c.bits = bits;
            }
            Cmd::SetRespawn { pos, yaw } => {
                c.kind = CMD_SET_RESPAWN;
                c.pos = sv(pos);
                c.yaw = yaw;
            }
            Cmd::StartLevel { at } => {
                c.kind = CMD_START_LEVEL;
                c.at = sw(at);
            }
            Cmd::Teleport { pos } => {
                c.kind = CMD_TELEPORT;
                c.pos = sv(pos);
            }
            Cmd::SetLives(n) => {
                c.kind = CMD_SET_LIVES;
                c.value = n;
            }
            Cmd::Sound { name, pos } => {
                c.kind = CMD_SOUND;
                c.pos = sv(pos);
                h.data = name.as_bytes().to_vec();
            }
            Cmd::Notify { text, secs } => {
                c.kind = CMD_NOTIFY;
                c.secs = secs;
                h.data = text.into_bytes();
            }
            Cmd::WhoIs { id } => {
                c.kind = CMD_WHO_IS;
                c.peer = id;
            }
            Cmd::Log(s) => {
                c.kind = CMD_LOG;
                h.data = s.into_bytes();
            }
        }
        c.data = h.data.as_ptr();
        c.len = h.data.len() as u32;
        Some(c)
    });
    match got {
        Some(c) => {
            *out = c;
            1
        }
        None => 0,
    }
}

/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_status(h: *mut Handle, out: *mut ScStatus) {
    if out.is_null() {
        return;
    }
    let mut s = ScStatus {
        state: State::Idle as u32,
        leader: 0,
        partner_known: 0,
        partner_in_level: 0,
        partner_at: ScWhere::default(),
        partner: 0,
        partner_pos: ScVec3::default(),
        name: [0; 32],
    };
    with(h, (), |h| {
        let st = h.core.status();
        s.state = st.state as u32;
        s.leader = st.leader as u8;
        s.partner = st.partner;
        for (d, b) in s.name.iter_mut().zip(st.name.bytes().take(31)) {
            *d = b as c_char;
        }
        if let Some(p) = st.presence {
            s.partner_known = 1;
            s.partner_in_level = p.in_level as u8;
            s.partner_at = sw(p.at);
            s.partner_pos = sv(p.pos);
        }
    });
    *out = s;
}

/// Where to draw the partner now: 1 and `out`, or 0 (not in my level, nothing heard yet).
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_view(h: *mut Handle, out: *mut ScVec3) -> i32 {
    if out.is_null() {
        return 0;
    }
    match with(h, None, |h| h.core.view()) {
        Some(p) => {
            *out = sv(p);
            1
        }
        None => 0,
    }
}

/// The partner now, drawn a little in the past: 1 and `out`, or 0 (not in my level, nothing heard yet).
///
/// # Safety
/// `out` valid.
#[no_mangle]
pub unsafe extern "C" fn scit_coop_partner(h: *mut Handle, out: *mut ScPartner) -> i32 {
    if out.is_null() {
        return 0;
    }
    let got = with(h, None, |h| {
        let a = h.core.partner_at()?;
        let (pos, yaw, f) = (a.pos, a.yaw, a.f);
        let (pa, pb) = (a.pose_a.to_vec(), a.pose_b.to_vec());
        h.pose_a = pa;
        h.pose_b = pb;
        Some(ScPartner {
            pos: sv(pos),
            yaw,
            f,
            pose_a: h.pose_a.as_ptr(),
            pose_a_len: h.pose_a.len() as u32,
            pose_b: h.pose_b.as_ptr(),
            pose_b_len: h.pose_b.len() as u32,
        })
    });
    match got {
        Some(p) => {
            *out = p;
            1
        }
        None => 0,
    }
}
