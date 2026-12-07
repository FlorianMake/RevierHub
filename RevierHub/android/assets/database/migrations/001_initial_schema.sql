CREATE TABLE IF NOT EXISTS sessions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    started_at DATETIME NOT NULL,
    ended_at DATETIME
);

CREATE TABLE IF NOT EXISTS trail_points (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    session_id INTEGER NOT NULL,
    lat REAL NOT NULL,
    lon REAL NOT NULL,
    timestamp DATETIME NOT NULL,
    dwell_seconds REAL DEFAULT 0,
    FOREIGN KEY(session_id) REFERENCES sessions(id)
);

CREATE TABLE IF NOT EXISTS hunting_areas (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    created_at DATETIME NOT NULL
);

CREATE TABLE IF NOT EXISTS hunting_area_vertices (
    area_id INTEGER NOT NULL,
    vertex_index INTEGER NOT NULL,
    lat REAL NOT NULL,
    lon REAL NOT NULL,
    PRIMARY KEY (area_id, vertex_index),
    FOREIGN KEY(area_id) REFERENCES hunting_areas(id) ON DELETE CASCADE
);
