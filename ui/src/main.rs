//! Step 2 (docs/ui.md): Slint home screen, fullscreen Wayland apps, swipe up for home.
//! Usage: lynx-ui [seconds] [refresh_hz]; 0 or no seconds: run until killed.

mod apps;
mod keyboard;
mod notes;
mod notify;
mod shell;
mod system;
mod telex;
mod wayland;

use std::{error::Error, path::PathBuf, process::{Child, Command}, time::{Duration, Instant}};

use smithay::{
    backend::{
        allocator::{Fourcc, gbm::{GbmAllocator, GbmBufferFlags, GbmDevice}},
        drm::{DrmDevice, DrmDeviceFd, DrmEvent, GbmBufferedSurface},
        egl::{EGLContext, EGLDisplay},
        input::{AbsolutePositionEvent, Event, InputEvent, KeyState, KeyboardKeyEvent, TouchEvent, TouchSlot},
        libinput::{LibinputInputBackend, LibinputSessionInterface},
        renderer::{
            Bind, Color32F, Frame, Renderer,
            element::{Kind, surface::{WaylandSurfaceRenderElement, render_elements_from_surface_tree}},
            gles::GlesRenderer,
            utils::draw_render_elements,
        },
        session::{Session, libseat::LibSeatSession},
    },
    desktop::{PopupKind, PopupManager, WindowSurfaceType, utils::{send_frames_surface_tree, under_from_surface_tree}},
    input::{
        keyboard::FilterResult,
        touch::{DownEvent, MotionEvent, UpEvent},
    },
    reexports::{
        calloop::{EventLoop, Interest, Mode, PostAction, generic::Generic, ping, timer::{TimeoutAction, Timer}},
        wayland_server::{Display, protocol::wl_surface::WlSurface},
        drm::control::{Device as _, connector},
        input::Libinput,
        rustix::fs::OFlags,
    },
    utils::{DeviceFd, Logical, Physical, Point, Rectangle, SERIAL_COUNTER, Size, Transform},
    wayland::socket::ListeningSocketSource,
};

type Surface = GbmBufferedSurface<GbmAllocator<DrmDeviceFd>, ()>;

/// A touch that starts this close to the bottom edge, over an app, belongs to the shell.
const EDGE: f64 = 80.0;
/// How far up it has to travel to go home.
const SWIPE: f64 = 250.0;
/// The screen goes off after this long without a touch.
const IDLE: Duration = Duration::from_secs(60);
/// The power key: evdev KEY_POWER, offset by 8 as XKB keycodes are.
const KEY_POWER: u32 = 116 + 8;
/// The keyboard button in the status bar: its left and right edges.
const TOGGLE: std::ops::Range<f64> = 670.0..850.0;
/// The Telex button, left of the camera.
const TOGGLE_VI: std::ops::Range<f64> = 230.0..410.0;
/// A key held this long repeats in the app.
const REPEAT: Duration = Duration::from_millis(500);
/// evdev KEY_BACKSPACE.
const BACKSPACE: u32 = 14;
/// How far a finger from the status bar travels down to open the quick panel.
const PULL: f64 = 150.0;
/// The rows of the panel's brightness slider: sliding there never closes it.
const SLIDER: std::ops::Range<f64> = 185.0..360.0;

