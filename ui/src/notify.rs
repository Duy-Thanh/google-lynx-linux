//! The session bus the shell and its apps share, and the standard notification
//! service on it (org.freedesktop.Notifications).

use std::{
    collections::HashMap,
    error::Error,
    io::{BufRead, BufReader},
    os::unix::process::CommandExt,
    process::{Child, Command, Stdio},
    sync::{Arc, Mutex},
};

use smithay::reexports::calloop::ping::Ping;
use zbus::{blocking, interface, object_server::SignalEmitter, zvariant::OwnedValue};

use crate::notes::Notes;

const NAME: &str = "org.freedesktop.Notifications";
const PATH: &str = "/org/freedesktop/Notifications";

struct Server {
    notes: Arc<Mutex<Notes>>,
    changed: Ping,
}

#[interface(name = "org.freedesktop.Notifications")]
impl Server {
    #[allow(clippy::too_many_arguments)]
    fn notify(
        &self,
        app_name: String,
        replaces_id: u32,
        _app_icon: String,
        summary: String,
        body: String,
        _actions: Vec<String>,
        _hints: HashMap<String, OwnedValue>,
        _expire_timeout: i32,
    ) -> u32 {
        let id = self.notes.lock().unwrap().add(replaces_id, &app_name, &summary, &body);
        self.changed.ping();
        id
    }

    async fn close_notification(&self, id: u32, #[zbus(signal_emitter)] emitter: SignalEmitter<'_>) {
        if self.notes.lock().unwrap().remove(id) {
            self.changed.ping();
            // 3: closed by this call
            let _ = Self::notification_closed(&emitter, id, 3).await;
        }
    }

    fn get_capabilities(&self) -> Vec<String> {
        vec!["body".into(), "persistence".into()]
    }

    fn get_server_information(&self) -> (String, String, String, String) {
        ("lynx-ui".into(), "lynx".into(), env!("CARGO_PKG_VERSION").into(), "1.2".into())
    }

    #[zbus(signal)]
    async fn notification_closed(emitter: &SignalEmitter<'_>, id: u32, reason: u32) -> zbus::Result<()>;
}

pub struct Bus {
    /// DBUS_SESSION_BUS_ADDRESS for the apps.
    pub address: String,
    pub notes: Arc<Mutex<Notes>>,
    connection: blocking::Connection,
    daemon: Child,
}

impl Bus {
    /// `wayland` is for what the bus starts by itself.
    pub fn start(wayland: &str, changed: Ping) -> Result<Self, Box<dyn Error>> {
        let runtime = std::env::var("XDG_RUNTIME_DIR")?;
        let socket = format!("{runtime}/bus");
        // left over from a run that was killed
        let _ = std::fs::remove_file(&socket);
        let mut command = Command::new("dbus-daemon");
        command
            .args(["--session", "--nofork", "--print-address=1"])
            .arg(format!("--address=unix:path={socket}"))
            .env("WAYLAND_DISPLAY", wayland)
            .env("GDK_BACKEND", "wayland")
            .stdout(Stdio::piped());
        // SAFETY: prctl is async-signal-safe. The bus ends when the shell does.
        unsafe {
            command.pre_exec(|| {
                libc::prctl(libc::PR_SET_PDEATHSIG, libc::SIGTERM);
                Ok(())
            });
        }
        let mut daemon = command.spawn()?;
        let mut address = String::new();
        BufReader::new(daemon.stdout.take().ok_or("no bus output")?).read_line(&mut address)?;
        let address = address.trim().to_string();
        if address.is_empty() {
            return Err("the session bus did not start".into());
        }
        let notes = Arc::new(Mutex::new(Notes::default()));
        let connection = blocking::connection::Builder::address(address.as_str())?
            .serve_at(PATH, Server { notes: notes.clone(), changed })?
            .name(NAME)?
            .build()?;
        Ok(Bus { address, notes, connection, daemon })
    }

    /// The user threw one away.
    pub fn dismiss(&self, id: u32) {
        if self.notes.lock().unwrap().remove(id) {
            // 2: dismissed by the user
            if let Err(e) = self.connection.emit_signal(None::<()>, PATH, NAME, "NotificationClosed", &(id, 2u32)) {
                eprintln!("notification: {e}");
            }
        }
    }
}

impl Drop for Bus {
    fn drop(&mut self) {
        let _ = self.daemon.kill();
        let _ = self.daemon.wait();
    }
}
