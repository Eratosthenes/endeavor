use std::{
    fs,
    path::{Path, PathBuf},
};

use diesel::{
    r2d2::{self, ConnectionManager},
    SqliteConnection,
};
use gtk::{
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};
use once_cell::sync::Lazy;

use crate::{config, provider::prelude::*};

static DB_PATH: Lazy<PathBuf> =
    Lazy::new(|| PathBuf::new().join(config::DATADIR).join("endeavour"));
type Pool = r2d2::Pool<ConnectionManager<SqliteConnection>>;

fn create_pool<P: AsRef<Path>>(path: P) -> anyhow::Result<Pool>
where
    P: Clone,
    PathBuf: From<P>,
{
    fs::create_dir_all(path.clone())?;
    let db_path = PathBuf::from(path).join("endeavour.db");
    if !db_path.exists() {
        fs::File::create(&db_path)?;
    }

    let manager = ConnectionManager::<SqliteConnection>::new(db_path.to_str().unwrap_or_default());
    let pool = r2d2::Pool::builder().build(manager)?;
    Ok(pool)
}

mod imp {
    use gtk::gio::ThemedIcon;

    use super::*;

    pub struct LocalProvider {
        _pool: Lazy<Pool>,
    }

    #[glib::object_subclass]
    impl ObjectSubclass for LocalProvider {
        const NAME: &'static str = "GtdLocalProvider";
        type Type = super::LocalProvider;
        type ParentType = Provider;

        fn new() -> Self {
            Self {
                _pool: Lazy::new(|| {
                    create_pool(&*DB_PATH).expect("Failed to create connection pool")
                }),
            }
        }
    }

    impl ObjectImpl for LocalProvider {
        fn constructed(&self) {
            let _self: Provider = self.obj().clone().upcast();

            _self.set_id("local");
            _self.set_name("On This Computer");
            _self.set_description("Local");
            _self.set_icon(ThemedIcon::new("computer-symbolic"));
        }
    }
    impl ProviderImpl for LocalProvider {}
}

glib::wrapper! {
    pub struct LocalProvider(ObjectSubclass<imp::LocalProvider>)
        @extends Provider;
}

impl Default for LocalProvider {
    fn default() -> Self {
        Object::new::<Self>()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn create_pool() -> Lazy<Pool> {
        Lazy::new(|| {
            let database = std::env::current_dir().unwrap();

            let pool = super::create_pool(database);

            assert!(pool.is_ok());

            pool.unwrap()
        })
    }

    // This has to be a separate function because #[test] has some bad bounds
    #[test]
    fn test_create_pool() {
        create_pool();
    }
}