struct State {
    renderer: GlesRenderer,
    surface: Surface,
    size: Size<i32, Physical>,
    shell: shell::Shell,
    wl: wayland::Wayland,
    socket: String,
    apps: Vec<apps::App>,
    /// What was launched and still runs, by desktop entry.
    running: Vec<(String, Child)>,
    /// None if the session bus did not start: then there are no notifications.
    bus: Option<notify::Bus>,
    started: Instant,
    /// The app is on screen, not the home screen.
    foreground: bool,
    redraw: bool,
    in_flight: bool,
    screen_off: bool,
    /// The lock screen covers everything until swiped away.
    locked: bool,
    last_input: Instant,
    /// The quick panel is open.
    panel: bool,
    /// A finger from the status bar, and where it started.
    pull: Option<(TouchSlot, f64)>,
    /// The finger using the panel, and where it started.
    on_panel: Option<(TouchSlot, f64)>,
    /// The home gesture in progress: its slot and where it started (physical).
    swipe: Option<(TouchSlot, f64)>,
    keyboard: keyboard::Keyboard,
    /// The user wants the keyboard over apps.
    keyboard_on: bool,
    /// The keyboard key under a finger, and what it sent.
    held: Option<(TouchSlot, Option<keyboard::Stroke>)>,
    pressed_at: Instant,
    /// Telex on the on-screen keyboard.
    vietnamese: bool,
    composer: telex::Composer,
    /// Fingers that started on the status bar or keyboard: apps never hear of them.
    shell_slots: Vec<TouchSlot>,
    error: Option<String>,
}

impl State {
    fn set_screen(&mut self, on: bool, why: &str) {
        if on != self.screen_off {
            return;
        }
        if on {
            self.last_input = Instant::now();
            self.shell.set_status();
        } else {
            // whatever the finger was doing ends here
            self.swipe = None;
            self.shell.cancel();
            self.release_key();
            self.shell_slots.clear();
            if let Some(touch) = self.wl.seat.get_touch() {
                touch.cancel(self);
            }
            // disables the CRTC, so panel and display power domains go off
            if let Err(e) = self.surface.surface().clear() {
                eprintln!("screen off: {e}");
                return;
            }
            self.surface.reset_buffers();
            self.in_flight = false;
            self.set_locked(true);
        }
        self.screen_off = !on;
        self.redraw = on;
        println!("screen {} ({why})", if on { "on" } else { "off" });
    }

    fn set_locked(&mut self, locked: bool) {
        self.locked = locked;
        self.shell.set_locked(locked);
        self.panel = false;
        self.pull = None;
        self.on_panel = None;
        self.shell.set_panel(false);
        // what was on screen comes back with the unlock
        self.show_app(self.foreground);
    }

    fn show_app(&mut self, app: bool) {
        self.foreground = app;
        self.redraw = true;
        // the held key goes to the app that got it
        self.release_key();
        self.composer.reset();
        let seen = app && !self.locked;
        self.shell.set_app(seen, seen && self.keyboard_on);
        let focus = if app { self.wl.app() } else { None };
        if let Some(keyboard) = self.wl.seat.get_keyboard() {
            keyboard.set_focus(self, focus, SERIAL_COUNTER.next_serial());
        }
    }

    fn set_panel(&mut self, open: bool) {
        self.panel = open;
        self.on_panel = None;
        self.release_key();
        self.shell.set_panel(open);
        self.show_notes();
        if open {
            // the status bar loses the keyboard button under the panel
            self.shell.set_app(false, false);
            self.redraw = true;
        } else {
            self.show_app(self.foreground);
        }
    }

    fn toggle_keyboard(&mut self) {
        self.release_key();
        self.keyboard_on = !self.keyboard_on;
        self.shell.set_app(true, self.keyboard_on);
        self.wl.set_bottom(if self.keyboard_on { keyboard::HEIGHT / wayland::APP_SCALE } else { 0 });
        self.redraw = true;
    }

    /// A press and release, with Shift around it if asked.
    fn tap(&mut self, code: u32, shift: bool, time: u32) {
        if shift {
            self.send_key(keyboard::SHIFT, KeyState::Pressed, time);
        }
        self.send_key(code, KeyState::Pressed, time);
        self.send_key(code, KeyState::Released, time);
        if shift {
            self.send_key(keyboard::SHIFT, KeyState::Released, time);
        }
    }

