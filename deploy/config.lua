-- Container configuration: the repository's config.lua (copied to
-- config.base.lua) with deployment settings taken from the environment.
dofile("config.base.lua")

local function env(name, default)
	local value = os.getenv(name)
	if value == nil or value == "" then
		return default
	end
	return value
end

-- Address handed to desktop clients in the character list. Browser clients
-- ignore it and reuse the hostname they logged in with.
ip = env("PUBLIC_IP", "127.0.0.1")
bindOnlyGlobalAddress = false

-- Only the reverse proxy can reach the game ports inside the compose network,
-- so the client address it forwards can be trusted.
trustForwardedFor = true
-- Only our browser client (WebSocket) may log in; desktop clients (the
-- original 7.92 client, OTClient) are refused with a message pointing to
-- `url`. Set false to test with desktop clients or the load-test bots. (ot-server#38)
webClientOnly = true

-- The login RSA key (ot-server#17): our own, made by deploy/rsa-key.sh and
-- mounted as a Docker secret. The server refuses to start with the public
-- OpenTibia key from the repository.
rsaKeyFile = env("RSA_KEY_FILE", "/run/secrets/rsa_key")
rsaRequireOwnKey = true

-- Packets a connection may send per second (averaged over a few seconds)
-- before it is disconnected. Normal play, even fast hotkey use, stays far
-- below 25; a modified client flooding the server does not.
maxPacketsPerSecond = tonumber(env("MAX_PACKETS_PER_SECOND", "25"))

serverName = env("SERVER_NAME", serverName)
-- The website, shown in messages such as "This world is played in the browser"
url = env("SITE_URL", "https://" .. env("DOMAIN", "localhost"))
motd = env("MOTD", motd)

-- Rates, for testing (staging): whole numbers in .env. Without them the
-- rates of config.lua and the experience stages (data/XML/stages.xml) apply.
-- An experience rate replaces the stages: it is the same at every level.
local function rate(name)
	return tonumber(env(name, ""))
end
local testRateExp = rate("RATE_EXP")
if testRateExp then
	rateExp = testRateExp
	experienceStages = false
end
rateSkill = rate("RATE_SKILL") or rateSkill
rateMagic = rate("RATE_MAGIC") or rateMagic
rateLoot = rate("RATE_LOOT") or rateLoot

mysqlHost = env("DB_HOST", "db")
mysqlPort = tonumber(env("DB_PORT", "3306"))
mysqlUser = env("DB_USER", "sabrehaven")
mysqlPass = env("DB_PASSWORD", "")
mysqlDatabase = env("DB_NAME", "sabrehaven")
