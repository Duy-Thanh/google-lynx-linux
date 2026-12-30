//! Step 2 (docs/ui.md): Slint home screen, fullscreen Wayland apps, swipe up for home.
//! Usage: lynx-ui [seconds] [refresh_hz]

mod shell;
mod wayland;

use std::{error::Error, path::PathBuf, process::{Child, Command}, time::{Duration, Instant}};

use smithay::{
    backend::{
        allocator::{Fourcc, gbm::{GbmAllocator, GbmBufferFlags, GbmDevice}},
        drm::{DrmDevice, DrmDeviceFd, DrmEvent, GbmBufferedSurface},
        egl::{EGLContext, EGLDisplay},
        input::{AbsolutePositionEvent, Event, InputEvent, TouchEvent, TouchSlot},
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
    input::touch::{DownEvent, MotionEvent, UpEvent},
    reexports::{
        calloop::{EventLoop, Interest, Mode, PostAction, generic::Generic, timer::{TimeoutAction, Timer}},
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

struct State {
    renderer: GlesRenderer,
    surface: Surface,
    size: Size<i32, Physical>,
    shell: shell::Shell,
    wl: wayland::Wayland,
    socket: String,
    children: Vec<Child>,
    started: Instant,
    /// The app is on screen, not the home screen.
    foreground: bool,
    redraw: bool,
    in_flight: bool,
    /// The home gesture in progress: its slot and where it started (physical).
    swipe: Option<(TouchSlot, f64)>,
    error: Option<String>,
}

impl State {
    fn show_app(&mut self, app: bool) {
        self.foreground = app;
        self.redraw = true;
        let focus = if app { self.wl.app() } else { None };
        if let Some(keyboard) = self.wl.seat.get_keyboard() {
            keyboard.set_focus(self, focus, SERIAL_COUNTER.next_serial());
        }
    }

    fn launch(&mut self) {
        if !self.wl.toplevels.is_empty() {
            return self.show_app(true);
        }
        self.children.retain_mut(|c| matches!(c.try_wait(), Ok(None)));
        if !self.children.is_empty() {
            return; // still starting
        }
        let child = Command::new("dbus-run-session")
            .args(["--", "kgx"])
            .env("WAYLAND_DISPLAY", &self.socket)
            .env("GDK_BACKEND", "wayland")
            .env("LANG", "C.UTF-8")
            .spawn();
        match child {
            Ok(c) => self.children.push(c),
            Err(e) => eprintln!("kgx: {e}"),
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
        let Some(root) = self.wl.app().filter(|_| self.foreground) else { return Vec::new() };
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
        if self.shell.launch.replace(false) {
            self.launch();
        }
        // in an app, what changes here is the status bar
        if self.shell.update(&mut self.renderer)? {
            self.redraw = true;
        }
        if self.in_flight || !self.redraw {
            return Ok(());
        }
        // empty until the app has drawn something: keep showing home till then
        let elements = self.app_elements();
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
            }
            frame.finish()?
        };
        self.surface.queue_buffer(Some(sync), None, ())?;
        self.in_flight = true;
        self.redraw = false;
        if let Some(root) = self.wl.app().filter(|_| self.foreground) {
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
        if !self.foreground {
            return self.shell.touch((at.x as f32, at.y as f32), true);
        }
        if at.y > f64::from(self.size.h) - EDGE {
            self.swipe = Some((slot, at.y));
            return;
        }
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
    let seconds: u64 = std::env::args().nth(1).and_then(|s| s.parse().ok()).unwrap_or(30);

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
                        state.show_app(false);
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
                state.swipe = None;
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
    shell.set_status();
    handle.insert_source(Timer::from_duration(Duration::from_secs(5)), |_, _, state: &mut State| {
        state.shell.set_status();
        TimeoutAction::ToDuration(Duration::from_secs(5))
    })?;
    let mut state = State {
        shell,
        renderer,
        surface,
        size,
        wl,
        socket: name,
        children: Vec::new(),
        started: Instant::now(),
        foreground: false,
        redraw: true,
        in_flight: false,
        swipe: None,
        error: None,
    };

    let end = Instant::now() + Duration::from_secs(seconds);
    while Instant::now() < end {
        state.draw()?;
        state.wl.display.flush_clients()?;
        events.dispatch(Some(end.saturating_duration_since(Instant::now())), &mut state)?;
        state.wl.popups.cleanup();
        if let Some(e) = state.error.take() {
            return Err(e.into());
        }
    }
    for child in &mut state.children {
        let _ = child.kill();
    }
    Ok(())
}
