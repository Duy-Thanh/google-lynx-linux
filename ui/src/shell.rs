//! The built-in Slint UI, drawn by FemtoVG into a texture the compositor owns.
//! FemtoVG draws to "the screen" (framebuffer 0); there is none here, so the
//! GL function it gets for glBindFramebuffer turns 0 into our framebuffer.

use std::{
    cell::Cell,
    error::Error,
    ffi::{CStr, c_void},
    rc::{Rc, Weak},
    sync::atomic::{AtomicU32, Ordering},
    time::Instant,
};

use slint::{
    ComponentHandle, LogicalPosition, PhysicalSize, PlatformError, WindowSize,
    platform::{
        Platform, PointerEventButton, Renderer, WindowAdapter, WindowEvent,
        femtovg_renderer::{FemtoVGRenderer, OpenGLInterface},
    },
};
use smithay::{
    backend::{
        allocator::Fourcc,
        egl,
        renderer::{Offscreen, gles::{GlesRenderer, GlesTexture, ffi}},
    },
    utils::{Physical, Size},
};

use crate::{apps::App, keyboard::{Keyboard, Kind}, notes::Note, system};

slint::slint! {
    #[edition = "1.19"]
    import { M3, Pill, Chip, HomeBar, ToggleTile, Slider } from "m3.slint";

    export struct Cap { x: int, y: int, w: int, label: string, accent: bool, icon: int }
    export struct Card { id: int, app: string, summary: string, body: string }
    export struct Tile { name: string, initial: string, icon: image }
    export component Home inherits Window {
        callback launch(int);
        callback slide(float);
        // true for Bluetooth, false for Wi-Fi
        callback toggle(bool);
        callback dismiss(int);
        in property <[Card]> notes;
        in property <bool> unseen;
        callback shut-down(bool);
        in property <bool> panel;
        in-out property <float> brightness;
        in property <string> wifi;
        in property <string> bluetooth;
        // the power button waiting for its second tap: 1 off, 2 restart
        in-out property <int> armed;
        in property <[Tile]> tiles;
        in property <string> clock;
        in property <string> hours;
        in property <string> minutes;
        in property <string> weekday;
        in property <string> day;
        in property <bool> locked;
        in property <string> battery;
        // the charge as a wave, in a 180 x 24 box
        in property <string> wave;
        // 0: on battery, 1: plugged in but not charging, 2: charging
        in property <int> power;
        in property <bool> in-app;
        in property <bool> keyboard;
        in property <bool> vietnamese;
        in property <[Cap]> caps;
        in property <int> held: -1;
        // 0 to 1 as the panel opens and as the lock goes: set from outside, so it always moves
        in-out property <float> panel-in;
        // no overshoot: the compositor takes 1 to mean the sheet covers everything
        animate panel-in { duration: 300ms; easing: cubic-bezier(0.2, 0, 0, 1); }
        in-out property <float> home-in: 1;
        animate home-in { duration: 350ms; easing: cubic-bezier(0.34, 1.3, 0.64, 1); }
        property <string> supply: root.power == 2 ? "Charging" : root.power == 1 ? "Plugged in" : "On battery";
        background: M3.surface;
        // falls back to the system's font where this one is not installed
        default-font-family: "Google Sans Flex";

        // home: the date, the charge, the applications
        Text { x: 28px; y: 83px; text: root.weekday + ","; font-size: M3.headline; font-weight: 700; color: M3.on-surface; }
        Text { x: 28px; y: 133px; text: root.day; font-size: M3.headline; font-weight: 700; color: M3.on-surface; }
        if root.battery != "": Chip {
            x: 28px; y: 200px;
            background: M3.tertiary-container; ink: M3.tertiary;
            text: root.supply + " \u{b7} " + root.battery;
        }
        // four to a row; shape and colour go round
        for tile[i] in root.tiles: Rectangle {
            property <int> kind: mod(i, 4);
            x: 14px + mod(i, 4) * 96px; y: 300px + floor(i / 4) * 112px + (1 - root.home-in) * 120px; width: 96px; height: 104px;
            Pill {
                x: 14px; y: 0; width: 68px; height: 68px;
                pressed: touch.pressed;
                rest: parent.kind == 0 || parent.kind == 2 ? 34px : 22px;
                background: parent.kind == 0 ? M3.primary : parent.kind == 2 ? M3.tertiary-container
                    : parent.kind == 3 ? M3.primary-container : M3.secondary-container;
                Image { width: 44px; height: 44px; source: tile.icon; }
                Text { text: tile.initial; font-size: 28px; font-weight: 700; color: M3.on-surface; }
            }
            Text { x: 2px; y: 76px; width: parent.width - 4px; horizontal-alignment: center; overflow: elide; text: tile.name; font-size: M3.label; color: M3.on-surface; }
            touch := TouchArea { clicked => { root.launch(i); } }
        }

        // the keyboard: the compositor draws this strip over apps and reads the touches
        if root.keyboard: Rectangle {
            x: 0; y: parent.height - 900phx; width: 100%; height: 900phx;
            background: M3.surface-low;
            for cap[i] in root.caps: Rectangle {
                // the top row and the action keys are round, letters are square
                property <bool> round: cap.y == 0 || cap.icon > 0 || cap.w > 108;
                property <bool> enter: cap.icon == 3;
                property <bool> special: cap.y == 0 || cap.icon > 0 || (cap.w > 108 && cap.label != "space");
                x: cap.x * 1phx + 5phx; y: cap.y * 1phx + 6phx; width: cap.w * 1phx - 10phx; height: 124phx;
                border-radius: i == root.held ? M3.corner-medium : self.round ? min(self.height, self.width) / 2 : M3.corner-small;
                background: i == root.held || cap.accent || self.enter ? M3.primary
                    : self.special ? M3.secondary-container : M3.surface-highest;
                animate border-radius { duration: M3.quick; }
                Text {
                    text: cap.label;
                    font-size: cap.w > 108 || cap.y == 0 ? 14px : 20px; font-weight: 500;
                    color: i == root.held || cap.accent ? M3.on-primary : M3.on-surface;
                }
                // Shift, Del and Enter are drawn: no font has to have the symbols
                if cap.icon > 0: Path {
                    width: 24px; height: 24px; viewbox-width: 24; viewbox-height: 24;
                    stroke: i == root.held || cap.accent || cap.icon == 3 ? M3.on-primary : M3.on-surface;
                    stroke-width: 2px; fill: transparent;
                    commands: cap.icon == 1 ? "M 12 3 L 21 12 L 16 12 L 16 21 L 8 21 L 8 12 L 3 12 Z"
                        : cap.icon == 2 ? "M 8 5 L 22 5 L 22 19 L 8 19 L 2 12 Z M 11 9 L 17 15 M 17 9 L 11 15"
                        : "M 20 5 L 20 13 L 5 13 M 9 9 L 5 13 L 9 17";
                }
            }
        }

        // the quick panel; the compositor opens and closes it
        // a sheet that slides down from under the status bar, and back up
        if root.panel || root.panel-in > 0: Rectangle {
            x: 0; y: 140phx - (1 - root.panel-in) * self.height; width: 100%; height: parent.height - 140phx;
            background: M3.surface;
            TouchArea { } // nothing under the panel is pressed
            Slider {
                x: 16px; y: 18px; width: parent.width - 32px;
                value <=> root.brightness;
                changed(v) => { root.slide(v); }
            }
            ToggleTile {
                x: 16px; y: 92px; width: (parent.width - 40px) / 2; height: 84px;
                name: "Wi-Fi"; state: root.wifi;
                on: root.wifi == "Connected" || root.wifi == "Not connected";
                clicked => { root.toggle(false); }
            }
            ToggleTile {
                x: parent.width / 2 + 4px; y: 92px; width: (parent.width - 40px) / 2; height: 84px;
                name: "Bluetooth"; state: root.bluetooth;
                on: root.bluetooth == "On";
                clicked => { root.toggle(true); }
            }
            if root.battery != "": Rectangle {
                x: 16px; y: 186px; width: parent.width - 32px; height: 95px; border-radius: M3.corner-large;
                background: M3.surface-low;
                Text { x: 22px; y: 16px; text: root.battery; font-size: 34px; font-weight: 700; color: M3.on-surface; }
                Text { x: 22px; y: 62px; text: root.supply; font-size: 14px; color: M3.on-surface-variant; }
                Path {
                    x: parent.width - 202px; y: 36px; width: 180px; height: 24px;
                    viewbox-width: 180; viewbox-height: 24;
                    stroke: M3.primary; stroke-width: 6px; fill: transparent;
                    commands: root.wave;
                }
            }
            for label[i] in ["Power off", "Restart"]: Pill {
                property <bool> waiting: root.armed == i + 1;
                x: i == 0 ? 16px : parent.width / 2 + 2px; y: 291px; width: (parent.width - 35px) / 2; height: 60px;
                pressed: power-touch.pressed || self.waiting;
                background: self.waiting ? #f2b8b5 : i == 0 ? M3.tertiary-container : M3.secondary-container;
                Text {
                    text: parent.waiting ? "Tap again" : label; font-size: M3.body; font-weight: 700;
                    color: parent.waiting ? #601410 : i == 0 ? M3.tertiary : M3.on-surface;
                }
                power-touch := TouchArea {
                    clicked => {
                        if root.armed == i + 1 { root.armed = 0; root.shut-down(i == 1); } else { root.armed = i + 1; }
                    }
                }
            }
            Text { x: 24px; y: 372px; text: "Notifications"; font-size: M3.body; font-weight: 700; color: M3.on-surface-variant; }
            if root.notes.length == 0: Rectangle {
                x: 16px; y: 400px; width: parent.width - 32px; height: 72px; border-radius: M3.corner-large;
                background: M3.surface-low;
                Text { text: "No notifications"; font-size: 14px; color: M3.on-surface-variant; }
            }
            // the newest that fit; a tap throws one away
            for note[i] in root.notes: Rectangle {
                visible: i < 5;
                x: 16px; y: 400px + i * 84px; width: parent.width - 32px; height: 80px;
                border-radius: card-touch.pressed ? M3.corner-medium : M3.corner-large;
                background: M3.surface-low;
                Text { x: 20px; y: 10px; width: parent.width - 40px; overflow: elide; text: note.app; font-size: 12px; color: M3.primary; }
                Text { x: 20px; y: 28px; width: parent.width - 40px; overflow: elide; text: note.summary; font-size: M3.body; font-weight: 700; color: M3.on-surface; }
                Text { x: 20px; y: 52px; width: parent.width - 40px; overflow: elide; text: note.body; font-size: M3.label; color: M3.on-surface-variant; }
                card-touch := TouchArea { clicked => { root.dismiss(note.id); } }
            }
        }

        // the lock screen; the compositor reads the swipe
        if root.locked: Rectangle {
            x: 0; y: 140phx; width: 100%; height: parent.height - 140phx;
            background: black;
            Text { y: 33px; width: 100%; horizontal-alignment: center; text: root.weekday + ", " + root.day; font-size: 18px; font-weight: 600; color: M3.on-surface-variant; }
            Text { y: 82px; width: 100%; height: 190px; horizontal-alignment: center; vertical-alignment: center; text: root.hours; font-size: M3.display; font-weight: 800; color: M3.primary; }
            Text { y: 272px; width: 100%; height: 190px; horizontal-alignment: center; vertical-alignment: center; text: root.minutes; font-size: M3.display; font-weight: 800; color: M3.tertiary; }
            if root.battery != "": Chip {
                x: (parent.width - self.width) / 2; y: parent.height - 140px;
                background: M3.surface-high;
                text: root.supply + " \u{b7} " + root.battery;
            }
            Text { y: parent.height - 64px; width: 100%; horizontal-alignment: center; text: "Swipe up to unlock"; font-size: 14px; color: M3.on-surface-variant; }
        }

        // status bar, on top of everything: the compositor also draws this strip over
        // apps, in their header's colour; the middle is the camera's (a 66 px hole at 540,66)
        Rectangle {
            x: 0; y: 0; width: 100%; height: 140phx; // 132 used over apps: keeps the soft edge out
            background: root.locked ? black : root.in-app && !root.panel ? #2e2e32 : M3.surface;
            if !root.locked: Text { x: 24px; y: 66phx - self.height / 2; text: root.clock; font-size: M3.body; font-weight: 600; color: M3.on-surface; }
            batt := Text { x: parent.width - self.width - 24px; y: 66phx - self.height / 2; text: root.battery; font-size: M3.body; font-weight: 600; color: M3.on-surface; }
            // something new is waiting in the panel
            if root.unseen && !root.locked && !root.panel: Rectangle {
                x: 74px; y: 66phx - self.height / 2; width: 8px; height: 8px; border-radius: 4px;
                background: M3.primary;
            }
            // a bolt while charging, a plug when the cable only powers the phone
            if root.power > 0: Path {
                x: batt.x - 48phx; y: 66phx - self.height / 2; width: 40phx; height: 48phx;
                viewbox-width: 20; viewbox-height: 24;
                stroke: root.power == 2 ? #7dd99a : M3.on-surface; stroke-width: 4phx;
                fill: root.power == 2 ? #7dd99a : transparent;
                commands: root.power == 2 ? "M 12 2 L 3 14 L 9 14 L 8 22 L 17 10 L 11 10 Z"
                    : "M 7 2 L 7 8 M 13 2 L 13 8 M 4 8 L 16 8 L 16 12 L 12 17 L 8 17 L 4 12 Z M 10 17 L 10 23";
            }
            // Telex on or off, left of the camera; the compositor handles the tap
            if root.in-app: Rectangle {
                x: 250phx; y: 18phx; width: 140phx; height: 96phx; border-radius: self.height / 2;
                background: root.vietnamese ? M3.primary : M3.secondary-container;
                Text { text: root.vietnamese ? "VI" : "EN"; font-size: 14px; font-weight: 700; color: root.vietnamese ? M3.on-primary : M3.on-surface; }
            }
            // keyboard toggle, only over apps; the compositor handles the tap
            if root.in-app: Rectangle {
                x: 690phx; y: 18phx; width: 140phx; height: 96phx; border-radius: self.height / 2;
                background: root.keyboard ? M3.primary : M3.secondary-container;
                Text { text: "ABC"; font-size: 14px; font-weight: 700; color: root.keyboard ? M3.on-primary : M3.on-surface; }
            }
        }
        // where the swipe home starts
        HomeBar { x: (parent.width - self.width) / 2; y: parent.height - 14px; }
    }
}

