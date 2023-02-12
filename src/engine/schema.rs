// @generated automatically by Diesel CLI.

diesel::table! {
    tasks (id) {
        id -> Text,
        title -> Nullable<Text>,
        description -> Nullable<Text>,
        due_date -> Nullable<Text>,
        completed -> Nullable<Text>,
        priority -> Nullable<Integer>,
        created -> Text,
        last_modified -> Text,
        modification_count -> Integer,
        list -> Nullable<Integer>,
    }
}
