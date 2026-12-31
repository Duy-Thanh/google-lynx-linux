//! The Wayland side: enough protocol for GTK apps, every toplevel fills the screen.

use std::{os::unix::{fs::MetadataExt, net::UnixStream}, sync::Arc};

use smithay::{
    backend::{
        allocator::dmabuf::Dmabuf,
        renderer::{ImportDma, gles::GlesRenderer, utils::on_commit_buffer_handler},
    },
    delegate_compositor, delegate_data_device, delegate_dmabuf, delegate_output, delegate_seat,
    delegate_shm, delegate_xdg_shell,
    desktop::{PopupKind, PopupManager},
    input::{Seat, SeatHandler, SeatState, pointer::CursorImageStatus},
    output::{Mode, Output, PhysicalProperties, Scale, Subpixel},
    reexports::{
        wayland_protocols::xdg::shell::server::xdg_toplevel,
        wayland_server::{
            Client, DisplayHandle, Resource,
            backend::{ClientData, ClientId, DisconnectReason},
            protocol::{wl_buffer::WlBuffer, wl_seat::WlSeat, wl_surface::WlSurface},
        },
    },
    utils::{Logical, Physical, Serial, Size, Transform},
    wayland::{
        buffer::BufferHandler,
        compositor::{CompositorClientState, CompositorHandler, CompositorState},
        dmabuf::{DmabufFeedbackBuilder, DmabufGlobal, DmabufHandler, DmabufState, ImportNotifier},
        output::{OutputHandler, OutputManagerState},
        selection::{
            SelectionHandler,
            data_device::{ClientDndGrabHandler, DataDeviceHandler, DataDeviceState, ServerDndGrabHandler, set_data_device_focus},
        },
        shell::xdg::{PopupSurface, PositionerState, ToplevelSurface, XdgShellHandler, XdgShellState},
        shm::{ShmHandler, ShmState},
    },
};

use crate::State;

/// Scale told to apps: 1080x2400 becomes 360x800.
pub const APP_SCALE: i32 = 3;
/// Height kept free above apps for the camera hole, later the status bar (132 px).
pub const TOP: i32 = 44;

pub struct Wayland {
    pub display: DisplayHandle,
    pub output: Output,
    pub seat: Seat<State>,
    pub popups: PopupManager,
    pub toplevels: Vec<ToplevelSurface>,
    app_size: Size<i32, Logical>,
    full: Size<i32, Logical>,
    compositor: CompositorState,
    xdg: XdgShellState,
    shm: ShmState,
    dmabuf: DmabufState,
    seats: SeatState<State>,
    data: DataDeviceState,
    _outputs: OutputManagerState,
}

/// The GPU's render node: clients must allocate there, not on the display controller.
fn render_device() -> u64 {
    let gpu = (128..132).find(|n| {
        std::fs::read_link(format!("/sys/class/drm/renderD{n}/device/driver"))
            .is_ok_and(|p| p.ends_with("panthor"))
    });
    std::fs::metadata(format!("/dev/dri/renderD{}", gpu.unwrap_or(128))).map_or(0, |m| m.rdev())
}

impl Wayland {
    pub fn new(dh: DisplayHandle, renderer: &GlesRenderer, size: Size<i32, Physical>, refresh_hz: u32) -> Result<Self, Box<dyn std::error::Error>> {
        let mut dmabuf = DmabufState::new();
        let feedback = DmabufFeedbackBuilder::new(render_device(), renderer.dmabuf_formats()).build()?;
        dmabuf.create_global_with_default_feedback::<State>(&dh, &feedback);

        let output = Output::new(
            "DSI-1".into(),
            PhysicalProperties { size: (65, 143).into(), subpixel: Subpixel::Unknown, make: "lynx".into(), model: "panel".into() },
        );
        output.create_global::<State>(&dh);
        let mode = Mode { size, refresh: refresh_hz as i32 * 1000 };
        output.change_current_state(Some(mode), Some(Transform::Normal), Some(Scale::Integer(APP_SCALE)), Some((0, 0).into()));
        output.set_preferred(mode);

        let mut seats = SeatState::new();
        let mut seat = seats.new_wl_seat(&dh, "seat0");
        seat.add_touch();
        seat.add_keyboard(Default::default(), 500, 25)?;

        Ok(Wayland {
            compositor: CompositorState::new::<State>(&dh),
            xdg: XdgShellState::new::<State>(&dh),
            shm: ShmState::new::<State>(&dh, vec![]),
            data: DataDeviceState::new::<State>(&dh),
            _outputs: OutputManagerState::new_with_xdg_output::<State>(&dh),
            app_size: (size.w / APP_SCALE, size.h / APP_SCALE - TOP).into(),
            full: (size.w / APP_SCALE, size.h / APP_SCALE).into(),
            popups: PopupManager::default(),
            toplevels: Vec::new(),
            display: dh,
            output,
            seat,
            seats,
            dmabuf,
        })
    }

