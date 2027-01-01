use crate::citymap::ffi::SimulationSpeed;

const NANOS_PER_SECOND: u64 = 1_000_000_000;
// Match one game minute per 20 ms, the delay in the existing game loop.
// Speed values are in quarter units.
const NORMAL_MINUTES_PER_SECOND: u64 = 50;
const UNITS_PER_MINUTE: u64 = 4 * NANOS_PER_SECOND;
// Bound catch-up work after a stall or background tab resume.
const MAX_ELAPSED_NS: u64 = NANOS_PER_SECOND / 4;

pub(super) struct TimeControl {
    pub(super) paused: bool,
    pub(super) speed: SimulationSpeed,
    remainder: u64,
}

impl Default for TimeControl {
    fn default() -> Self {
        Self {
            paused: false,
            speed: SimulationSpeed::Normal,
            remainder: 0,
        }
    }
}

impl TimeControl {
    pub(super) fn cycle_speed(&mut self) {
        self.speed = match self.speed {
            SimulationSpeed::Normal => SimulationSpeed::Fast,
            SimulationSpeed::Fast => SimulationSpeed::VeryFast,
            SimulationSpeed::VeryFast => SimulationSpeed::Maximum,
            SimulationSpeed::Maximum => SimulationSpeed::Slow,
            _ => SimulationSpeed::Normal,
        };
    }

    pub(super) fn consume_elapsed(&mut self, elapsed_ns: u64) -> i32 {
        if self.paused {
            return 0;
        }
        let units = self.remainder
            + elapsed_ns.min(MAX_ELAPSED_NS)
                * NORMAL_MINUTES_PER_SECOND
                * u64::from(self.speed.repr);
        self.remainder = units % UNITS_PER_MINUTE;
        (units / UNITS_PER_MINUTE) as i32
    }
}

#[cfg(test)]
mod tests {
    use super::TimeControl;
    use crate::citymap::ffi::SimulationSpeed;

    #[test]
    fn cycles_from_normal_through_every_speed_while_paused() {
        let mut clock = TimeControl::default();
        clock.paused = true;
        for speed in [
            SimulationSpeed::Fast,
            SimulationSpeed::VeryFast,
            SimulationSpeed::Maximum,
            SimulationSpeed::Slow,
            SimulationSpeed::Normal,
        ] {
            clock.cycle_speed();
            assert!(clock.speed == speed);
            assert!(clock.paused);
        }
    }

    #[test]
    fn converts_all_five_speeds() {
        for (speed, expected) in [
            (SimulationSpeed::Slow, 25),
            (SimulationSpeed::Normal, 100),
            (SimulationSpeed::Fast, 200),
            (SimulationSpeed::VeryFast, 300),
            (SimulationSpeed::Maximum, 1000),
        ] {
            let mut clock = TimeControl::default();
            clock.speed = speed;
            let minutes: i32 = (0..8).map(|_| clock.consume_elapsed(250_000_000)).sum();
            assert_eq!(minutes, expected);
        }
    }

    #[test]
    fn preserves_fraction_and_matches_irregular_frame_partitions() {
        let mut split = TimeControl::default();
        let mut whole = TimeControl::default();
        split.speed = SimulationSpeed::Slow;
        whole.speed = SimulationSpeed::Slow;
        assert_eq!(split.consume_elapsed(79_999_999), 0);
        assert_eq!(split.consume_elapsed(1), 1);
        let minutes = 1 + split.consume_elapsed(34_000_000) + split.consume_elapsed(92_999_999);
        assert_eq!(minutes, whole.consume_elapsed(206_999_999));
        assert_eq!(split.remainder, whole.remainder);
    }

    #[test]
    fn holds_fraction_through_pause_and_applies_speed_to_future_time() {
        let mut clock = TimeControl::default();
        clock.speed = SimulationSpeed::Slow;
        assert_eq!(clock.consume_elapsed(48_000_000), 0);
        clock.paused = true;
        assert_eq!(clock.consume_elapsed(u64::MAX), 0);
        clock.speed = SimulationSpeed::Maximum;
        assert_eq!(clock.consume_elapsed(100_000_000), 0);
        clock.paused = false;
        assert_eq!(clock.consume_elapsed(799_999), 0);
        assert_eq!(clock.consume_elapsed(1), 1);
    }

    #[test]
    fn discards_elapsed_time_beyond_the_catch_up_limit() {
        let mut clock = TimeControl::default();
        clock.speed = SimulationSpeed::Maximum;
        assert_eq!(clock.consume_elapsed(u64::MAX), 125);
        assert_eq!(clock.consume_elapsed(0), 0);
    }
}