    /// Runs a key past Telex. True if it was typed here already.
    fn compose(&mut self, key: &keyboard::Key, stroke: keyboard::Stroke, time: u32) -> bool {
        if !self.vietnamese {
            return false;
        }
        let mut chars = key.label.chars();
        let letter = match (chars.next(), chars.next()) {
            (Some(c), None) if c.is_ascii_alphabetic() && !stroke.ctrl => c,
            _ => {
                // Del stays in the word; anything else ends it
                if stroke.code == BACKSPACE && !stroke.ctrl {
                    self.composer.backspace();
                } else {
                    self.composer.reset();
                }
                return false;
            }
        };
        let edit = self.composer.push(letter);
        if edit.delete == 0 && edit.insert.chars().eq([letter]) {
            return false;
        }
        for _ in 0..edit.delete {
            self.tap(BACKSPACE, false, time);
        }
        for (code, shift) in edit.insert.chars().filter_map(telex::stroke) {
            self.tap(code, shift, time);
        }
        true
    }

    fn send_key(&mut self, code: u32, state: KeyState, time: u32) {
        let Some(keyboard) = self.wl.seat.get_keyboard() else { return };
        // XKB keycodes are evdev's plus 8
        keyboard.input::<(), _>(self, (code + 8).into(), state, SERIAL_COUNTER.next_serial(), time, |_, _, _| FilterResult::Forward);
    }

    fn press_key(&mut self, slot: TouchSlot, x: i32, y: i32, time: u32) {
        // one key at a time: the next finger ends the previous one
        self.release_key();
        let Some((key, stroke)) = self.keyboard.press(x, y) else { return };
        let stroke = stroke.filter(|s| !self.compose(&key, *s, time));
        if let Some(s) = stroke {
            for (held, code) in [(s.ctrl, keyboard::CTRL), (s.shift, keyboard::SHIFT), (true, s.code)] {
                if held {
                    self.send_key(code, KeyState::Pressed, time);
                }
            }
        }
        self.held = Some((slot, stroke));
        self.pressed_at = Instant::now();
        // sticky keys or the page may have changed; find the key again on what is shown now
        self.shell.set_keys(&self.keyboard);
        let shown = self.keyboard.keys().iter().position(|k| k.x == key.x && k.y == key.y);
        self.shell.set_held(shown);
    }

    fn release_key(&mut self) {
        let Some((_, stroke)) = self.held.take() else { return };
        if stroke.is_some() && self.pressed_at.elapsed() >= REPEAT {
            // the app repeated it, so what it shows is no longer known
            self.composer.reset();
        }
        if let Some(s) = stroke {
            let time = self.started.elapsed().as_millis() as u32;
            for (held, code) in [(true, s.code), (s.shift, keyboard::SHIFT), (s.ctrl, keyboard::CTRL)] {
                if held {
                    self.send_key(code, KeyState::Released, time);
                }
            }
        }
        self.shell.set_held(None);
    }

    /// A finger lifted or was taken away.
    fn end_touch(&mut self, slot: TouchSlot) -> bool {
        if self.swipe.is_some_and(|(s, _)| s == slot) {
            self.swipe = None;
        }
        if self.held.is_some_and(|(s, _)| s == slot) {
            self.release_key();
        }
        if self.pull.is_some_and(|(s, _)| s == slot) {
            self.pull = None;
        }
        if self.on_panel.is_some_and(|(s, _)| s == slot) {
            self.on_panel = None;
            self.shell.release();
        }
        let ours = self.shell_slots.contains(&slot);
        self.shell_slots.retain(|s| *s != slot);
        ours
    }

    fn show_notes(&mut self) {
        let Some(bus) = &self.bus else { return };
        let mut notes = bus.notes.lock().unwrap();
        if self.panel {
            notes.unseen = false;
        }
        self.shell.set_notes(notes.list(), notes.unseen);
    }

