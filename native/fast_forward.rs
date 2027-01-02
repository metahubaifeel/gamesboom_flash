//! Session-local fast-forward control shared with the in-game menu by a file.
//! The file is only a request: this module validates the speed and bounds polling.
use std::fs;
use std::path::PathBuf;
use std::time::{Duration, Instant};

const POLL_INTERVAL: Duration = Duration::from_millis(100);

pub struct FastForward {
    path: Option<PathBuf>,
    last_poll: Option<Instant>,
    speed: u32,
}

impl FastForward {
    pub fn from_env() -> Self {
        let path = std::env::var_os("GAMESBOOM_TURBO_FILE")
            .filter(|p| !p.is_empty())
            .map(PathBuf::from);
        Self { path, last_poll: None, speed: 1 }
    }

    /// Read at most every 100 ms. Unsupported values and partial/removed files
    /// return to normal speed instead of allowing an unbounded clock jump.
    pub fn refresh_at(&mut self, now: Instant) {
        if let Some(last) = self.last_poll {
            if now.saturating_duration_since(last) < POLL_INTERVAL {
                return;
            }
        }
        self.last_poll = Some(now);
        let Some(path) = &self.path else { self.speed = 1; return };
        let speed = fs::read_to_string(path)
            .ok()
            .and_then(|s| s.trim().parse::<u32>().ok())
            .filter(|n| matches!(n, 2 | 4))
            .unwrap_or(1);
        if speed != self.speed {
            self.speed = speed;
            eprintln!("[fast-forward] {}x", speed);
        }
    }

    pub fn multiplier(&self) -> u32 { self.speed }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn file_with(text: &str) -> (PathBuf, FastForward) {
        let path = std::env::temp_dir().join(format!(
            "gb-fast-forward-{}-{:?}.txt", std::process::id(), std::thread::current().id()
        ));
        fs::write(&path, text).unwrap();
        let ff = FastForward { path: Some(path.clone()), last_poll: None, speed: 1 };
        (path, ff)
    }

    #[test]
    fn only_supported_multipliers_are_accepted() {
        for (text, want) in [("2", 2), ("4\n", 4), ("1", 1), ("8", 1), ("", 1), ("2x", 1)] {
            let (path, mut ff) = file_with(text);
            ff.refresh_at(Instant::now());
            assert_eq!(ff.multiplier(), want, "request {text:?}");
            fs::remove_file(path).unwrap();
        }
    }

    #[test]
    fn refresh_is_throttled_and_missing_file_means_normal_speed() {
        let (path, mut ff) = file_with("2\n");
        let start = Instant::now();
        ff.refresh_at(start);
        assert_eq!(ff.multiplier(), 2);
        fs::write(&path, "4\n").unwrap();
        ff.refresh_at(start + Duration::from_millis(99));
        assert_eq!(ff.multiplier(), 2);
        ff.refresh_at(start + Duration::from_millis(100));
        assert_eq!(ff.multiplier(), 4);
        fs::remove_file(path).unwrap();
        ff.refresh_at(start + Duration::from_millis(200));
        assert_eq!(ff.multiplier(), 1);
    }

    #[test]
    fn no_environment_path_disables_fast_forward() {
        let mut ff = FastForward { path: None, last_poll: None, speed: 4 };
        ff.refresh_at(Instant::now());
        assert_eq!(ff.multiplier(), 1);
    }
}
