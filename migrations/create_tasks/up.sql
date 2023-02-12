CREATE TABLE "tasks" (
    "id" VARCHAR PRIMARY KEY NOT NULL UNIQUE,
    "title" VARCHAR,
    "description" VARCHAR,
    "due_date" VARCHAR,
    "completed" VARCHAR,
    "priority" INTEGER DEFAULT 9,
    "created" VARCHAR NOT NULL,
    "last_modified" VARCHAR NOT NULL,
    "modification_count" INTEGER NOT NULL DEFAULT 0,
    "list" INTEGER
)
