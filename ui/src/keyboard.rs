//! The on-screen keyboard: where the keys are and what they send. No drawing and
//! no dependencies, so it can be tested on any machine: rustc --test src/keyboard.rs
//! Coordinates are physical pixels from the keyboard's top left corner.

/// Height of the keyboard; a multiple of the app scale. The rows use 816 px, the
/// rest stays free for the home gesture.
pub const HEIGHT: i32 = 900;
pub const ROW: i32 = 136;
/// A tenth of the 1080 px width.
const UNIT: i32 = 108;

/// evdev key codes on a US layout.
pub const CTRL: u32 = 29;
pub const SHIFT: u32 = 42;

#[derive(Clone, Copy, PartialEq, Debug)]
pub enum Kind {
    Send,
    Shift,
    Ctrl,
    Page,
}

#[derive(Clone, Debug)]
pub struct Key {
    pub x: i32,
    pub y: i32,
    pub w: i32,
    pub label: String,
    pub kind: Kind,
    pub code: u32,
    /// The character needs Shift held.
    pub shift: bool,
}

/// What a tap sends to the app: a key, with the modifiers to hold around it.
#[derive(Clone, Copy, PartialEq, Debug)]
pub struct Stroke {
    pub code: u32,
    pub shift: bool,
    pub ctrl: bool,
}

/// Sticky keys apply to the next key only.
#[derive(Default)]
pub struct Keyboard {
    pub shift: bool,
    pub ctrl: bool,
    pub symbols: bool,
}

impl Keyboard {
    pub fn keys(&self) -> Vec<Key> {
        let mut out = Vec::new();
        // a row from the left; widths in half units
        let mut row = |n: i32, start: i32, keys: &[(&str, i32, Kind, u32, bool)]| {
            let mut x = start * UNIT / 2;
            for &(label, halves, kind, code, shift) in keys {
                let w = halves * UNIT / 2;
                out.push(Key { x, y: n * ROW, w, label: label.into(), kind, code, shift });
                x += w;
            }
        };
        let send = |label: &'static str, code: u32| (label, 2, Kind::Send, code, false);
        let up = |label: &'static str, code: u32| (label, 2, Kind::Send, code, true);
        row(0, 0, &[
            send("Esc", 1), send("Tab", 15), ("Ctrl", 2, Kind::Ctrl, CTRL, false),
            up("|", 43), send("/", 53), send("-", 12),
            send("←", 105), send("↓", 108), send("↑", 103), send("→", 106),
        ]);
        let digits = ["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"];
        row(1, 0, &std::array::from_fn::<_, 10, _>(|i| send(digits[i], 2 + i as u32)));
        let del = ("Del", 3, Kind::Send, 14, false);
        if self.symbols {
            row(2, 0, &[
                up("!", 2), up("@", 3), up("#", 4), up("$", 5), up("%", 6),
                up("^", 7), up("&", 8), up("*", 9), up("(", 10), up(")", 11),
            ]);
            row(3, 1, &[
                up("~", 41), send("`", 41), up("_", 12), send("=", 13), up("+", 13),
                up("{", 26), up("}", 27), send("[", 26), send("]", 27),
            ]);
            row(4, 0, &[
                ("\\", 3, Kind::Send, 43, false), up(":", 39), send(";", 39), send("'", 40),
                up("\"", 40), up("<", 51), up(">", 52), up("?", 53), del,
            ]);
        } else {
            let letters = |s: &'static str, first: u32| -> Vec<(String, u32)> {
                s.chars().zip(first..).map(|(c, code)| (c.to_string(), code)).collect()
            };
            let (top, home, bottom) = (letters("qwertyuiop", 16), letters("asdfghjkl", 30), letters("zxcvbnm", 44));
            let cap = |v: &[(String, u32)]| -> Vec<(String, u32)> {
                v.iter().map(|(l, c)| (if self.shift { l.to_uppercase() } else { l.clone() }, *c)).collect()
            };
            let (top, home, bottom) = (cap(&top), cap(&home), cap(&bottom));
            row(2, 0, &plain(&top));
            row(3, 1, &plain(&home));
            let mut last = vec![("Shift", 3, Kind::Shift, SHIFT, false)];
            let middle = plain(&bottom);
            last.extend(middle);
            last.push(del);
            row(4, 0, &last);
        }
        let page = if self.symbols { "abc" } else { "#+=" };
        row(5, 0, &[
            (page, 3, Kind::Page, 0, false), send(",", 51), ("space", 10, Kind::Send, 57, false),
            send(".", 52), ("Enter", 3, Kind::Send, 28, false),
        ]);
        out
    }

    /// A finger went down at `(x, y)`: the key there, and what to send, if anything.
    pub fn press(&mut self, x: i32, y: i32) -> Option<(Key, Option<Stroke>)> {
        let key = self.keys().into_iter().find(|k| x >= k.x && x < k.x + k.w && y >= k.y && y < k.y + ROW)?;
        let stroke = match key.kind {
            Kind::Shift => {
                self.shift = !self.shift;
                None
            }
            Kind::Ctrl => {
                self.ctrl = !self.ctrl;
                None
            }
            Kind::Page => {
                self.symbols = !self.symbols;
                None
            }
            Kind::Send => {
                let stroke = Stroke { code: key.code, shift: key.shift || self.shift, ctrl: self.ctrl };
                self.shift = false;
                self.ctrl = false;
                Some(stroke)
            }
        };
        Some((key, stroke))
    }
}

