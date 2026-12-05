CREATE TABLE IF NOT EXISTS trail_density_config (
    id INTEGER PRIMARY KEY CHECK (id = 1),
    cluster_size_meters INTEGER NOT NULL DEFAULT 35,
    minimum_sessions INTEGER NOT NULL DEFAULT 2,
    algorithm_version INTEGER NOT NULL DEFAULT 1,
    reference_latitude REAL NOT NULL DEFAULT 0,
    updated_at TEXT NOT NULL
);

INSERT OR IGNORE INTO trail_density_config (
    id,
    cluster_size_meters,
    minimum_sessions,
    algorithm_version,
    reference_latitude,
    updated_at
) VALUES (
    1,
    35,
    2,
    1,
    0,
    datetime('now')
);

CREATE TABLE IF NOT EXISTS trail_density_cells (
    cell_x INTEGER NOT NULL,
    cell_y INTEGER NOT NULL,
    latitude REAL NOT NULL,
    longitude REAL NOT NULL,
    sample_count INTEGER NOT NULL DEFAULT 0,
    visit_count INTEGER NOT NULL DEFAULT 0,
    distinct_session_count INTEGER NOT NULL DEFAULT 0,
    first_seen TEXT,
    last_seen TEXT,
    PRIMARY KEY (cell_x, cell_y)
);

CREATE TABLE IF NOT EXISTS trail_density_cell_sessions (
    cell_x INTEGER NOT NULL,
    cell_y INTEGER NOT NULL,
    session_id INTEGER NOT NULL,
    visit_count INTEGER NOT NULL DEFAULT 0,
    PRIMARY KEY (cell_x, cell_y, session_id),
    FOREIGN KEY (session_id) REFERENCES sessions(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS trail_density_processed_sessions (
    session_id INTEGER PRIMARY KEY,
    processed_at TEXT NOT NULL,
    FOREIGN KEY (session_id) REFERENCES sessions(id) ON DELETE CASCADE
);
