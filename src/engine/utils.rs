#![allow(dead_code)]

use std::{
    error::Error,
    fmt::{Display, Formatter},
};

use chrono::{
    format::{parse, Parsed, StrftimeItems},
    prelude::*,
};

/// A Generic Error object that can be used to return an `std::core::Error`
#[derive(Debug)]
pub struct GenericError {
    msg: Option<String>,
}
impl GenericError {
    fn new() -> Self {
        Self { msg: None }
    }

    fn new_with_message(msg: &str) -> Self {
        Self {
            msg: Some(msg.to_owned()),
        }
    }
}
impl Display for GenericError {
    fn fmt(&self, f: &mut Formatter<'_>) -> std::fmt::Result {
        f.write_str(
            &self
                .msg
                .clone()
                .unwrap_or("An unknown error occurred".to_owned()),
        )
    }
}
impl Error for GenericError {}

pub trait Iso8601
where
    Self: Sized,
{
    /// Returns an ISO 8601 date and time string such as `20230114T061747Z`.
    fn to_iso8601(&self) -> String;

    fn parse_from_iso8601(s: &str) -> Result<Self, Box<dyn Error>>;
}
impl Iso8601 for NaiveDateTime {
    fn to_iso8601(&self) -> String {
        self.format("%Y%m%dT%H%M%SZ").to_string()
    }

    /// Parses an ISO 8601 date and time string such as `20230114T061747Z`,
    /// then returns a new `NaiveDateTime`.
    fn parse_from_iso8601(s: &str) -> Result<Self, Box<dyn Error>> {
        let mut parsed = Parsed::new();
        parse(&mut parsed, s, StrftimeItems::new("%Y%m%dT%H%M%SZ"))?;
        match parsed.to_naive_datetime_with_offset(0) {
            Ok(ok) => Ok(ok),
            Err(err) => Err(Box::new(err)),
        } // no offset adjustment
    }
}
impl Iso8601 for DateTime<Utc> {
    fn to_iso8601(&self) -> String {
        self.format("%Y%m%dT%H%M%SZ").to_string()
    }

    fn parse_from_iso8601(s: &str) -> Result<Self, Box<dyn Error>> {
        let ndt = NaiveDateTime::parse_from_iso8601(s)?;
        let dt = Utc.from_utc_datetime(&ndt);
        Ok(dt)
    }
}
impl Iso8601 for DateTime<Local> {
    fn to_iso8601(&self) -> String {
        self.format("%Y%m%dT%H%M%SZ").to_string()
    }

    fn parse_from_iso8601(s: &str) -> Result<Self, Box<dyn Error>> {
        let ndt = NaiveDateTime::parse_from_iso8601(s)?;
        let dt = Local.from_local_datetime(&ndt).earliest();
        match dt {
            Some(ok) => Ok(ok),
            None => Err(Box::new(GenericError::new())),
        }
    }
}
