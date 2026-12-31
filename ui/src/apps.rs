//! Installed applications, from their .desktop files. No dependencies, so it can
//! be tested on any machine: rustc --edition 2024 --test src/apps.rs

use std::{collections::HashSet, path::PathBuf};

pub struct App {
    /// The .desktop file's name, which tells entries apart.
    pub id: String,
    pub name: String,
    pub command: Vec<String>,
    /// Has to run inside a terminal.
    pub terminal: bool,
    pub icon: Option<PathBuf>,
}

/// The entry in one file, if it belongs on the home screen. The icon is its name still.
fn parse(text: &str) -> Option<(String, Vec<String>, bool, String)> {
    let (mut name, mut exec, mut icon) = (None, None, String::new());
    let (mut terminal, mut in_entry, mut application) = (false, false, false);
    for line in text.lines().map(str::trim) {
        if line.starts_with('[') {
            in_entry = line == "[Desktop Entry]";
            continue;
        }
        let Some((key, value)) = line.split_once('=').filter(|_| in_entry) else { continue };
        let value = value.trim();
        match key.trim() {
            "Type" => application = value == "Application",
            "Name" => name = Some(value.to_string()),
            "Exec" => exec = Some(command(value)),
            "Icon" => icon = value.to_string(),
            "Terminal" => terminal = value == "true",
            "NoDisplay" | "Hidden" if value == "true" => return None,
            // made for one particular desktop, which this is not
            "OnlyShowIn" => return None,
            _ => {}
        }
    }
    let exec = exec.filter(|e| !e.is_empty())?;
    application.then_some((name?, exec, terminal, icon))
}

/// Splits an Exec line, dropping the field codes: nothing is passed to the app.
fn command(exec: &str) -> Vec<String> {
    let (mut words, mut word, mut quoted, mut any) = (Vec::new(), String::new(), false, false);
    let mut chars = exec.chars();
    while let Some(c) = chars.next() {
        match c {
            '"' => (quoted, any) = (!quoted, true),
            '\\' if quoted => word.extend(chars.next()),
            '%' => {
                if chars.next() == Some('%') {
                    word.push('%');
                }
            }
            c if c.is_whitespace() && !quoted => {
                if any || !word.is_empty() {
                    words.push(std::mem::take(&mut word));
                }
                any = false;
            }
            c => word.push(c),
        }
    }
    if any || !word.is_empty() {
        words.push(word);
    }
    words
}

/// The file for an icon name, the sharpest first.
fn find_icon(name: &str) -> Option<PathBuf> {
    if name.is_empty() {
        return None;
    }
    if name.starts_with('/') {
        return Some(PathBuf::from(name)).filter(|p| p.is_file());
    }
    let hicolor = "/usr/share/icons/hicolor";
    let sizes = ["256x256", "192x192", "128x128", "96x96", "64x64", "48x48"];
    std::iter::once(format!("{hicolor}/scalable/apps/{name}.svg"))
        .chain(sizes.iter().map(|s| format!("{hicolor}/{s}/apps/{name}.png")))
        .chain(["svg", "png"].iter().map(|e| format!("/usr/share/pixmaps/{name}.{e}")))
        .map(PathBuf::from)
        .find(|p| p.is_file())
}

/// Everything installed, by name. A user's file hides a system one with the same id.
pub fn installed() -> Vec<App> {
    let home = std::env::var("HOME").unwrap_or_default();
    let dirs = [format!("{home}/.local/share"), "/usr/local/share".into(), "/usr/share".into()];
    let mut seen = HashSet::new();
    let mut apps = Vec::new();
    for dir in dirs {
        let Ok(files) = std::fs::read_dir(format!("{dir}/applications")) else { continue };
        for file in files.flatten() {
            let id = file.file_name().to_string_lossy().into_owned();
            if !id.ends_with(".desktop") || !seen.insert(id.clone()) {
                continue;
            }
            let Ok(text) = std::fs::read_to_string(file.path()) else { continue };
            if let Some((name, command, terminal, icon)) = parse(&text) {
                apps.push(App { id, name, command, terminal, icon: find_icon(&icon) });
            }
        }
    }
    apps.sort_by_key(|a| a.name.to_lowercase());
    apps
}

#[cfg(test)]
mod tests {
    use super::*;

    const CONSOLE: &str = "[Desktop Entry]\nType=Application\nName=Console\nName[vi]=X\nExec=kgx %U\nIcon=org.gnome.Console\n[Desktop Action new]\nName=New Window\nExec=kgx --new\n";

    #[test]
    fn reads_the_main_entry_only() {
        let (name, exec, terminal, icon) = parse(CONSOLE).unwrap();
        assert_eq!((name.as_str(), exec, terminal, icon.as_str()), ("Console", vec!["kgx".to_string()], false, "org.gnome.Console"));
    }

    #[test]
    fn leaves_out_what_should_not_show() {
        for line in ["NoDisplay=true", "Hidden=true", "OnlyShowIn=GNOME;"] {
            assert!(parse(&CONSOLE.replace("Type=Application", &format!("Type=Application\n{line}"))).is_none(), "{line}");
        }
        assert!(parse(&CONSOLE.replace("Type=Application", "Type=Link")).is_none());
    }

    #[test]
    fn splits_exec_lines() {
        assert_eq!(command(r#"sh -c "echo \"a b\"" %f 100%%"#), ["sh", "-c", r#"echo "a b""#, "100%"]);
        assert_eq!(command(r#"x "" y"#), ["x", "", "y"]);
    }
}