    fn launch(&mut self, index: usize) {
        self.running.retain_mut(|(_, c)| matches!(c.try_wait(), Ok(None)));
        let Some(app) = self.apps.get(index) else { return };
        if let Some((_, child)) = self.running.iter().find(|(id, _)| *id == app.id) {
            // no window yet: still starting
            if self.wl.raise(child.id()) {
                self.show_app(true);
            }
            return;
        }
        // apps share the shell's bus. A program run in a terminal gets its own: on the
        // shared one kgx hands it to an already running Terminal and exits
        let shared = self.bus.as_ref().filter(|_| !app.terminal);
        let mut command = if let Some(bus) = shared {
            let Some((program, args)) = app.command.split_first() else { return };
            let mut command = Command::new(program);
            command.args(args).env("DBUS_SESSION_BUS_ADDRESS", &bus.address);
            command
        } else {
            let mut command = Command::new("dbus-run-session");
            command.arg("--");
            if app.terminal {
                command.args(["kgx", "-e"]);
            }
            command.args(&app.command);
            command
        };
        command
            .env("WAYLAND_DISPLAY", &self.socket)
            .env("GDK_BACKEND", "wayland")
            .env("QT_QPA_PLATFORM", "wayland")
            .env("LANG", "C.UTF-8");
        if let Some(home) = std::env::var_os("HOME") {
            command.current_dir(home);
        }
        match command.spawn() {
            Ok(c) => self.running.push((app.id.clone(), c)),
            Err(e) => eprintln!("{}: {e}", app.id),
        }
    }

    /// The surface under a point of the app screen, and that surface's origin.
    fn under(&self, at: Point<f64, Logical>) -> Option<(WlSurface, Point<f64, Logical>)> {
        let root = self.wl.app()?;
        // apps live below the top strip
        let top: Point<i32, Logical> = (0, wayland::TOP).into();
        let at = at - top.to_f64();
        // later popups are on top
        let mut popups: Vec<_> = PopupManager::popups_for_surface(&root).collect();
        popups.reverse();
        popups
            .iter()
            .find_map(|(p, at_parent)| {
                under_from_surface_tree(p.wl_surface(), at, *at_parent - p.geometry().loc, WindowSurfaceType::ALL)
            })
            .or_else(|| under_from_surface_tree(&root, at, (0, 0), WindowSurfaceType::ALL))
            .map(|(s, origin)| (s, (origin + top).to_f64()))
    }

    fn app_elements(&mut self) -> Vec<WaylandSurfaceRenderElement<GlesRenderer>> {
        // while the panel is on its way, the app shows below it
        let covered = self.panel && self.shell.panel_progress() >= 1.0;
        let Some(root) = self.wl.app().filter(|_| self.foreground && !self.locked && !covered) else { return Vec::new() };
        let scale = f64::from(wayland::APP_SCALE);
        let mut out = Vec::new();
        let top: Point<i32, Logical> = (0, wayland::TOP).into();
        for (popup, at) in PopupManager::popups_for_surface(&root) {
            let at = (at - popup.geometry().loc + top).to_physical(wayland::APP_SCALE);
            // front to back: each newer popup goes before the older ones
            let mut e = render_elements_from_surface_tree(&mut self.renderer, popup.wl_surface(), at, scale, 1.0, Kind::Unspecified);
            e.append(&mut out);
            out = e;
        }
        out.extend(render_elements_from_surface_tree::<_, WaylandSurfaceRenderElement<GlesRenderer>>(
            &mut self.renderer, &root, top.to_physical(wayland::APP_SCALE), scale, 1.0, Kind::Unspecified,
        ));
        out
    }

