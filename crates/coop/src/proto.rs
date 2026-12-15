//! Wire format, protocol 4 (v18: the Team style; v14: Presence carries Santa's pose). Little-endian, packed by hand:
//!
//! ```text
//! header      "SCCO" u8 protocol u8 kind u64 sender
//! Hello       u32 game stamp, u32 hard version, u32 rules version, u8 leader, u8 reply
//! Presence    u32 seq, where, u8 in level, f32 x y z yaw, u8 airborne,
//!             u8 flags (1 in a bubble, 2 dying), u8 bubbles used, u16 n, u8 pose[n]
//!             (pose: native/anim/santa_skin EncodePose, empty when not drawn)
//! Element     u8 kind, where, u32 element index, f32 x y z yaw
//!             (present / creature / extra life: the element's place; checkpoint: where the sender stood)
//! LifeDelta   i8 delta                (partner -> leader: my lives changed by this much)
//! LifeCount   i16 count               (leader -> partner: the shared pool)
//! LevelEnd    where, f32 x y z        (the exit the sender reached)
//! Bye         (nothing)
//! Rules       u8 bits, u8 bubble, u8 limit   (leader -> partner: team.rs Rules)
//! Free        where, f32 x y z yaw           (I touched your bubble; come out here)
//! BothDown    where                          (the team's last one fell)
//! Bounce      where                          (I bounced off your head)
//! where       = i16 episode, i16 level, u8 hard chapter
//! ```

pub const PROTOCOL: u8 = 4;
/// Largest pose accepted (48 bones x 16 bytes + 2 fit easily).
pub const MAX_POSE: usize = 1100;
/// Bumped whenever the co-op rules change in a way both sides must agree on.
pub const RULES_VERSION: u32 = 2;
const MAGIC: &[u8; 4] = b"SCCO";

use crate::team::Rules;

/// A level, the same on both PCs (episode 0 = not in a level).
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Where {
    pub episode: i16,
    pub level: i16,
    /// Episode 6: the Hard chapter in the slot (0: none, i.e. a Random level).
    pub hard: u8,
}

/// The level elements co-op shares.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum ElemKind {
    Present = 1,
    Checkpoint = 2,
    Creature = 3,
    ExtraLife = 4,
}

impl ElemKind {
    pub fn from_u8(v: u8) -> Option<ElemKind> {
        match v {
            1 => Some(ElemKind::Present),
            2 => Some(ElemKind::Checkpoint),
            3 => Some(ElemKind::Creature),
            4 => Some(ElemKind::ExtraLife),
            _ => None,
        }
    }
}

#[derive(Clone, Debug, PartialEq)]
pub enum Body {
    Hello { game_stamp: u32, hard_version: u32, rules_version: u32, leader: bool, reply: bool },
    Presence { seq: u32, at: Where, in_level: bool, pos: [f32; 3], yaw: f32, airborne: bool, down: bool, dying: bool, used: u8, pose: Vec<u8> },
    Element { kind: ElemKind, at: Where, index: u32, pos: [f32; 3], yaw: f32 },
    LifeDelta { delta: i8 },
    LifeCount { count: i16 },
    LevelEnd { at: Where, pos: [f32; 3] },
    Bye,
    Rules(Rules),
    Free { at: Where, pos: [f32; 3], yaw: f32 },
    BothDown { at: Where },
    Bounce { at: Where },
}

#[derive(Clone, Debug, PartialEq)]
pub struct Message {
    pub sender: u64,
    pub body: Body,
}

impl Body {
    fn kind_byte(&self) -> u8 {
        match self {
            Body::Hello { .. } => 1,
            Body::Presence { .. } => 2,
            Body::Element { .. } => 3,
            Body::LifeDelta { .. } => 4,
            Body::LifeCount { .. } => 5,
            Body::LevelEnd { .. } => 6,
            Body::Bye => 7,
            Body::Rules(_) => 8,
            Body::Free { .. } => 9,
            Body::BothDown { .. } => 10,
            Body::Bounce { .. } => 11,
        }
    }
    /// Presence goes unreliably (the next one replaces it); everything else must arrive.
    pub fn reliable(&self) -> bool {
        !matches!(self, Body::Presence { .. })
    }
}

struct W(Vec<u8>);
impl W {
    fn u8(&mut self, v: u8) { self.0.push(v); }
    fn i8(&mut self, v: i8) { self.0.push(v as u8); }
    fn i16(&mut self, v: i16) { self.0.extend_from_slice(&v.to_le_bytes()); }
    fn u32(&mut self, v: u32) { self.0.extend_from_slice(&v.to_le_bytes()); }
    fn u64(&mut self, v: u64) { self.0.extend_from_slice(&v.to_le_bytes()); }
    fn f32(&mut self, v: f32) { self.0.extend_from_slice(&v.to_le_bytes()); }
    fn flag(&mut self, v: bool) { self.u8(v as u8); }
    fn at(&mut self, w: Where) { self.i16(w.episode); self.i16(w.level); self.u8(w.hard); }
    fn v3(&mut self, p: [f32; 3]) { self.f32(p[0]); self.f32(p[1]); self.f32(p[2]); }
}