fn plain(v: &[(String, u32)]) -> Vec<(&str, i32, Kind, u32, bool)> {
    v.iter().map(|(l, c)| (l.as_str(), 2, Kind::Send, *c, false)).collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    fn tap(kb: &mut Keyboard, label: &str) -> Option<Stroke> {
        let k = kb.keys().into_iter().find(|k| k.label == label).unwrap_or_else(|| panic!("no key {label}"));
        kb.press(k.x + k.w / 2, k.y + ROW / 2).expect("miss").1
    }

    #[test]
    fn every_printable_ascii_character_has_a_key() {
        let mut kb = Keyboard::default();
        let mut labels: Vec<String> = kb.keys().iter().map(|k| k.label.clone()).collect();
        kb.symbols = true;
        labels.extend(kb.keys().iter().map(|k| k.label.clone()));
        for c in '!'..='~' {
            let want = c.to_ascii_lowercase().to_string(); // capitals come from Shift
            assert!(labels.contains(&want), "missing {c}");
        }
    }

    #[test]
    fn keys_stay_on_screen_and_never_overlap() {
        for symbols in [false, true] {
            let kb = Keyboard { symbols, ..Default::default() };
            let keys = kb.keys();
            for (i, a) in keys.iter().enumerate() {
                assert!(a.x >= 0 && a.x + a.w <= 1080 && a.y + ROW <= HEIGHT - 80, "{}", a.label);
                for b in &keys[i + 1..] {
                    assert!(a.y != b.y || a.x + a.w <= b.x || b.x + b.w <= a.x, "{} {}", a.label, b.label);
                }
            }
        }
    }

    #[test]
    fn shift_and_ctrl_apply_to_one_key() {
        let mut kb = Keyboard::default();
        assert_eq!(tap(&mut kb, "Shift"), None);
        assert_eq!(tap(&mut kb, "A"), Some(Stroke { code: 30, shift: true, ctrl: false }));
        assert_eq!(tap(&mut kb, "a"), Some(Stroke { code: 30, shift: false, ctrl: false }));
        assert_eq!(tap(&mut kb, "Ctrl"), None);
        assert_eq!(tap(&mut kb, "c"), Some(Stroke { code: 46, shift: false, ctrl: true }));
        assert!(!kb.ctrl);
    }

    #[test]
    fn symbols_page_shifts_by_itself() {
        let mut kb = Keyboard::default();
        tap(&mut kb, "#+=");
        assert_eq!(tap(&mut kb, "_"), Some(Stroke { code: 12, shift: true, ctrl: false }));
        tap(&mut kb, "abc");
        assert!(!kb.symbols);
    }

    #[test]
    fn the_gap_below_the_rows_is_not_a_key() {
        assert!(Keyboard::default().press(540, 6 * ROW + 1).is_none());
    }
}
