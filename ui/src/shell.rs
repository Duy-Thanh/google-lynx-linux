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

use crate::{apps::App, keyboard::{Keyboard, Kind}, system};

slint::slint! {
    #[edition = "1.19"]
    export struct Cap { x: int, y: int, w: int, label: string, accent: bool, icon: int }
    export struct Tile { name: string, initial: string, icon: image }
    export component Home inherits Window {
        callback launch(int);
        callback slide(float);
        callback shut-down(bool);
        in property <bool> panel;
        in-out property <float> brightness;
        in property <string> wifi;
        in property <string> bluetooth;
        // the power button waiting for its second tap: 1 off, 2 restart
        in-out property <int> armed;
        in property <[Tile]> tiles;
        in property <string> clock;
        in property <string> date;
        in property <bool> locked;
        in property <string> battery;
        // 0: on battery, 1: plugged in but not charging, 2: charging
        in property <int> power;
        in property <bool> in-app;
        in property <bool> keyboard;
        in property <bool> vietnamese;
        in property <[Cap]> caps;
        in property <int> held: -1;
        background: #0d121f;
        // status bar: the compositor also draws this strip over apps; the middle is the camera's: a 66 px hole centred at (540, 66)
        Rectangle {
            x: 0; y: 0; width: 100%; height: 140phx; // 132 used over apps: keeps the soft edge out
            background: #2e2e32;
            Text { x: 24px; y: 66phx - self.height / 2; text: root.clock; font-size: 16px; font-weight: 600; color: white; }
            batt := Text { x: parent.width - self.width - 24px; y: 66phx - self.height / 2; text: root.battery; font-size: 16px; font-weight: 600; color: white; }
            // a bolt while charging, a plug when the cable only powers the phone
            if root.power > 0: Path {
                x: batt.x - 48phx; y: 66phx - self.height / 2; width: 40phx; height: 48phx;
                viewbox-width: 20; viewbox-height: 24;
                stroke: root.power == 2 ? #4cd964 : white; stroke-width: 4phx;
                fill: root.power == 2 ? #4cd964 : transparent;
                commands: root.power == 2 ? "M 12 2 L 3 14 L 9 14 L 8 22 L 17 10 L 11 10 Z"
                    : "M 7 2 L 7 8 M 13 2 L 13 8 M 4 8 L 16 8 L 16 12 L 12 17 L 8 17 L 4 12 Z M 10 17 L 10 23";
            }
            // Telex on or off, left of the camera; the compositor handles the tap
            if root.in-app: Rectangle {
                x: 250phx; y: 18phx; width: 140phx; height: 96phx; border-radius: 18phx;
                background: root.vietnamese ? #4db3ff : #4a4a50;
                Text { text: root.vietnamese ? "VI" : "EN"; font-size: 14px; font-weight: 700; color: root.vietnamese ? #0d121f : white; }
            }
            // keyboard toggle, only over apps; the compositor handles the tap
            if root.in-app: Rectangle {
                x: 690phx; y: 18phx; width: 140phx; height: 96phx; border-radius: 18phx;
                background: root.keyboard ? #4db3ff : #4a4a50;
                Text { text: "ABC"; font-size: 14px; font-weight: 700; color: root.keyboard ? #0d121f : white; }
            }
        }
        Text { y: 80px; width: 100%; horizontal-alignment: center; text: "lynx-ui"; font-size: 40px; color: white; }
        // the applications, four to a row
        for tile[i] in root.tiles: Rectangle {
            x: mod(i, 4) * 270phx; y: 360phx + floor(i / 4) * 300phx; width: 270phx; height: 280phx;
            Rectangle {
                x: (parent.width - self.width) / 2; y: 16phx; width: 180phx; height: 180phx; border-radius: 44phx;
                background: touch.pressed ? #4db3ff : #262a36;
                Image { width: 136phx; height: 136phx; source: tile.icon; }
                Text { text: tile.initial; font-size: 30px; color: white; }
            }
            Text { x: 8phx; y: 212phx; width: parent.width - 16phx; horizontal-alignment: center; overflow: elide; text: tile.name; font-size: 13px; color: white; }
            touch := TouchArea { clicked => { root.launch(i); } }
        }
        Text { y: parent.height - 70px; width: 100%; horizontal-alignment: center; text: "swipe up from the bottom edge: home"; font-size: 14px; color: #9fb0d0; }
        // the keyboard: the compositor draws this strip over apps and reads the touches
        if root.keyboard: Rectangle {
            x: 0; y: parent.height - 900phx; width: 100%; height: 900phx;
            background: #1c1c20;
            for cap[i] in root.caps: Rectangle {
                x: cap.x * 1phx + 5phx; y: cap.y * 1phx + 6phx; width: cap.w * 1phx - 10phx; height: 124phx;
                border-radius: 14phx;
                background: i == root.held ? #4db3ff : cap.accent ? #ff8c1a : #3a3a42;
                Text { text: cap.label; font-size: cap.w > 108 || cap.y == 0 ? 15px : 22px; color: white; }
                // Shift, Del and Enter are drawn: no font has to have the symbols
                if cap.icon > 0: Path {
                    width: 60phx; height: 60phx; viewbox-width: 24; viewbox-height: 24;
                    stroke: white; stroke-width: 5phx; fill: transparent;
                    commands: cap.icon == 1 ? "M 12 3 L 21 12 L 16 12 L 16 21 L 8 21 L 8 12 L 3 12 Z"
                        : cap.icon == 2 ? "M 8 5 L 22 5 L 22 19 L 8 19 L 2 12 Z M 11 9 L 17 15 M 17 9 L 11 15"
                        : "M 20 5 L 20 13 L 5 13 M 9 9 L 5 13 L 9 17";
                }
            }
        }
        // the quick panel; the compositor opens and closes it
        if root.panel: Rectangle {
            x: 0; y: 140phx; width: 100%; height: parent.height - 140phx;
            background: #16181f;
            TouchArea { } // nothing under the panel is pressed
            Text { x: 60phx; y: 70phx; text: "Brightness"; font-size: 16px; color: #9fb0d0; }
            Rectangle {
                x: 60phx; y: 150phx; width: 960phx; height: 130phx; border-radius: 40phx;
                background: #2a2d38;
                clip: true;
                Rectangle { x: 0; y: 0; width: 80phx + (parent.width - 80phx) * root.brightness; height: parent.height; border-radius: 40phx; background: #4db3ff; }
                slider := TouchArea {
                    function set() {
                        root.brightness = clamp(self.mouse-x / self.width, 0, 1);
                        root.slide(root.brightness);
                    }
                    moved => { if self.pressed { self.set(); } }
                    clicked => { self.set(); }
                }
            }
            for item[i] in [{ name: "Wi-Fi", state: root.wifi }, { name: "Bluetooth", state: root.bluetooth }]: Rectangle {
                x: 60phx + i * 495phx; y: 340phx; width: 465phx; height: 200phx; border-radius: 40phx;
                background: #2a2d38;
                Text { x: 40phx; y: 36phx; text: item.name; font-size: 18px; font-weight: 700; color: white; }
                Text { x: 40phx; y: 116phx; text: item.state; font-size: 15px; color: #9fb0d0; }
            }
            for label[i] in ["Power off", "Restart"]: Rectangle {
                x: 60phx + i * 495phx; y: 640phx; width: 465phx; height: 170phx; border-radius: 40phx;
                background: root.armed == i + 1 ? #d9443a : #2a2d38;
                Text { text: root.armed == i + 1 ? "Tap again" : label; font-size: 18px; color: white; }
                TouchArea {
                    clicked => {
                        if root.armed == i + 1 { root.armed = 0; root.shut-down(i == 1); } else { root.armed = i + 1; }
                    }
                }
            }
            Text { y: parent.height - 120phx; width: 100%; horizontal-alignment: center; text: "swipe up to close"; font-size: 14px; color: #9fb0d0; }
        }
        // the lock screen; the compositor reads the swipe
        if root.locked: Rectangle {
            x: 0; y: 140phx; width: 100%; height: parent.height - 140phx;
            background: #0d121f;
            Text { y: 340phx; width: 100%; horizontal-alignment: center; text: root.clock; font-size: 88px; font-weight: 300; color: white; }
            Text { y: 660phx; width: 100%; horizontal-alignment: center; text: root.date; font-size: 20px; color: #9fb0d0; }
            Text { y: parent.height - 200phx; width: 100%; horizontal-alignment: center; text: "swipe up to unlock"; font-size: 16px; color: #9fb0d0; }
        }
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

fn date() -> String {
    const DAYS: [&str; 7] = ["Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"];
    const MONTHS: [&str; 12] = [
        "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December",
    ];
    let tm = now();
    format!("{}, {} {}", DAYS[tm.tm_wday as usize % 7], tm.tm_mday, MONTHS[tm.tm_mon as usize % 12])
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
        home.on_slide(system::set_brightness);
        home.on_shut_down(system::shut_down);
        Ok(Shell { adapter, home, down: Cell::new(false), last: Cell::new(Default::default()), launch, framebuffer, texture })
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
        if open {
            if let Some(at) = system::brightness() {
                self.home.set_brightness(at);
            }
            self.set_status();
        }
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
        self.home.set_clock(clock.into());
        self.home.set_date(date().into());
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