/// Physical pixels per logical pixel (420 dpi, as Android uses on this panel).
const SCALE: f32 = 2.625;

static TARGET: AtomicU32 = AtomicU32::new(0);
static REAL_BIND: std::sync::OnceLock<unsafe extern "system" fn(u32, u32)> = std::sync::OnceLock::new();

unsafe extern "system" fn bind_framebuffer(target: u32, framebuffer: u32) {
    let framebuffer = if framebuffer == 0 { TARGET.load(Ordering::Relaxed) } else { framebuffer };
    if let Some(real) = REAL_BIND.get() {
        // SAFETY: same signature as glBindFramebuffer, called on the current context.
        unsafe { real(target, framebuffer) }
    }
}

/// Smithay's context is current whenever Slint renders, so there is nothing to switch.
struct Gl;

// SAFETY: get_proc_address returns EGL's pointers, or the wrapper above.
unsafe impl OpenGLInterface for Gl {
    fn ensure_current(&self) -> Result<(), Box<dyn Error + Send + Sync>> {
        Ok(())
    }
    fn swap_buffers(&self) -> Result<(), Box<dyn Error + Send + Sync>> {
        Ok(())
    }
    fn resize(&self, _: std::num::NonZeroU32, _: std::num::NonZeroU32) -> Result<(), Box<dyn Error + Send + Sync>> {
        Ok(())
    }
    fn get_proc_address(&self, name: &CStr) -> *const c_void {
        let Ok(name) = name.to_str() else { return std::ptr::null() };
        // SAFETY: only asks EGL for the address.
        let real = unsafe { egl::get_proc_address(name) };
        if name == "glBindFramebuffer" && !real.is_null() {
            // SAFETY: the address is glBindFramebuffer.
            let _ = REAL_BIND.set(unsafe { std::mem::transmute::<*const c_void, unsafe extern "system" fn(u32, u32)>(real) });
            return bind_framebuffer as unsafe extern "system" fn(u32, u32) as *const c_void;
        }
        real
    }
}

