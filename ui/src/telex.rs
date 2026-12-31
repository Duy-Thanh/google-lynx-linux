//! Vietnamese Telex for the on-screen keyboard. It follows the word being typed
//! and says how to change what the application shows: so many characters back,
//! then these. No dependencies: `rustc --edition 2024 --test src/telex.rs`.

/// Every vowel with its six tones: none, sắc, huyền, hỏi, ngã, nặng.
const VOWELS: [&str; 12] = [
    "aáàảãạ", "ăắằẳẵặ", "âấầẩẫậ", "eéèẻẽẹ", "êếềểễệ", "iíìỉĩị",
    "oóòỏõọ", "ôốồổỗộ", "ơớờởỡợ", "uúùủũụ", "ưứừửữự", "yýỳỷỹỵ",
];

/// Consonants a syllable may end with; after anything else a tone key is a letter.
const FINALS: [&str; 9] = ["", "c", "ch", "m", "n", "ng", "nh", "p", "t"];

/// The first of the key codes (evdev) given to the Vietnamese letters.
const FIRST_CODE: u32 = 600;

#[derive(Debug, PartialEq)]
pub struct Edit {
    pub delete: usize,
    pub insert: String,
}

#[derive(Default)]
pub struct Composer {
    /// The word without its tone: lowercase letters, and whether each is a capital.
    word: Vec<(char, bool)>,
    tone: usize,
    /// A mark was taken back: the rest of the word is typed as it comes.
    dead: bool,
    /// The last letter is a ư that a lone w made.
    lone_w: bool,
    /// What the application shows for this word.
    shown: String,
}

fn is_vowel(c: char) -> bool {
    VOWELS.iter().any(|v| v.starts_with(c))
}

fn upper(c: char) -> char {
    c.to_uppercase().next().unwrap_or(c)
}

impl Composer {
    /// The word is over, or the cursor may be elsewhere now.
    pub fn reset(&mut self) {
        *self = Self::default();
    }

    /// The application deleted a character.
    pub fn backspace(&mut self) {
        self.shown.pop();
        let Some((c, _)) = self.word.pop() else { return self.reset() };
        // the tone goes with the letter that wore it
        if is_vowel(c) && self.shown.chars().all(|c| VOWELS.iter().all(|v| !v.chars().skip(1).any(|t| t == c || upper(t) == c))) {
            self.tone = 0;
        }
        self.lone_w = false;
        if self.word.is_empty() {
            self.reset();
        }
    }

    /// A letter was typed.
    pub fn push(&mut self, key: char) -> Edit {
        self.apply(key);
        let new = self.render();
        let same = self.shown.chars().zip(new.chars()).take_while(|(a, b)| a == b).count();
        let edit = Edit { delete: self.shown.chars().count() - same, insert: new.chars().skip(same).collect() };
        self.shown = new;
        edit
    }

    /// Where the vowels of the syllable are, if it is one that can be marked.
    fn vowels(&self) -> Option<(usize, usize)> {
        let at = |i: usize| self.word.get(i).map(|l| l.0);
        // the u of "qu" and the i of "gi" before a vowel belong to the consonant
        let skip = match (at(0), at(1)) {
            (Some('q'), Some('u')) => 2,
            (Some('g'), Some('i')) if at(2).is_some_and(is_vowel) => 2,
            _ => 0,
        };
        let start = skip + self.word.iter().skip(skip).position(|l| is_vowel(l.0))?;
        let end = start + self.word[start..].iter().take_while(|l| is_vowel(l.0)).count();
        let tail: String = self.word[end..].iter().map(|l| l.0).collect();
        FINALS.contains(&tail.as_str()).then_some((start, end))
    }

    fn apply(&mut self, key: char) {
        let (k, capital) = (key.to_lowercase().next().unwrap_or(key), key.is_uppercase());
        let lone_w = std::mem::take(&mut self.lone_w);
        if !self.dead && self.mark(k, capital, lone_w) {
            return;
        }
        self.word.push((k, capital));
    }

