-- What the game server uses right now, written by the server itself
-- (data/globalevents/scripts/admin_commands.lua): "start" holds the settings
-- it started with, "now" the current ones. "now" is written at least every
-- 10 seconds, so an old updated_at means the server is not running.
CREATE TABLE IF NOT EXISTS site_server_state (
	name VARCHAR(16) NOT NULL PRIMARY KEY,
	settings TEXT NOT NULL,
	updated_at DATETIME NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