/// Local time, per the TZ variable.
fn now() -> libc::tm {
    // SAFETY: time() takes a null pointer; localtime_r fills the zeroed struct.
    unsafe {
        let now = libc::time(std::ptr::null_mut());
        let mut tm: libc::tm = std::mem::zeroed();
        libc::localtime_r(&now, &mut tm);
        tm
    }
}

fn clock() -> String {
    let tm = now();
    format!("{:02}:{:02}", tm.tm_hour, tm.tm_min)
}

fn date() -> (&'static str, String) {
    const DAYS: [&str; 7] = ["Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"];
    const MONTHS: [&str; 12] = [
        "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December",
    ];
    let tm = now();
    (DAYS[tm.tm_wday as usize % 7], format!("{} {}", tm.tm_mday, MONTHS[tm.tm_mon as usize % 12]))
}

/// The charge as a wavy line, in a 180 x 24 box: path commands.
fn wave(percent: u32) -> String {
    let end = 4 + percent.min(100) * 172 / 100;
    let mut path = String::from("M 4 12");
    let (mut x, mut up) = (4, true);
    while x + 10 <= end {
        let y = if up { 2 } else { 22 };
        path += &format!(" Q {} {y} {} 12", x + 5, x + 10);
        x += 10;
        up = !up;
    }
    path
}

