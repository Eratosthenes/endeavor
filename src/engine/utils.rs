#![allow(dead_code)]

use anyhow::anyhow;
use chrono::{
    format::{parse, Parsed, StrftimeItems},
    prelude::*,
};

pub trait Iso8601
where
    Self: Sized,
{
    /// Returns an ISO 8601 date and time string such as `20230114T061747Z`.
    fn to_iso8601(&self) -> String;

    fn parse_from_iso8601(s: &str) -> anyhow::Result<Self>;
}
impl Iso8601 for NaiveDateTime {
    fn to_iso8601(&self) -> String {
        self.format("%Y%m%dT%H%M%SZ").to_string()
    }

    /// Parses an ISO 8601 date and time string such as `20230114T061747Z`,
    /// then returns a new `NaiveDateTime`.
    fn parse_from_iso8601(s: &str) -> anyhow::Result<Self> {
        let mut parsed = Parsed::new();
        parse(&mut parsed, s, StrftimeItems::new("%Y%m%dT%H%M%SZ"))?;
        match parsed.to_naive_datetime_with_offset(0) {
            Ok(ok) => Ok(ok),
            Err(err) => Err(err.into()),
        } // no offset adjustment
    }
}
impl Iso8601 for DateTime<Utc> {
    fn to_iso8601(&self) -> String {
        self.format("%Y%m%dT%H%M%SZ").to_string()
    }

    fn parse_from_iso8601(s: &str) -> anyhow::Result<Self> {
        let ndt = NaiveDateTime::parse_from_iso8601(s)?;
        let dt = Utc.from_utc_datetime(&ndt);
        Ok(dt)
    }
}
impl Iso8601 for DateTime<Local> {
    fn to_iso8601(&self) -> String {
        self.format("%Y%m%dT%H%M%SZ").to_string()
    }

    fn parse_from_iso8601(s: &str) -> anyhow::Result<Self> {
        let ndt = NaiveDateTime::parse_from_iso8601(s)?;
        let dt = Local.from_local_datetime(&ndt).earliest();
        match dt {
            Some(ok) => Ok(ok),
            None => Err(anyhow!("Could not parse String")),
        }
    }
}

pub mod tests {
    use gtk::glib::{MainContext, MainLoop};
    use once_cell::sync::Lazy;

    static MAINLOOP: Lazy<MainLoop> =
        Lazy::new(|| MainLoop::new(Some(&MainContext::default()), false));

    /// Runs a function inside the MainLoop.
    /// Use `main_loop.quit()` to exit the MainLoop
    pub fn run_in_main_loop<F>(func: F) -> MainLoop
    where
        F: FnOnce(MainLoop) + 'static,
    {
        let ctx = MainContext::default();
        let cloned_loop = MAINLOOP.clone();
        ctx.invoke_local(move || func(cloned_loop));
        MAINLOOP.run();
        MAINLOOP.clone()
    }
}