    /// Takes `k` as a tone or a vowel mark; false if it is just a letter.
    fn mark(&mut self, k: char, capital: bool, lone_w: bool) -> bool {
        let last = self.word.last().map(|l| l.0);
        if let Some(tone) = "zsfrxj".find(k)
            && self.vowels().is_some()
        {
            if tone == 0 {
                return std::mem::take(&mut self.tone) != 0;
            }
            if self.tone == tone {
                (self.tone, self.dead) = (0, true);
                return false;
            }
            self.tone = tone;
            return true;
        }
        let doubled = match k {
            'd' => Some('đ'),
            'a' => Some('â'),
            'e' => Some('ê'),
            'o' => Some('ô'),
            _ => None,
        };
        if let Some(marked) = doubled {
            let end = self.word.len().wrapping_sub(1);
            if last == Some(k) {
                self.word[end].0 = marked;
                return true;
            }
            if last == Some(marked) {
                self.word[end].0 = k;
                self.dead = true;
            }
            return false;
        }
        if k != 'w' {
            return false;
        }
        if lone_w {
            // "ww" is a plain w
            self.word.pop();
            self.dead = true;
            return false;
        }
        let Some((start, end)) = self.vowels() else {
            if self.word.iter().any(|l| is_vowel(l.0)) {
                return false;
            }
            self.word.push(('ư', capital));
            self.lone_w = true;
            return true;
        };
        let letters: Vec<char> = self.word[start..end].iter().map(|l| l.0).collect();
        // two letters that w changes together, or the one it changes
        let pair = letters.windows(2).position(|p| matches!(p, ['u' | 'ư', 'o' | 'ơ']));
        if let Some(i) = pair {
            let i = start + i;
            if self.word[i].0 == 'ư' && self.word[i + 1].0 == 'ơ' {
                (self.word[i].0, self.word[i + 1].0, self.dead) = ('u', 'o', true);
                return false;
            }
            (self.word[i].0, self.word[i + 1].0) = ('ư', 'ơ');
            return true;
        }
        // "ưa" (mua), "ưu" (lưu): the first of the two
        let first = matches!(letters[..], ['u' | 'ư', 'a' | 'u', ..]);
        let at = if first {
            Some(start)
        } else {
            (start..end).rev().find(|&i| "aăâoôơuư".contains(self.word[i].0))
        };
        let Some(i) = at else { return false };
        match self.word[i].0 {
            'a' | 'â' => self.word[i].0 = 'ă',
            'o' | 'ô' => self.word[i].0 = 'ơ',
            'u' => self.word[i].0 = 'ư',
            marked => {
                self.word[i].0 = match marked {
                    'ă' => 'a',
                    'ơ' => 'o',
                    _ => 'u',
                };
                self.dead = true;
                return false;
            }
        }
        true
    }

    /// The word with its tone in place, old style: hòa, not hoà.
    fn render(&self) -> String {
        let at = self.vowels().filter(|_| self.tone > 0).map(|(start, end)| {
            (start..end).rev().find(|&i| "ăâêôơư".contains(self.word[i].0)).unwrap_or(match end - start {
                1 => start,
                2 if end == self.word.len() => start,
                _ => start + 1,
            })
        });
        self.word
            .iter()
            .enumerate()
            .map(|(i, &(c, capital))| {
                let c = if Some(i) == at {
                    VOWELS.iter().find(|v| v.starts_with(c)).and_then(|v| v.chars().nth(self.tone)).unwrap_or(c)
                } else {
                    c
                };
                if capital { upper(c) } else { c }
            })
            .collect()
    }
}

/// The letters a US layout does not have, lowercase.
fn extra() -> impl Iterator<Item = char> {
    VOWELS.iter().flat_map(|v| v.chars()).chain(['đ']).filter(|c| !c.is_ascii())
}