    fn draw(&mut self) -> Result<(), Box<dyn Error>> {
        if let Some(index) = self.shell.launch.take() {
            self.launch(index);
        }
        if let Some(id) = self.shell.dismiss.take() {
            if let Some(bus) = &self.bus {
                bus.dismiss(id);
            }
            self.show_notes();
        }
        // in an app, what changes here is the status bar
        if self.shell.update(&mut self.renderer)? {
            self.redraw = true;
        }
        if self.screen_off || self.in_flight || !self.redraw {
            return Ok(());
        }
        // empty until the app has drawn something: keep showing home till then
        let elements = self.app_elements();
        let panel = self.shell.panel_progress().clamp(0.0, 1.0);
        let (mut buffer, _age) = self.surface.next_buffer()?;
        let sync = {
            let full = Rectangle::from_size(self.size);
            let mut target = self.renderer.bind(&mut buffer)?;
            let mut frame = self.renderer.render(&mut target, self.size, Transform::Normal)?;
            if elements.is_empty() {
                // GL draws bottom-up, the scanout buffer is top-down: flip
                let source = Rectangle::from_size((f64::from(self.size.w), f64::from(self.size.h)).into());
                frame.render_texture_from_to(&self.shell.texture, source, full, &[full], &[full], Transform::Flipped180, 1.0, None, &[])?;
            } else {
                frame.clear(Color32F::new(0.0, 0.0, 0.0, 1.0), &[full])?;
                draw_render_elements(&mut frame, f64::from(wayland::APP_SCALE), &elements, &[full])?;
                // status bar: the top of the Slint texture, which is upside down
                let height = wayland::TOP * wayland::APP_SCALE;
                let source = Rectangle::new(
                    (0.0, f64::from(self.size.h - height)).into(),
                    (f64::from(self.size.w), f64::from(height)).into(),
                );
                let bar = Rectangle::new((0, 0).into(), (self.size.w, height).into());
                let damage = [Rectangle::from_size(bar.size)];
                frame.render_texture_from_to(&self.shell.texture, source, bar, &damage, &[], Transform::Flipped180, 1.0, None, &[])?;
                if self.keyboard_on && !self.panel {
                    let height = keyboard::HEIGHT;
                    let source = Rectangle::new((0.0, 0.0).into(), (f64::from(self.size.w), f64::from(height)).into());
                    let keys = Rectangle::new((0, self.size.h - height).into(), (self.size.w, height).into());
                    let damage = [Rectangle::from_size(keys.size)];
                    frame.render_texture_from_to(&self.shell.texture, source, keys, &damage, &[], Transform::Flipped180, 1.0, None, &[])?;
                }
                // the sliding panel: only the rows it covers so far
                let rows = (f64::from(self.size.h - height) * f64::from(panel)) as i32;
                if rows > 0 {
                    let source = Rectangle::new(
                        (0.0, f64::from(self.size.h - height - rows)).into(),
                        (f64::from(self.size.w), f64::from(rows)).into(),
                    );
                    let sheet = Rectangle::new((0, height).into(), (self.size.w, rows).into());
                    let damage = [Rectangle::from_size(sheet.size)];
                    frame.render_texture_from_to(&self.shell.texture, source, sheet, &damage, &[], Transform::Flipped180, 1.0, None, &[])?;
                }
            }
            frame.finish()?
        };
        self.surface.queue_buffer(Some(sync), None, ())?;
        self.in_flight = true;
        self.redraw = false;
        if let Some(root) = self.wl.app().filter(|_| self.foreground && !self.locked && !self.panel) {
            let time = self.started.elapsed();
            let output = &self.wl.output;
            let popups = PopupManager::popups_for_surface(&root).map(|(p, _): (PopupKind, _)| p.wl_surface().clone());
            for surface in popups.chain([root.clone()]) {
                send_frames_surface_tree(&surface, output, time, Some(Duration::ZERO), |_, _| Some(output.clone()));
            }
        }
        Ok(())
    }