/// Charge of the first battery, empty if there is none.
fn battery() -> String {
    let Ok(supplies) = std::fs::read_dir("/sys/class/power_supply") else { return String::new() };
    supplies
        .flatten()
        .filter(|d| std::fs::read_to_string(d.path().join("type")).is_ok_and(|t| t.trim() == "Battery"))
        .find_map(|d| std::fs::read_to_string(d.path().join("capacity")).ok())
        .map_or(String::new(), |c| format!("{}%", c.trim()))
}

/// What the cable does, as the `power` property counts it.
fn power() -> i32 {
    let Ok(supplies) = std::fs::read_dir("/sys/class/power_supply") else { return 0 };
    let mut plugged = 0;
    for d in supplies.flatten() {
        let read = |name: &str| std::fs::read_to_string(d.path().join(name)).unwrap_or_default();
        if read("type").trim() == "Battery" {
            continue; // the fuel gauge says "Discharging" for a full battery on the cable
        }
        if read("status").trim() == "Charging" {
            return 2;
        }
        // 1, or 2 for a programmable supply
        if !matches!(read("online").trim(), "" | "0") {
            plugged = 1;
        }
    }
    plugged
}

struct Adapter {
    window: slint::Window,
    renderer: FemtoVGRenderer,
    size: PhysicalSize,
    redraw: Cell<bool>,
}