/// The key (evdev code, with Shift or not) that types a letter.
pub fn stroke(c: char) -> Option<(u32, bool)> {
    let lower = c.to_lowercase().next()?;
    let capital = c != lower;
    for (row, first) in [("qwertyuiop", 16), ("asdfghjkl", 30), ("zxcvbnm", 44)] {
        if let Some(i) = row.find(lower) {
            return Some((first + i as u32, capital));
        }
    }
    extra().position(|x| x == lower).map(|i| (FIRST_CODE + i as u32, capital))
}

/// The US layout, plus a key for each Vietnamese letter.
pub fn keymap() -> String {
    let (mut codes, mut symbols) = (String::new(), String::new());
    for (i, c) in extra().enumerate() {
        // XKB key codes are evdev's plus 8
        codes += &format!("<V{i:03}> = {};\n", FIRST_CODE + 8 + i as u32);
        symbols += &format!("key <V{i:03}> {{ type = \"ALPHABETIC\", [ U{:04X}, U{:04X} ] }};\n", c as u32, upper(c) as u32);
    }
    format!(
        "xkb_keymap {{\n\
         xkb_keycodes {{ include \"evdev+aliases(qwerty)\"\nmaximum = 767;\n{codes}}};\n\
         xkb_types {{ include \"complete\" }};\n\
         xkb_compat {{ include \"complete\" }};\n\
         xkb_symbols {{ include \"pc+us+inet(evdev)\"\n{symbols}}};\n}};\n"
    )
}

#[cfg(test)]
mod tests {
    use super::*;

    /// What the application shows after these keys; `<` is Del.
    fn typed(keys: &str) -> String {
        let mut composer = Composer::default();
        let mut screen = String::new();
        for key in keys.chars() {
            if key == '<' {
                screen.pop();
                composer.backspace();
            } else if key == ' ' {
                screen.push(' ');
                composer.reset();
            } else {
                let edit = composer.push(key);
                for _ in 0..edit.delete {
                    screen.pop();
                }
                screen += &edit.insert;
            }
        }
        screen
    }

    #[test]
    fn words() {
        for (keys, want) in [
            ("tieengs Vieetj", "tiếng Việt"),
            ("xin chaof", "xin chào"),
            ("dduowngf", "đường"),
            ("thuwowng", "thương"),
            ("nguowif", "người"),
            ("muaw", "mưa"),
            ("luuw", "lưu"),
            ("hoaf hoafn", "hòa hoàn"),
            ("toans", "toán"),
            ("quys quar", "quý quả"),
            ("gif gias", "gì giá"),
            ("khuyeenr", "khuyển"),
            ("hoawcj", "hoặc"),
            ("DDAAY Ddaay", "ĐÂY Đây"),
            ("tw Tw", "tư Tư"),
        ] {
            assert_eq!(typed(keys), want, "{keys}");
        }
    }

    #[test]
    fn marks_can_be_taken_back() {
        for (keys, want) in [("ass", "as"), ("aaa", "aa"), ("ddd", "dd"), ("aww", "aw"), ("uoww", "uow"), ("ww", "w"), ("asz", "a"), ("asf", "à")] {
            assert_eq!(typed(keys), want, "{keys}");
        }
    }

    #[test]
    fn not_a_syllable_stays_as_typed() {
        for keys in ["ls", "cd", "grep", "data", "sf", "new"] {
            assert_eq!(typed(keys), keys);
        }
    }

    #[test]
    fn delete_keeps_in_step() {
        assert_eq!(typed("toans<"), "toá");
        assert_eq!(typed("toans<n"), "toán");
        assert_eq!(typed("as<a"), "a");
        assert_eq!(typed("vieet<<<ee"), "vê");
    }

    #[test]
    fn every_letter_has_a_key() {
        assert_eq!(extra().count(), 67);
        assert_eq!(stroke('a'), Some((30, false)));
        assert_eq!(stroke('Đ').map(|s| s.1), Some(true));
        assert_eq!(stroke('ệ').map(|s| s.1), Some(false));
        assert!(FIRST_CODE + 8 + 67 < 767);
    }

    #[test]
    fn print_keymap() {
        if let Ok(path) = std::env::var("KEYMAP_OUT") {
            std::fs::write(path, keymap()).unwrap();
        }
    }
}