    fn touch_down(&mut self, slot: TouchSlot, at: Point<f64, Physical>, time: u32) {
        if self.locked {
            // nothing below hears of this finger
            self.shell_slots.push(slot);
            self.swipe = Some((slot, at.y));
            return;
        }
        if self.panel {
            // the shell's alone, one finger at a time
            self.shell_slots.push(slot);
            if self.on_panel.is_none() {
                self.on_panel = Some((slot, at.y));
                self.shell.touch((at.x as f32, at.y as f32), true);
            }
            return;
        }
        let bar = at.y < f64::from(wayland::TOP * wayland::APP_SCALE);
        if bar {
            self.pull = Some((slot, at.y));
        }
        if !self.foreground {
            if bar {
                self.shell_slots.push(slot);
                return;
            }
            return self.shell.touch((at.x as f32, at.y as f32), true);
        }
        if at.y > f64::from(self.size.h) - EDGE {
            self.swipe = Some((slot, at.y));
            return;
        }
        if bar {
            self.shell_slots.push(slot);
            if TOGGLE.contains(&at.x) {
                self.toggle_keyboard();
            } else if TOGGLE_VI.contains(&at.x) {
                self.vietnamese = !self.vietnamese;
                self.composer.reset();
                self.shell.set_vietnamese(self.vietnamese);
                self.redraw = true;
            }
            return;
        }
        let keys_top = f64::from(self.size.h - keyboard::HEIGHT);
        if self.keyboard_on && at.y >= keys_top {
            self.shell_slots.push(slot);
            self.press_key(slot, at.x as i32, (at.y - keys_top) as i32, time);
            return;
        }
        // the cursor may move
        self.composer.reset();
        let at = at.to_logical(f64::from(wayland::APP_SCALE));
        let focus = self.under(at);
        // a tap outside an open menu closes it
        if let Some(root) = self.wl.app() {
            let popups: Vec<_> = PopupManager::popups_for_surface(&root).map(|(p, _)| p).collect();
            let inside = focus.as_ref().is_some_and(|(s, _)| *s != root);
            if !popups.is_empty() && !inside {
                for popup in &popups {
                    if let PopupKind::Xdg(p) = popup {
                    p.send_popup_done();
                    }
                }
                return;
            }
        }
        if let Some(touch) = self.wl.seat.get_touch() {
            let serial = SERIAL_COUNTER.next_serial();
            touch.down(self, focus, &DownEvent { slot, location: at, serial, time });
            touch.frame(self);
        }
    }
}

/// The first card with a connected connector is the display controller.
fn find_card(session: &mut LibSeatSession) -> Result<(PathBuf, DrmDeviceFd, connector::Info), Box<dyn Error>> {
    for n in 0..4 {
        let path = PathBuf::from(format!("/dev/dri/card{n}"));
        if !path.exists() {
            continue;
        }
        let flags = OFlags::RDWR | OFlags::CLOEXEC | OFlags::NOCTTY | OFlags::NONBLOCK;
        let fd = DrmDeviceFd::new(DeviceFd::from(session.open(&path, flags)?));
        let Ok(res) = fd.resource_handles() else { continue };
        for handle in res.connectors() {
            let info = fd.get_connector(*handle, true)?;
            if info.state() == connector::State::Connected {
                return Ok((path, fd, info));
            }
        }
    }
    Err("no connected display".into())
}