impl WindowAdapter for Adapter {
    fn window(&self) -> &slint::Window {
        &self.window
    }
    fn size(&self) -> PhysicalSize {
        self.size
    }
    fn renderer(&self) -> &dyn Renderer {
        &self.renderer
    }
    fn request_redraw(&self) {
        self.redraw.set(true);
    }
}

struct Phone {
    adapter: Rc<Adapter>,
    start: Instant,
}

impl Platform for Phone {
    fn create_window_adapter(&self) -> Result<Rc<dyn WindowAdapter>, PlatformError> {
        Ok(self.adapter.clone())
    }
    fn duration_since_start(&self) -> std::time::Duration {
        self.start.elapsed()
    }
}

pub struct Shell {
    adapter: Rc<Adapter>,
    home: Home,
    down: Cell<bool>,
    last: Cell<LogicalPosition>,
    /// The application tapped on the home screen.
    pub launch: Rc<Cell<Option<usize>>>,
    /// The notification tapped in the panel.
    pub dismiss: Rc<Cell<Option<u32>>>,
    framebuffer: u32,
    pub texture: GlesTexture,
}

impl Shell {
    pub fn new(renderer: &mut GlesRenderer, size: Size<i32, Physical>) -> Result<Self, Box<dyn Error>> {
        let texture: GlesTexture = renderer.create_buffer(Fourcc::Abgr8888, (size.w, size.h).into())?;
        let id = texture.tex_id();
        // femtovg needs a stencil buffer to fill paths
        let framebuffer = renderer.with_context(|gl| unsafe {
            let (mut fbo, mut stencil) = (0, 0);
            gl.GenRenderbuffers(1, &mut stencil);
            gl.BindRenderbuffer(ffi::RENDERBUFFER, stencil);
            gl.RenderbufferStorage(ffi::RENDERBUFFER, ffi::STENCIL_INDEX8, size.w, size.h);
            gl.GenFramebuffers(1, &mut fbo);
            gl.BindFramebuffer(ffi::FRAMEBUFFER, fbo);
            gl.FramebufferTexture2D(ffi::FRAMEBUFFER, ffi::COLOR_ATTACHMENT0, ffi::TEXTURE_2D, id, 0);
            gl.FramebufferRenderbuffer(ffi::FRAMEBUFFER, ffi::STENCIL_ATTACHMENT, ffi::RENDERBUFFER, stencil);
            let status = gl.CheckFramebufferStatus(ffi::FRAMEBUFFER);
            gl.BindFramebuffer(ffi::FRAMEBUFFER, 0);
            (status == ffi::FRAMEBUFFER_COMPLETE).then_some(fbo)
        })?;
        let framebuffer = framebuffer.ok_or("UI framebuffer incomplete")?;
        TARGET.store(framebuffer, Ordering::Relaxed);

        let femtovg = renderer.with_context(|_| FemtoVGRenderer::new(Gl))??;
        let size = PhysicalSize::new(size.w as u32, size.h as u32);
        let adapter = Rc::new_cyclic(|weak: &Weak<Adapter>| Adapter {
            window: slint::Window::new(weak.clone()),
            renderer: femtovg,
            size,
            redraw: Cell::new(true),
        });
        slint::platform::set_platform(Box::new(Phone { adapter: adapter.clone(), start: Instant::now() }))
            .map_err(|_| "Slint platform already set")?;
        let home = Home::new()?;
        adapter.window.dispatch_event(WindowEvent::ScaleFactorChanged { scale_factor: SCALE });
        adapter.window.set_size(WindowSize::Physical(size));
        adapter.window.dispatch_event(WindowEvent::Resized { size: size.to_logical(SCALE) });
        home.show()?;
        let launch = Rc::new(Cell::new(None));
        let tapped = launch.clone();
        home.on_launch(move |i| tapped.set(usize::try_from(i).ok()));
        let dismiss = Rc::new(Cell::new(None));
        let thrown = dismiss.clone();
        home.on_dismiss(move |id| thrown.set(u32::try_from(id).ok()));
        home.on_slide(system::set_brightness);
        home.on_shut_down(system::shut_down);
        let weak = home.as_weak();
        home.on_toggle(move |bluetooth| {
            let Some(home) = weak.upgrade() else { return };
            let state = if bluetooth { home.get_bluetooth() } else { home.get_wifi() };
            system::set_radio(bluetooth, state == "Off");
            home.set_wifi(system::wifi().into());
            home.set_bluetooth(system::bluetooth().into());
        });
        Ok(Shell { adapter, home, down: Cell::new(false), last: Cell::new(Default::default()), launch, dismiss, framebuffer, texture })
    }

