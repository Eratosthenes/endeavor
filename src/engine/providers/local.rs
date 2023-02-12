use std::{
    fs,
    path::{Path, PathBuf},
};

use diesel::{
    self,
    prelude::*,
    r2d2::{self, ConnectionManager},
    SqliteConnection,
};
use diesel_migrations::{embed_migrations, EmbeddedMigrations, MigrationHarness};
use gtk::{
    glib::{self, Object},
    prelude::*,
    subclass::prelude::*,
};
use once_cell::sync::Lazy;

pub use crate::{config, provider::prelude::*};

type Pool = r2d2::Pool<ConnectionManager<SqliteConnection>>;

static DB_PATH: Lazy<PathBuf> =
    Lazy::new(|| PathBuf::new().join(config::DATADIR).join("endeavour"));
const MIGRATIONS: EmbeddedMigrations = embed_migrations!("migrations/");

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

    let mut db = pool.get()?;
    db.run_pending_migrations(MIGRATIONS)
        .expect("Failed to setup database");

    Ok(pool)
}

mod imp {
    use async_trait::async_trait;
    use gtk::gio::ThemedIcon;

    use super::*;
    use crate::{schema, task::Task};

    pub struct LocalProvider {
        pool: Lazy<Pool>,
    }

    #[glib::object_subclass]
    impl ObjectSubclass for LocalProvider {
        const NAME: &'static str = "GtdLocalProvider";
        type Type = super::LocalProvider;
        type ParentType = Provider;

        fn new() -> Self {
            Self {
                pool: Lazy::new(|| {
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

    #[async_trait]
    impl ProviderImpl for LocalProvider {
        async fn create_task(&self, title: &str) -> Task {
            let task = Task::default();
            task.set_title(title);

            let mut connection = self.pool().get().expect("Could not access database");
            let fields = vec![(
                schema::tasks::dsl::id.eq(task.id()),
                schema::tasks::dsl::title.eq(task.title()),
                schema::tasks::dsl::description.eq(task.description()),
                schema::tasks::dsl::due_date.eq(task.due_date()),
                schema::tasks::dsl::completed.eq(task.completed()),
                schema::tasks::dsl::priority.eq(task.priority()),
                schema::tasks::dsl::created.eq(task.created()),
                schema::tasks::dsl::last_modified.eq(task.last_modified()),
                schema::tasks::dsl::modification_count.eq(task.modification_count()),
            )];

            diesel::insert_into(schema::tasks::dsl::tasks)
                .values(fields)
                .execute(&mut connection)
                .unwrap();

            task
        }
    }

    impl LocalProvider {
        fn pool(&self) -> Pool {
            self.pool.clone()
        }
    }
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
    use futures::executor::block_on;

    use super::*;

    #[test]
    fn test_save_task() {
        let provider = LocalProvider::default();
        block_on(provider.imp().create_task("Test Task"));
    }
}