struct R<'a> {
    s: &'a [u8],
    at: usize,
}
impl<'a> R<'a> {
    fn take<const N: usize>(&mut self) -> Option<[u8; N]> {
        let b = self.s.get(self.at..self.at + N)?;
        self.at += N;
        b.try_into().ok()
    }
    fn u8(&mut self) -> Option<u8> { Some(self.take::<1>()?[0]) }
    fn i8(&mut self) -> Option<i8> { Some(self.u8()? as i8) }
    fn i16(&mut self) -> Option<i16> { Some(i16::from_le_bytes(self.take()?)) }
    fn u32(&mut self) -> Option<u32> { Some(u32::from_le_bytes(self.take()?)) }
    fn u64(&mut self) -> Option<u64> { Some(u64::from_le_bytes(self.take()?)) }
    fn f32(&mut self) -> Option<f32> {
        let v = f32::from_le_bytes(self.take()?);
        v.is_finite().then_some(v)
    }
    fn flag(&mut self) -> Option<bool> { Some(self.u8()? != 0) }
    fn at(&mut self) -> Option<Where> { Some(Where { episode: self.i16()?, level: self.i16()?, hard: self.u8()? }) }
    fn v3(&mut self) -> Option<[f32; 3]> { Some([self.f32()?, self.f32()?, self.f32()?]) }
}

pub fn encode(m: &Message) -> Vec<u8> {
    let mut w = W(Vec::with_capacity(48));
    w.0.extend_from_slice(MAGIC);
    w.u8(PROTOCOL);
    w.u8(m.body.kind_byte());
    w.u64(m.sender);
    match &m.body {
        Body::Hello { game_stamp, hard_version, rules_version, leader, reply } => {
            w.u32(*game_stamp);
            w.u32(*hard_version);
            w.u32(*rules_version);
            w.flag(*leader);
            w.flag(*reply);
        }
        Body::Presence { seq, at, in_level, pos, yaw, airborne, down, dying, used, pose } => {
            w.u32(*seq);
            w.at(*at);
            w.flag(*in_level);
            w.v3(*pos);
            w.f32(*yaw);
            w.flag(*airborne);
            w.u8(*down as u8 | (*dying as u8) << 1);
            w.u8(*used);
            let n = pose.len().min(MAX_POSE);
            w.0.extend_from_slice(&(n as u16).to_le_bytes());
            w.0.extend_from_slice(&pose[..n]);
        }
        Body::Element { kind, at, index, pos, yaw } => {
            w.u8(*kind as u8);
            w.at(*at);
            w.u32(*index);
            w.v3(*pos);
            w.f32(*yaw);
        }
        Body::LifeDelta { delta } => w.i8(*delta),
        Body::LifeCount { count } => w.i16(*count),
        Body::LevelEnd { at, pos } => {
            w.at(*at);
            w.v3(*pos);
        }
        Body::Bye => {}
        Body::Rules(r) => {
            w.u8(r.bits());
            w.u8(r.bubble);
            w.u8(r.limit);
        }
        Body::Free { at, pos, yaw } => {
            w.at(*at);
            w.v3(*pos);
            w.f32(*yaw);
        }
        Body::BothDown { at } | Body::Bounce { at } => w.at(*at),
    }
    w.0
}