    /// `at` is in physical pixels.
    pub fn touch(&self, at: (f32, f32), down: bool) {
        let position = LogicalPosition::new(at.0 / SCALE, at.1 / SCALE);
        let was_down = self.down.replace(down);
        self.last.set(position);
        let button = PointerEventButton::Left;
        self.adapter.window.dispatch_event(match (was_down, down) {
            (false, true) => WindowEvent::PointerPressed { position, button },
            (true, false) => WindowEvent::PointerReleased { position, button },
            _ => WindowEvent::PointerMoved { position },
        });
    }

    pub fn release(&self) {
        if self.down.replace(false) {
            let position = self.last.get();
            self.adapter.window.dispatch_event(WindowEvent::PointerReleased { position, button: PointerEventButton::Left });
        }
    }

    /// The finger is gone without having tapped anything.
    pub fn cancel(&self) {
        if self.down.replace(false) {
            self.adapter.window.dispatch_event(WindowEvent::PointerExited);
        }
    }

    pub fn set_panel(&self, open: bool) {
        self.home.set_armed(0);
        self.home.set_panel(open);
        self.home.set_panel_in(if open { 1.0 } else { 0.0 });
        if open {
            if let Some(at) = system::brightness() {
                self.home.set_brightness(at);
            }
            self.set_status();
        }
    }

    /// How far down the quick panel is: 0 gone, 1 covering everything under the status bar.
    pub fn panel_progress(&self) -> f32 {
        self.home.get_panel_in()
    }

    pub fn set_notes(&self, notes: &[Note], unseen: bool) {
        let cards: Vec<Card> = notes
            .iter()
            .map(|n| Card { id: n.id as i32, app: n.app.as_str().into(), summary: n.summary.as_str().into(), body: n.body.as_str().into() })
            .collect();
        self.home.set_notes(slint::ModelRc::new(slint::VecModel::from(cards)));
        self.home.set_unseen(unseen);
    }