    pub fn accept(&mut self, stream: UnixStream) {
        if let Err(e) = self.display.insert_client(stream, Arc::new(Connection::default())) {
            eprintln!("client: {e}");
        }
    }

    /// Keeps `bottom` logical pixels free below the apps, for the keyboard.
    pub fn set_bottom(&mut self, bottom: i32) {
        self.app_size = (self.full.w, self.full.h - TOP - bottom).into();
        for t in &self.toplevels {
            t.with_pending_state(|s| s.size = Some(self.app_size));
            t.send_pending_configure();
        }
    }

    /// Puts the windows of the process `root` started on top. False if it has none.
    pub fn raise(&mut self, root: u32) -> bool {
        let dh = self.display.clone();
        let (mine, mut rest): (Vec<_>, Vec<_>) = self.toplevels.drain(..).partition(|t| {
            let pid = t.wl_surface().client().and_then(|c| c.get_credentials(&dh).ok()).map(|c| c.pid);
            pid.is_some_and(|p| descends(p as u32, root))
        });
        let found = !mine.is_empty();
        rest.extend(mine);
        self.toplevels = rest;
        found
    }

    /// The app on screen: the newest toplevel raised or opened.
    pub fn app(&self) -> Option<WlSurface> {
        self.toplevels.last().map(|t| t.wl_surface().clone())
    }
}

/// Whether `pid` is `root` or one of its descendants.
fn descends(mut pid: u32, root: u32) -> bool {
    while pid > 1 {
        if pid == root {
            return true;
        }
        // "pid (name) state ppid ...", where the name may hold anything
        let Ok(stat) = std::fs::read_to_string(format!("/proc/{pid}/stat")) else { return false };
        let parent = stat.rsplit_once(')').and_then(|(_, rest)| rest.split_whitespace().nth(1));
        pid = parent.and_then(|p| p.parse().ok()).unwrap_or(0);
    }
    false
}

#[derive(Default)]
struct Connection {
    compositor: CompositorClientState,
}

impl ClientData for Connection {
    fn initialized(&self, _: ClientId) {}
    fn disconnected(&self, _: ClientId, _: DisconnectReason) {}
}

impl CompositorHandler for State {
    fn compositor_state(&mut self) -> &mut CompositorState {
        &mut self.wl.compositor
    }
    fn client_compositor_state<'a>(&self, client: &'a Client) -> &'a CompositorClientState {
        &client.get_data::<Connection>().expect("client without data").compositor
    }
    fn commit(&mut self, surface: &WlSurface) {
        on_commit_buffer_handler::<Self>(surface);
        self.wl.popups.commit(surface);
        if let Some(t) = self.wl.toplevels.iter().find(|t| t.wl_surface() == surface)
            && !t.is_initial_configure_sent()
        {
            t.send_configure();
        }
        if let Some(PopupKind::Xdg(p)) = self.wl.popups.find_popup(surface)
            && !p.is_initial_configure_sent()
            && let Err(e) = p.send_configure()
        {
            eprintln!("popup: {e}");
        }
        if self.foreground {
            self.redraw = true;
        }
    }
}

