ALTER TABLE trail_density_config
    ADD COLUMN minimum_points INTEGER NOT NULL DEFAULT 250;

DELETE FROM trail_density_cell_sessions;
DELETE FROM trail_density_cells;
DELETE FROM trail_density_processed_sessions;