    pub fn set_apps(&self, apps: &[App]) {
        let tiles: Vec<Tile> = apps
            .iter()
            .map(|a| {
                let icon = a.icon.as_deref().and_then(|p| slint::Image::load_from_path(p).ok());
                // no picture: the first letter instead
                let initial = if icon.is_some() { String::new() } else { a.name.chars().take(1).collect() };
                Tile { name: a.name.clone().into(), initial: initial.into(), icon: icon.unwrap_or_default() }
            })
            .collect();
        self.home.set_tiles(slint::ModelRc::new(slint::VecModel::from(tiles)));
    }

    pub fn set_locked(&self, locked: bool) {
        self.home.set_locked(locked);
        self.home.set_home_in(if locked { 0.0 } else { 1.0 });
    }

    /// What the status bar and keyboard show over an app.
    pub fn set_app(&self, in_app: bool, keyboard: bool) {
        self.home.set_in_app(in_app);
        self.home.set_keyboard(keyboard);
    }

    pub fn set_vietnamese(&self, on: bool) {
        self.home.set_vietnamese(on);
    }

    pub fn set_keys(&self, kb: &Keyboard) {
        let caps: Vec<Cap> = kb
            .keys()
            .into_iter()
            .map(|k| Cap {
                x: k.x,
                y: k.y,
                w: k.w,
                accent: (k.kind == Kind::Shift && kb.shift) || (k.kind == Kind::Ctrl && kb.ctrl),
                icon: match k.label.as_str() {
                    "Shift" => 1,
                    "Del" => 2,
                    "Enter" => 3,
                    _ => 0,
                },
                label: if matches!(k.label.as_str(), "Shift" | "Del" | "Enter") { Default::default() } else { k.label.into() },
            })
            .collect();
        self.home.set_caps(slint::ModelRc::new(slint::VecModel::from(caps)));
    }

    /// The key drawn as pressed, by its place in `Keyboard::keys`.
    pub fn set_held(&self, key: Option<usize>) {
        self.home.set_held(key.map_or(-1, |k| k as i32));
    }

    pub fn set_status(&self) {
        let (clock, battery) = (clock(), battery());
        let (hours, minutes) = clock.split_once(':').unwrap_or_default();
        self.home.set_hours(hours.into());
        self.home.set_minutes(minutes.into());
        let (weekday, day) = date();
        self.home.set_weekday(weekday.into());
        self.home.set_day(day.into());
        self.home.set_wave(wave(battery.trim_end_matches('%').parse().unwrap_or(0)).into());
        self.home.set_clock(clock.into());
        self.home.set_battery(battery.into());
        self.home.set_power(power());
        self.home.set_wifi(system::wifi().into());
        self.home.set_bluetooth(system::bluetooth().into());
    }

    /// Runs timers and repaints the texture if something changed. True if it did.
    pub fn update(&self, renderer: &mut GlesRenderer) -> Result<bool, Box<dyn Error>> {
        slint::platform::update_timers_and_animations();
        if !self.adapter.redraw.replace(false) {
            return Ok(false);
        }
        TARGET.store(self.framebuffer, Ordering::Relaxed);
        renderer.with_context(|gl| -> Result<(), PlatformError> {
            self.adapter.renderer.render()?;
            // hand the context back the way Smithay expects it
            // SAFETY: plain state resets on the current context.
            unsafe {
                gl.BindFramebuffer(ffi::FRAMEBUFFER, 0);
                gl.BindVertexArray(0);
                gl.BindBuffer(ffi::ARRAY_BUFFER, 0);
                gl.Disable(ffi::STENCIL_TEST);
                gl.Disable(ffi::SCISSOR_TEST);
                gl.Disable(ffi::CULL_FACE);
                gl.ColorMask(1, 1, 1, 1);
                gl.ActiveTexture(ffi::TEXTURE0);
                gl.BindTexture(ffi::TEXTURE_2D, 0);
                gl.UseProgram(0);
            }
            Ok(())
        })??;
        if self.adapter.window.has_active_animations() {
            self.adapter.redraw.set(true);
        }
        Ok(true)
    }
}