impl XdgShellHandler for State {
    fn xdg_shell_state(&mut self) -> &mut XdgShellState {
        &mut self.wl.xdg
    }
    fn new_toplevel(&mut self, surface: ToplevelSurface) {
        let size = self.wl.app_size;
        surface.with_pending_state(|s| {
            s.size = Some(size);
            // maximized and tiled, not fullscreen: fullscreen apps hide their header bar
            // until a pointer reaches the top edge, which a finger cannot do
            for state in [
                xdg_toplevel::State::Maximized,
                xdg_toplevel::State::TiledLeft,
                xdg_toplevel::State::TiledRight,
                xdg_toplevel::State::TiledTop,
                xdg_toplevel::State::TiledBottom,
            ] {
                s.states.set(state);
            }
            s.states.set(xdg_toplevel::State::Activated);
        });
        self.wl.output.enter(surface.wl_surface());
        self.wl.toplevels.push(surface);
        self.show_app(true);
    }
    fn toplevel_destroyed(&mut self, surface: ToplevelSurface) {
        let on_top = self.wl.toplevels.last() == Some(&surface);
        self.wl.toplevels.retain(|t| *t != surface);
        // closing an app leads home, not into another app
        let stay = self.wl.toplevels.last().is_some_and(|t| !on_top || t.wl_surface().id().same_client_as(&surface.wl_surface().id()));
        self.show_app(self.foreground && stay);
    }
    fn new_popup(&mut self, surface: PopupSurface, positioner: PositionerState) {
        surface.with_pending_state(|s| s.geometry = positioner.get_geometry());
        self.wl.output.enter(surface.wl_surface());
        if let Err(e) = self.wl.popups.track_popup(PopupKind::Xdg(surface)) {
            eprintln!("popup: {e}");
        }
    }
    fn popup_destroyed(&mut self, _: PopupSurface) {
        self.redraw = true;
    }
    fn grab(&mut self, _: PopupSurface, _: WlSeat, _: Serial) {}
    fn reposition_request(&mut self, surface: PopupSurface, positioner: PositionerState, token: u32) {
        surface.with_pending_state(|s| s.geometry = positioner.get_geometry());
        surface.send_repositioned(token);
    }
}

impl SeatHandler for State {
    type KeyboardFocus = WlSurface;
    type PointerFocus = WlSurface;
    type TouchFocus = WlSurface;
    fn seat_state(&mut self) -> &mut SeatState<Self> {
        &mut self.wl.seats
    }
    fn focus_changed(&mut self, seat: &Seat<Self>, focused: Option<&WlSurface>) {
        let dh = &self.wl.display;
        let client = focused.and_then(|s| dh.get_client(s.id()).ok());
        set_data_device_focus(dh, seat, client);
    }
    fn cursor_image(&mut self, _: &Seat<Self>, _: CursorImageStatus) {}
}

impl BufferHandler for State {
    fn buffer_destroyed(&mut self, _: &WlBuffer) {}
}
impl ShmHandler for State {
    fn shm_state(&self) -> &ShmState {
        &self.wl.shm
    }
}
impl DmabufHandler for State {
    fn dmabuf_state(&mut self) -> &mut DmabufState {
        &mut self.wl.dmabuf
    }
    fn dmabuf_imported(&mut self, _: &DmabufGlobal, dmabuf: Dmabuf, notifier: ImportNotifier) {
        if self.renderer.import_dmabuf(&dmabuf, None).is_ok() {
            let _ = notifier.successful::<State>();
        } else {
            notifier.failed();
        }
    }
}
impl SelectionHandler for State {
    type SelectionUserData = ();
}
impl DataDeviceHandler for State {
    fn data_device_state(&self) -> &DataDeviceState {
        &self.wl.data
    }
}
impl ClientDndGrabHandler for State {}
impl ServerDndGrabHandler for State {}
impl OutputHandler for State {}

delegate_compositor!(State);
delegate_xdg_shell!(State);
delegate_shm!(State);
delegate_dmabuf!(State);
delegate_seat!(State);
delegate_data_device!(State);
delegate_output!(State);
