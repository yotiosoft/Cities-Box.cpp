use crate::citymap::ffi::Weather;
use rand::{Rng, SeedableRng, rngs::StdRng};

const CHECK_INTERVAL_MINUTES: i32 = 3 * 60;

#[derive(Default)]
pub(super) struct WeatherCycle {
    elapsed_minutes: i32,
    precipitating: bool,
    rng: Option<StdRng>,
}

impl WeatherCycle {
    pub(super) fn condition(&self, temperature: i32) -> Weather {
        match (self.precipitating, temperature >= 3) {
            (false, _) => Weather::Sunny,
            (true, true) => Weather::Rain,
            (true, false) => Weather::Snow,
        }
    }

    pub(super) fn advance(&mut self, minutes: i32) {
        let rng = &mut self.rng;
        Self::advance_cycle(
            &mut self.elapsed_minutes,
            &mut self.precipitating,
            minutes,
            |odds| {
                rng.get_or_insert_with(StdRng::from_os_rng)
                    .random_range(0..odds)
            },
        );
    }

    #[cfg(test)]
    pub(super) fn advance_with_roll(&mut self, minutes: i32, roll: impl FnMut(u32) -> u32) {
        Self::advance_cycle(
            &mut self.elapsed_minutes,
            &mut self.precipitating,
            minutes,
            roll,
        );
    }

    fn advance_cycle(
        elapsed_minutes: &mut i32,
        precipitating: &mut bool,
        minutes: i32,
        mut roll: impl FnMut(u32) -> u32,
    ) {
        let elapsed = i64::from(*elapsed_minutes) + i64::from(minutes.max(0));
        *elapsed_minutes = (elapsed % i64::from(CHECK_INTERVAL_MINUTES)) as i32;
        for _ in 0..elapsed / i64::from(CHECK_INTERVAL_MINUTES) {
            let odds = if *precipitating { 2 } else { 4 };
            if roll(odds) == 0 {
                *precipitating = !*precipitating;
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::WeatherCycle;
    use crate::citymap::ffi::Weather;

    #[test]
    fn checks_every_three_hours_and_uses_current_temperature_during_precipitation() {
        let mut cycle = WeatherCycle::default();
        cycle.advance_with_roll(179, |_| panic!("weather check before three hours"));
        assert_eq!(cycle.condition(2), Weather::Sunny);
        cycle.advance_with_roll(1, |odds| {
            assert_eq!(odds, 4);
            0
        });
        assert_eq!(cycle.condition(2), Weather::Snow);
        assert_eq!(cycle.condition(3), Weather::Rain);
        assert_eq!(cycle.condition(2), Weather::Snow);
        let mut rolls = [1, 0].into_iter();
        cycle.advance_with_roll(360, |odds| {
            assert_eq!(odds, 2);
            rolls.next().unwrap()
        });
        assert_eq!(cycle.condition(3), Weather::Sunny);
        assert_eq!(cycle.elapsed_minutes, 0);
    }
}