fn main() -> Result<(), Box<dyn Error>> {
    let seconds: u64 = std::env::args().nth(1).and_then(|s| s.parse().ok()).unwrap_or(0);

    let (mut session, session_events) = LibSeatSession::new()?;
    let (path, fd, conn) = find_card(&mut session)?;
    let preferred = *conn.modes().first().ok_or("connector has no mode")?;
    let hz: Option<u32> = std::env::args().nth(2).and_then(|s| s.parse().ok());
    let mode = conn
        .modes()
        .iter()
        .copied()
        .find(|m| m.size() == preferred.size() && Some(m.vrefresh()) == hz)
        .unwrap_or(preferred);
    let res = fd.resource_handles()?;
    let crtc = conn
        .encoders()
        .iter()
        .filter_map(|e| fd.get_encoder(*e).ok())
        .flat_map(|e| res.filter_crtcs(e.possible_crtcs()))
        .next()
        .ok_or("no CRTC")?;

    let (mut drm, drm_events) = DrmDevice::new(fd.clone(), true)?;
    let gbm = GbmDevice::new(fd)?;
    // SAFETY: the GBM device outlives the display, and this is the only GL context on this thread.
    let egl = unsafe { EGLDisplay::new(gbm.clone())? };
    let mut renderer = unsafe { GlesRenderer::new(EGLContext::new(&egl)?)? };
    let formats = renderer.egl_context().dmabuf_render_formats().clone();
    let allocator = GbmAllocator::new(gbm, GbmBufferFlags::RENDERING | GbmBufferFlags::SCANOUT);
    let surface = GbmBufferedSurface::new(
        drm.create_surface(crtc, mode, &[conn.handle()])?,
        allocator,
        &[Fourcc::Xrgb8888, Fourcc::Argb8888],
        formats,
    )?;

    let (w, h) = mode.size();
    let size: Size<i32, Physical> = (i32::from(w), i32::from(h)).into();
    println!("{} {}x{}@{}", path.display(), w, h, mode.vrefresh());

    let mut events: EventLoop<State> = EventLoop::try_new()?;
    let handle = events.handle();
    handle.insert_source(session_events, |_, _, _| {})?;
    handle.insert_source(drm_events, |event, _, state: &mut State| match event {
        DrmEvent::VBlank(_) => {
            state.in_flight = false;
            if let Err(e) = state.surface.frame_submitted() {
                state.error = Some(e.to_string());
            }
        }
        DrmEvent::Error(e) => state.error = Some(e.to_string()),
    })?;

    let mut input = Libinput::new_with_udev(LibinputSessionInterface::from(session.clone()));
    input.udev_assign_seat(&session.seat()).map_err(|()| "cannot assign seat")?;
    handle.insert_source(LibinputInputBackend::new(input), |event, _, state: &mut State| {
        let size: Size<i32, Logical> = (state.size.w, state.size.h).into();
        let scale = f64::from(wayland::APP_SCALE);
        if let InputEvent::Keyboard { event } = &event {
            if event.key_code().raw() == KEY_POWER && event.state() == KeyState::Pressed {
                state.set_screen(state.screen_off, "power key");
            }
            return;
        }
        // touches on a dark screen do nothing
        if state.screen_off {
            return;
        }
        if matches!(event, InputEvent::TouchDown { .. } | InputEvent::TouchMotion { .. } | InputEvent::TouchUp { .. }) {
            state.last_input = Instant::now();
        }
        match &event {
            InputEvent::TouchDown { event } => {
                let p = event.position_transformed(size);
                state.touch_down(event.slot(), (p.x, p.y).into(), event.time_msec());
            }
            InputEvent::TouchMotion { event } => {
                let p = event.position_transformed(size);
                if let Some((slot, start)) = state.swipe {
                    if slot == event.slot() && start - p.y > SWIPE {
                        state.swipe = None;
                        if state.locked {
                            state.set_locked(false);
                        } else {
                            state.show_app(false);
                            // the rest of this swipe must not press what is now under it
                            state.shell_slots.push(slot);
                        }
                    }
                } else if let Some((_, start)) = state.on_panel.filter(|(s, _)| *s == event.slot()) {
                    if !SLIDER.contains(&start) && start - p.y > SWIPE {
                        state.shell.cancel();
                        state.set_panel(false);
                    } else {
                        state.shell.touch((p.x as f32, p.y as f32), true);
                    }
                } else if state.shell_slots.contains(&event.slot()) {
                    if let Some((slot, start)) = state.pull
                        && slot == event.slot()
                        && p.y - start > PULL
                    {
                        state.pull = None;
                        state.set_panel(true);
                    }
                } else if !state.foreground {
                    state.shell.touch((p.x as f32, p.y as f32), true);
                } else if let Some(touch) = state.wl.seat.get_touch() {
                    let location: Point<f64, Logical> = (p.x / scale, p.y / scale).into();
                    let focus = state.under(location);
                    touch.motion(state, focus, &MotionEvent { slot: event.slot(), location, time: event.time_msec() });
                    touch.frame(state);
                }
            }
            InputEvent::TouchUp { event } => {
                if state.end_touch(event.slot()) {
                    return;
                }
                if !state.foreground {
                    state.shell.release();
                }
                if let Some(touch) = state.wl.seat.get_touch() {
                    let serial = SERIAL_COUNTER.next_serial();
                    touch.up(state, &UpEvent { slot: event.slot(), serial, time: event.time_msec() });
                    touch.frame(state);
                }
            }
            InputEvent::TouchCancel { .. } => {
                state.swipe = None;
                state.pull = None;
                state.on_panel = None;
                state.shell.cancel();
                state.release_key();
                state.shell_slots.clear();
                if let Some(touch) = state.wl.seat.get_touch() {
                    touch.cancel(state);
                }
            }
            _ => {}
        }
    })?;

    let display: Display<State> = Display::new()?;
    let wl = wayland::Wayland::new(display.handle(), &renderer, size, mode.vrefresh())?;
    handle.insert_source(Generic::new(display, Interest::READ, Mode::Level), |_, display, state: &mut State| {
        // SAFETY: the display is not dropped while the source exists.
        unsafe { display.get_mut().dispatch_clients(state)? };
        Ok(PostAction::Continue)
    })?;
    let socket = ListeningSocketSource::new_auto()?;
    let name = socket.socket_name().to_string_lossy().into_owned();
    println!("socket {name}");
    handle.insert_source(socket, |stream, _, state: &mut State| state.wl.accept(stream))?;

    let shell = shell::Shell::new(&mut renderer, size)?;
    let (changed, changes) = ping::make_ping()?;
    handle.insert_source(changes, |_, _, state: &mut State| state.show_notes())?;
    let bus = notify::Bus::start(&name, changed).map_err(|e| eprintln!("notifications: {e}")).ok();
    handle.insert_source(Timer::from_duration(Duration::from_secs(1)), |_, _, state: &mut State| {
        if state.last_input.elapsed() >= IDLE {
            state.set_screen(false, "idle");
        }
        TimeoutAction::ToDuration(Duration::from_secs(1))
    })?;
    shell.set_status();
    shell.set_keys(&Default::default());
    handle.insert_source(Timer::from_duration(Duration::from_secs(2)), |_, _, state: &mut State| {
        state.shell.set_status();
        TimeoutAction::ToDuration(Duration::from_secs(2))
    })?;
    let apps = apps::installed();
    println!("{} apps", apps.len());
    shell.set_apps(&apps);
    let mut state = State {
        shell,
        renderer,
        surface,
        size,
        wl,
        socket: name,
        apps,
        running: Vec::new(),
        bus,
        started: Instant::now(),
        foreground: false,
        redraw: true,
        in_flight: false,
        screen_off: false,
        locked: false,
        last_input: Instant::now(),
        swipe: None,
        panel: false,
        pull: None,
        on_panel: None,
        keyboard: Default::default(),
        keyboard_on: false,
        held: None,
        pressed_at: Instant::now(),
        vietnamese: false,
        composer: Default::default(),
        shell_slots: Vec::new(),
        error: None,
    };

    // the on-screen keyboard's layout: US plus the Vietnamese letters
    if let Some(keyboard) = state.wl.seat.get_keyboard() {
        keyboard.set_keymap_from_string(&mut state, telex::keymap()).map_err(|e| format!("keymap: {e}"))?;
    }
    state.set_locked(true);

    let end = (seconds > 0).then(|| Instant::now() + Duration::from_secs(seconds));
    while end.is_none_or(|end| Instant::now() < end) {
        state.draw()?;
        state.wl.display.flush_clients()?;
        events.dispatch(end.map(|end| end.saturating_duration_since(Instant::now())), &mut state)?;
        state.wl.popups.cleanup();
        if let Some(e) = state.error.take() {
            return Err(e.into());
        }
    }
    for (_, child) in &mut state.running {
        let _ = child.kill();
    }
    Ok(())
}
