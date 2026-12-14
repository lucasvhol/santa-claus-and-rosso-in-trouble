//! The partner's movement: unreliable presence filtered by sequence and drawn a little in the past,
//! between the two samples around that time (ported from v11's `coop_proto.hpp`).

use std::collections::VecDeque;

/// Presence comes unreliably: anything not newer than the last one is dropped (sequence numbers wrap).
#[derive(Clone, Debug, Default)]
pub struct SeqFilter {
    last: Option<u32>,
}

impl SeqFilter {
    pub fn accept(&mut self, s: u32) -> bool {
        if let Some(last) = self.last {
            if (s.wrapping_sub(last) as i32) <= 0 {
                return false;
            }
        }
        self.last = Some(s);
        true
    }
}

/// A jump of more than 15 m between two samples is a teleport (respawn, travel): no sliding through.
const TELEPORT_SQ: f32 = 15.0 * 15.0;

#[derive(Clone, Debug, Default)]
pub struct Trail {
    pts: VecDeque<(f64, [f32; 3])>,
}

impl Trail {
    pub fn add(&mut self, t: f64, p: [f32; 3]) {
        if matches!(self.pts.back(), Some(&(bt, _)) if t <= bt) {
            return;
        }
        self.pts.push_back((t, p));
        while self.pts.len() > 64 {
            self.pts.pop_front();
        }
    }
    pub fn clear(&mut self) { self.pts.clear(); }
    pub fn is_empty(&self) -> bool { self.pts.is_empty() }

    pub fn at(&self, t: f64) -> Option<[f32; 3]> {
        let first = self.pts.front()?;
        if t <= first.0 {
            return Some(first.1);
        }
        for w in 1..self.pts.len() {
            let (bt, b) = self.pts[w];
            if t > bt {
                continue;
            }
            let (at, a) = self.pts[w - 1];
            let f = ((t - at) / (bt - at).max(1e-6)) as f32;
            let d = [b[0] - a[0], b[1] - a[1], b[2] - a[2]];
            if d[0] * d[0] + d[1] * d[1] + d[2] * d[2] > TELEPORT_SQ {
                return Some(if f < 0.5 { a } else { b });
            }
            return Some([a[0] + d[0] * f, a[1] + d[1] * f, a[2] + d[2] * f]);
        }
        self.pts.back().map(|p| p.1)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn seq_filter() {
        let mut f = SeqFilter::default();
        assert!(f.accept(5) && !f.accept(5) && !f.accept(3) && f.accept(6));
        let mut w = SeqFilter::default();
        w.accept(0xFFFF_FFFE);
        assert!(w.accept(1), "wraps");
    }

    #[test]
    fn trail_interpolates_but_not_through_teleports() {
        let mut t = Trail::default();
        t.add(1.0, [0.0; 3]);
        t.add(1.1, [1.0, 0.0, 0.0]);
        t.add(1.2, [40.0, 0.0, 0.0]);
        t.add(1.15, [9.0, 9.0, 9.0]); // older than the last: ignored
        assert!((t.at(1.05).unwrap()[0] - 0.5).abs() < 1e-4);
        assert_eq!(t.at(1.13).unwrap()[0], 1.0);
        assert_eq!(t.at(1.19).unwrap()[0], 40.0);
        assert_eq!(t.at(5.0).unwrap()[0], 40.0);
        assert_eq!(t.at(0.0).unwrap()[0], 0.0);
        assert!(Trail::default().at(1.0).is_none());
    }
}
