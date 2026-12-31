//! The notifications being shown. Plain std, so it tests on the PC:
//! `rustc --edition 2024 --test src/notes.rs`.

/// The oldest one goes when there are more.
const MOST: usize = 20;

#[derive(Clone, Debug, PartialEq)]
pub struct Note {
    pub id: u32,
    pub app: String,
    pub summary: String,
    pub body: String,
}

#[derive(Default)]
pub struct Notes {
    /// Newest first.
    list: Vec<Note>,
    last: u32,
    /// Something arrived since the panel was last open.
    pub unseen: bool,
}

/// One line: the panel has no room for more.
fn line(text: &str) -> String {
    text.split_whitespace().collect::<Vec<_>>().join(" ")
}

impl Notes {
    /// `replaces` is 0 for a new one; the id to give back to the sender.
    pub fn add(&mut self, replaces: u32, app: &str, summary: &str, body: &str) -> u32 {
        let id = if replaces != 0 {
            replaces
        } else {
            self.last = self.last.wrapping_add(1).max(1);
            self.last
        };
        self.list.retain(|n| n.id != id);
        self.list.insert(0, Note { id, app: line(app), summary: line(summary), body: line(body) });
        self.list.truncate(MOST);
        self.unseen = true;
        id
    }

    /// False if there is no such notification.
    pub fn remove(&mut self, id: u32) -> bool {
        let before = self.list.len();
        self.list.retain(|n| n.id != id);
        if self.list.is_empty() {
            self.unseen = false;
        }
        self.list.len() != before
    }

    pub fn list(&self) -> &[Note] {
        &self.list
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn newest_first_and_replaced_in_place_of_the_old() {
        let mut n = Notes::default();
        let a = n.add(0, "x", "first", "");
        let b = n.add(0, "x", "second", "two\nlines");
        assert_eq!((a, b), (1, 2));
        assert_eq!(n.list()[0].body, "two lines");
        assert_eq!(n.add(a, "x", "first again", ""), a);
        assert_eq!(n.list().len(), 2);
        assert_eq!(n.list()[0].summary, "first again");
    }

    #[test]
    fn removing_and_the_cap() {
        let mut n = Notes::default();
        for _ in 0..25 {
            n.add(0, "x", "s", "");
        }
        assert_eq!(n.list().len(), MOST);
        assert!(n.remove(25));
        assert!(!n.remove(1));
        for id in 6..25 {
            n.remove(id);
        }
        assert!(n.list().is_empty() && !n.unseen);
    }
}
