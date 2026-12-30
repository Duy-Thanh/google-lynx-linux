//! Step 1b (docs/ui.md): own the panel through libseat and show the Slint UI.
//! Usage: lynx-ui [seconds] [refresh_hz]
//! Prints frame statistics for every touch stroke.

mod shell;

use std::{error::Error, path::PathBuf, time::{Duration, Instant}};

use smithay::{
    backend::{
        allocator::{Fourcc, gbm::{GbmAllocator, GbmBufferFlags, GbmDevice}},
        drm::{DrmDevice, DrmDeviceFd, DrmEvent, GbmBufferedSurface},
        egl::{EGLContext, EGLDisplay},
        input::{AbsolutePositionEvent, InputEvent},
        libinput::{LibinputInputBackend, LibinputSessionInterface},
        renderer::{Bind, Frame, Renderer, gles::GlesRenderer},
        session::{Session, libseat::LibSeatSession},
    },
    reexports::{
        calloop::EventLoop,
        drm::control::{Device as _, connector},
        input::Libinput,
        rustix::fs::OFlags,
    },
    utils::{DeviceFd, Physical, Point, Rectangle, Size, Transform},
};

type Surface = GbmBufferedSurface<GbmAllocator<DrmDeviceFd>, ()>;

struct State {
    renderer: GlesRenderer,
    surface: Surface,
    size: Size<i32, Physical>,
    shell: shell::Shell,
    finger: Point<i32, Physical>,
    down: bool,
    dirty: bool,
    in_flight: bool,
    frames: u64,
    period: Duration,
    queued_at: Instant,
    stroke: Option<(Instant, u64)>,
    late: u64,
    worst: Duration,
    error: Option<String>,
}

impl State {
    fn draw(&mut self) -> Result<(), Box<dyn Error>> {
        if self.dirty {
            self.shell.touch((self.finger.x as f32, self.finger.y as f32), self.down);
            self.dirty = false;
        }
        if self.in_flight || !self.shell.update(&mut self.renderer)? && self.frames > 0 {
            return Ok(());
        }
        let (mut buffer, _age) = self.surface.next_buffer()?;
        let sync = {
            let full = Rectangle::from_size(self.size);
            let mut target = self.renderer.bind(&mut buffer)?;
            let mut frame = self.renderer.render(&mut target, self.size, Transform::Normal)?;
            // GL draws bottom-up, the scanout buffer is top-down: flip
            let source = Rectangle::from_size((f64::from(self.size.w), f64::from(self.size.h)).into());
            frame.render_texture_from_to(&self.shell.texture, source, full, &[full], &[full], Transform::Flipped180, 1.0, None, &[])?;
            frame.finish()?
        };
        self.surface.queue_buffer(Some(sync), None, ())?;
        self.in_flight = true;
        self.queued_at = Instant::now();
        self.frames += 1;
        Ok(())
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
            // queued after the previous flip, so it should land within one period
            let wait = state.queued_at.elapsed();
            if state.stroke.is_some() {
                state.worst = state.worst.max(wait);
                if wait > state.period * 3 / 2 {
                    state.late += 1;
                }
            }
            if let Err(e) = state.surface.frame_submitted() {
                state.error = Some(e.to_string());
            }
        }
        DrmEvent::Error(e) => state.error = Some(e.to_string()),
    })?;

    let mut input = Libinput::new_with_udev(LibinputSessionInterface::from(session.clone()));
    input.udev_assign_seat(&session.seat()).map_err(|()| "cannot assign seat")?;
    handle.insert_source(LibinputInputBackend::new(input), move |event, _, state: &mut State| {
        let logical = (state.size.w, state.size.h).into();
        let position = match &event {
            InputEvent::TouchDown { event } => {
                state.down = true;
                state.stroke = Some((Instant::now(), state.frames));
                state.late = 0;
                state.worst = Duration::ZERO;
                Some(event.position_transformed(logical))
            }
            InputEvent::TouchMotion { event } => Some(event.position_transformed(logical)),
            InputEvent::TouchUp { .. } | InputEvent::TouchCancel { .. } => {
                state.down = false;
                state.dirty = true;
                if let Some((start, first)) = state.stroke.take() {
                    let (t, n) = (start.elapsed().as_secs_f64(), state.frames - first);
                    println!("stroke {t:.2}s frames {n} late {} worst {:.1}ms", state.late, state.worst.as_secs_f64() * 1e3);
                }
                None
            }
            _ => None,
        };
        if let Some(p) = position {
            state.finger = (p.x as i32, p.y as i32).into();
            state.dirty = true;
        }
    })?;

    let shell = shell::Shell::new(&mut renderer, size)?;
    let mut state = State {
        shell,
        renderer,
        surface,
        size,
        finger: (size.w / 2, size.h / 2).into(),
        down: false,
        dirty: true,
        in_flight: false,
        frames: 0,
        period: Duration::from_secs(1) / mode.vrefresh(),
        queued_at: Instant::now(),
        stroke: None,
        late: 0,
        worst: Duration::ZERO,
        error: None,
    };

    let end = Instant::now() + Duration::from_secs(seconds);
    while Instant::now() < end {
        state.draw()?;
        events.dispatch(Some(end.saturating_duration_since(Instant::now())), &mut state)?;
        if let Some(e) = state.error.take() {
            return Err(e.into());
        }
    }
    println!("frames {}", state.frames);
    Ok(())
}
