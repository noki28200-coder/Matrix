-- Выполняется в заранее выбранной базе данных.
CREATE TABLE IF NOT EXISTS game_solutions (
    id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT PRIMARY KEY,
    created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    rows_count INT UNSIGNED NOT NULL,
    cols_count INT UNSIGNED NOT NULL,
    method VARCHAR(64) NOT NULL,
    game_value DOUBLE NOT NULL,
    alpha DOUBLE NOT NULL,
    beta DOUBLE NOT NULL,
    payload JSON NOT NULL,
    schema_version INT UNSIGNED NOT NULL DEFAULT 1
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
