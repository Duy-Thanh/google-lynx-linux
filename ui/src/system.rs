//! What the quick panel reads and changes. Plain std, so it tests on the PC:
//! `rustc --edition 2024 --test src/system.rs`.

use std::{fs, path::PathBuf, process::Command};

/// The lowest level the slider sets: the panel must never go black.
const DIMMEST: u32 = 8;

/// The backlight level for a slider position 0..=1. Squared: the eye tells
/// dim levels apart much better than bright ones.
pub fn level(position: f32, max: u32) -> u32 {
    let p = position.clamp(0.0, 1.0);
    DIMMEST + (p * p * max.saturating_sub(DIMMEST) as f32).round() as u32
}

/// The slider position for a backlight level.
pub fn position(level: u32, max: u32) -> f32 {
    (level.saturating_sub(DIMMEST) as f32 / max.saturating_sub(DIMMEST).max(1) as f32).clamp(0.0, 1.0).sqrt()
}

/// The first backlight and its highest level.
fn backlight() -> Option<(PathBuf, u32)> {
    let dir = fs::read_dir("/sys/class/backlight").ok()?.flatten().next()?.path();
    let max = fs::read_to_string(dir.join("max_brightness")).ok()?.trim().parse().ok()?;
    Some((dir.join("brightness"), max))
}

pub fn brightness() -> Option<f32> {
    let (file, max) = backlight()?;
    Some(position(fs::read_to_string(file).ok()?.trim().parse().ok()?, max))
}

/// Writing needs the udev rule that gives group video the file.
pub fn set_brightness(at: f32) {
    if let Some((file, max)) = backlight()
        && let Err(e) = fs::write(&file, level(at, max).to_string())
    {
        eprintln!("brightness: {e}");
    }
}

/// Whether the radio of this rfkill type is blocked; None if there is none.
fn blocked(kind: &str) -> Option<bool> {
    fs::read_dir("/sys/class/rfkill").ok()?.flatten().find_map(|d| {
        let read = |name: &str| fs::read_to_string(d.path().join(name)).unwrap_or_default();
        (read("type").trim() == kind).then(|| read("soft").trim() == "1" || read("hard").trim() == "1")
    })
}

/// A struct rfkill_event that blocks or frees every radio of one type.
fn rfkill_event(bluetooth: bool, block: bool) -> [u8; 8] {
    const WLAN: u8 = 1;
    const BLUETOOTH: u8 = 2;
    const CHANGE_ALL: u8 = 3;
    // idx (4 bytes, unused here), type, op, soft, hard
    [0, 0, 0, 0, if bluetooth { BLUETOOTH } else { WLAN }, CHANGE_ALL, block.into(), 0]
}

/// Writing needs the udev rule that gives group video /dev/rfkill.
pub fn set_radio(bluetooth: bool, on: bool) {
    use std::io::Write;
    let event = rfkill_event(bluetooth, !on);
    if let Err(e) = fs::OpenOptions::new().write(true).open("/dev/rfkill").and_then(|mut f| f.write_all(&event)) {
        eprintln!("rfkill: {e}");
    }
}

pub fn wifi() -> &'static str {
    match blocked("wlan") {
        None => "No device",
        Some(true) => "Off",
        Some(false) if fs::read_to_string("/sys/class/net/wlan0/operstate").is_ok_and(|s| s.trim() == "up") => "Connected",
        Some(false) => "Not connected",
    }
}

pub fn bluetooth() -> &'static str {
    // only the radio switch: whether the adapter is powered is BlueZ's to know
    match blocked("bluetooth") {
        None => "No device",
        Some(true) => "Off",
        Some(false) => "On",
    }
}

/// Power off or restart, as doas.d/lynx-ui.conf allows.
pub fn shut_down(restart: bool) {
    let program = if restart { "/sbin/reboot" } else { "/sbin/poweroff" };
    match Command::new("doas").args(["-n", program]).status() {
        Ok(s) if s.success() => {}
        Ok(s) => eprintln!("{program}: {s}"),
        Err(e) => eprintln!("{program}: {e}"),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn ends_of_the_slider() {
        assert_eq!(level(0.0, 2047), DIMMEST);
        assert_eq!(level(1.0, 2047), 2047);
        assert_eq!(level(-3.0, 2047), DIMMEST);
        assert_eq!(level(9.0, 2047), 2047);
    }

    #[test]
    fn rfkill_events() {
        assert_eq!(rfkill_event(false, true), [0, 0, 0, 0, 1, 3, 1, 0]);
        assert_eq!(rfkill_event(true, false), [0, 0, 0, 0, 2, 3, 0, 0]);
    }

    #[test]
    fn position_undoes_level() {
        for p in [0.1, 0.5, 0.9] {
            assert!((position(level(p, 2047), 2047) - p).abs() < 0.01);
        }
        // a level under the floor is the left end
        assert_eq!(position(0, 2047), 0.0);
    }
}