/// `None` for anything that isn't a whole message of this protocol (other protocol, cut short, trailing
/// bytes, unknown kind, a non-finite float).
pub fn decode(s: &[u8]) -> Option<Message> {
    if s.len() < 14 || &s[..4] != MAGIC {
        return None;
    }
    let mut r = R { s, at: 4 };
    if r.u8()? != PROTOCOL {
        return None;
    }
    let kind = r.u8()?;
    let sender = r.u64()?;
    let body = match kind {
        1 => Body::Hello {
            game_stamp: r.u32()?,
            hard_version: r.u32()?,
            rules_version: r.u32()?,
            leader: r.flag()?,
            reply: r.flag()?,
        },
        2 => {
            let (seq, at, in_level, pos, yaw, airborne) = (r.u32()?, r.at()?, r.flag()?, r.v3()?, r.f32()?, r.flag()?);
            let (flags, used) = (r.u8()?, r.u8()?);
            let n = u16::from_le_bytes(r.take()?) as usize;
            if n > MAX_POSE {
                return None;
            }
            let pose = r.s.get(r.at..r.at + n)?.to_vec();
            r.at += n;
            Body::Presence { seq, at, in_level, pos, yaw, airborne, down: flags & 1 != 0, dying: flags & 2 != 0, used, pose }
        }
        3 => Body::Element { kind: ElemKind::from_u8(r.u8()?)?, at: r.at()?, index: r.u32()?, pos: r.v3()?, yaw: r.f32()? },
        4 => Body::LifeDelta { delta: r.i8()? },
        5 => Body::LifeCount { count: r.i16()? },
        6 => Body::LevelEnd { at: r.at()?, pos: r.v3()? },
        7 => Body::Bye,
        8 => Body::Rules(Rules::from_wire(r.u8()?, r.u8()?, r.u8()?)?),
        9 => Body::Free { at: r.at()?, pos: r.v3()?, yaw: r.f32()? },
        10 => Body::BothDown { at: r.at()? },
        11 => Body::Bounce { at: r.at()? },
        _ => return None,
    };
    if r.at != s.len() {
        return None;
    }
    Some(Message { sender, body })
}

/// Why two games can't play together (`None`: they can).
pub fn incompatible(mine: (u32, u32, u32), theirs: (u32, u32, u32)) -> Option<&'static str> {
    if mine.0 != theirs.0 {
        Some("different game version")
    } else if mine.1 != theirs.1 || mine.2 != theirs.2 {
        Some("different mod version")
    } else {
        None
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn round(b: Body) {
        let m = Message { sender: 76561198000000001, body: b };
        assert_eq!(decode(&encode(&m)), Some(m));
    }

    #[test]
    fn every_kind_round_trips() {
        let at = Where { episode: 6, level: 3, hard: 2 };
        round(Body::Hello { game_stamp: 1688678198, hard_version: 2, rules_version: 1, leader: true, reply: false });
        round(Body::Presence { seq: 42, at, in_level: true, pos: [1.5, -2.0, 300.25], yaw: 91.0, airborne: true, down: true, dying: false, used: 2, pose: vec![] });
        round(Body::Presence { seq: 43, at, in_level: true, pos: [0.0; 3], yaw: 0.0, airborne: false, down: false, dying: true, used: 0, pose: (0..=255).collect() });
        round(Body::Element { kind: ElemKind::Checkpoint, at, index: 1234, pos: [3.0, 4.0, 5.0], yaw: 6.0 });
        round(Body::Element { kind: ElemKind::Creature, at, index: 7, pos: [0.0; 3], yaw: 0.0 });
        round(Body::LifeDelta { delta: -1 });
        round(Body::LifeCount { count: 12 });
        round(Body::LevelEnd { at, pos: [9.0, 8.0, 7.0] });
        round(Body::Bye);
        round(Body::Rules(Rules { team: true, bubble: 2, exit: false, ..Rules::default() }));
        round(Body::Free { at, pos: [1.0, 2.0, 3.0], yaw: 45.0 });
        round(Body::BothDown { at });
        round(Body::Bounce { at });
    }

    #[test]
    fn bad_packets_are_refused() {
        let m = Message { sender: 7, body: Body::Element { kind: ElemKind::Present, at: Where::default(), index: 1, pos: [1.0; 3], yaw: 0.0 } };
        let good = encode(&m);
        assert!(decode(&good[..good.len() - 2]).is_none(), "cut short");
        let mut longer = good.clone();
        longer.push(0);
        assert!(decode(&longer).is_none(), "trailing bytes");
        let mut other = good.clone();
        other[4] = 1;
        assert!(decode(&other).is_none(), "protocol 1 (v11)");
        let mut v13 = good.clone();
        v13[4] = 2;
        assert!(decode(&v13).is_none(), "protocol 2 (v13)");
        let mut kind = good.clone();
        kind[14] = 9;
        assert!(decode(&kind).is_none(), "unknown element kind");
        let mut nan = good.clone();
        let n = nan.len();
        nan[n - 4..].copy_from_slice(&f32::NAN.to_le_bytes());
        assert!(decode(&nan).is_none(), "NaN");
        assert!(decode(b"hello").is_none());
        assert!(decode(b"").is_none());
    }

    #[test]
    fn compatibility() {
        assert_eq!(incompatible((1, 2, 1), (1, 2, 1)), None);
        assert_eq!(incompatible((1, 2, 1), (1, 3, 1)), Some("different mod version"));
        assert_eq!(incompatible((1, 2, 1), (1, 2, 2)), Some("different mod version"));
        assert_eq!(incompatible((1, 2, 1), (5, 2, 1)), Some("different game version"));
    }
}
