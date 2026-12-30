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

slint::slint! {
    #[edition = "1.19"]
    export component Home inherits Window {
        in property <length> finger-x;
        in property <length> finger-y;
        in property <bool> down;
        background: #0d121f;
        Rectangle { x: 0; y: 0; width: 46px; height: 23px; background: red; }
        Text { y: 80px; width: 100%; horizontal-alignment: center; text: "lynx-ui"; font-size: 40px; color: white; }
        Text {
            y: 140px; width: 100%; horizontal-alignment: center; font-size: 18px; color: #9fb0d0;
            text: "x " + round(root.finger-x / 1px) + "  y " + round(root.finger-y / 1px);
        }
        Rectangle {
            x: root.finger-x - self.width / 2;
            y: root.finger-y - self.height / 2;
            width: 76px; height: 76px; border-radius: 18px;
            background: root.down ? #ff8c1a : #4db3ff;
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
        let shell = Shell { adapter, home, framebuffer, texture };
        shell.touch((size.width as f32 / 2.0, size.height as f32 / 2.0), false);
        Ok(shell)
    }

    /// `at` is in physical pixels.
    pub fn touch(&self, at: (f32, f32), down: bool) {
        let position = LogicalPosition::new(at.0 / SCALE, at.1 / SCALE);
        let was_down = self.home.get_down();
        let button = PointerEventButton::Left;
        self.adapter.window.dispatch_event(match (was_down, down) {
            (false, true) => WindowEvent::PointerPressed { position, button },
            (true, false) => WindowEvent::PointerReleased { position, button },
            _ => WindowEvent::PointerMoved { position },
        });
        self.home.set_finger_x(position.x);
        self.home.set_finger_y(position.y);
        self.home.set_down(down);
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
