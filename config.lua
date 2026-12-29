-- Custom
clientVersion = 792
knightCloseAttackDamageIncreasePercent = 15
paladinRangeAttackDamageIncreasePercent = 10
-- Min/Max rate spawn is a multiplication of the map spawntime in spawns.xml Regular monster spawn time is 600. The formula would be randomValue = random(600*100, 600*200) which varies between 60s and 120s
minRateSpawn = 100
maxRateSpawn = 200
-- Corpse ownership: for corpseOwnerTime seconds after the kill only the player
-- who did the most damage, or their party, may open a monster's corpse; others
-- get "You are not the owner.". After that anyone may open it, whatever stage
-- the corpse is in. Off: monsters drop the next corpse stage and anyone may
-- open it at once.
corpseOwnerEnabled = true
corpseOwnerTime = 10
-- Shared experience: a party whose leader switched it on shares every
-- monster's experience equally, as long as
--   - the lowest member's level is at least partyShareLevelSpan of the
--     highest's ("2/3": 120 shares with 80, not with 79; "0/1": any levels),
--   - everyone is on the leader's floor, within partyShareRange squares, and
--   - everyone attacked a monster or healed a member in the last
--     partyShareActiveMinutes minutes (0: no need to be active).
-- Such a kill gives partyShareBonus percent extra experience per member (the
-- leader counts), partyShareBonusMax percent at most, before it is divided.
partyShareLevelSpan = "2/3"
partyShareRange = 30
partyShareActiveMinutes = 2
partyShareBonus = 5
partyShareBonusMax = 20
uhTrap = true
ropeSpotBlock = false
showMonsterLoot = true
blockHeight = true
dropItems = false
-- Logging in as "King Tibianus" makes characters with players.fake_player = 1 log in over the next hour.
fakePlayersEnabled = false
-- Browser clients connect over WebSocket on the same ports. Behind a reverse
-- proxy on this machine or a private network, take the client address from
-- X-Forwarded-For (never enable this when the game ports are reachable directly).
trustForwardedFor = false

-- Combat settings
-- NOTE: valid values for worldType are: "pvp", "no-pvp" and "pvp-enforced"
worldType = "pvp"
hotkeyAimbotEnabled = true
protectionLevel = 1
pzLocked = 60000
removeChargesFromRunes = true
stairJumpExhaustion = 0
experienceByKillingPlayers = true
expFromPlayersLevelRange = 50
distanceWeaponsDropOnGround = true

-- Skull System
banLength = 2 * 24 * 60 * 60
whiteSkullTime = 15 * 60
redSkullTime = 2 * 24 * 60 * 60
killsDayRedSkull = 4
killsWeekRedSkull = 12
killsMonthRedSkull = 35
killsDayBanishment = 7
killsWeekBanishment = 18
killsMonthBanishment = 60

-- Connection Config
-- NOTE: maxPlayers set to 0 means no limit
ip = "127.0.0.1"
bindOnlyGlobalAddress = false
loginProtocolPort = 7171
gameProtocolPort = 7172
statusProtocolPort = 7171
maxPlayers = 0
motd = "Welcome to Elderwood!"
onePlayerOnlinePerAccount = true
allowClones = false
serverName = "Elderwood"
statusTimeout = 5000
replaceKickOnLogin = true
maxPacketsPerSecond = -1
autoStackCumulatives = true
moneyRate = 1

-- Deaths
-- NOTE: Leave deathLosePercent as -1 if you want to use the default
-- death penalty formula. For the old formula, set it to 10. For
-- no skill/experience loss, set it to 0.
deathLosePercent = 10

-- Houses
houseRentPeriod = "monthly"

-- Item Usage
timeBetweenActions = 200
timeBetweenExActions = 1000

-- Map
-- NOTE: set mapName WITHOUT .otbm at the end
mapName = "map"
mapAuthor = "CipSoft"
-- Players see the whole map without exploring it (game masters and gods always do)
showFullMap = false

-- MySQL
mysqlHost = "127.0.0.1"
mysqlUser = "root"
mysqlPass = ""
mysqlDatabase = "sabrehaven"
mysqlPort = 3306
mysqlSock = ""

-- Misc.
allowChangeOutfit = true
freePremium = false
kickIdlePlayerAfterMinutes = 15
maxMessageBuffer = 8

-- Character Rooking
-- Level threshold is the level requirement to teleport players back to newbie town
teleportNewbies = true
newbieTownId = 11
newbieLevelThreshold = 5

-- Rates
-- experienceStages: the experience rate depends on the level (data/XML/stages.xml)
-- and rateExp is not used. Off: rateExp at every level.
experienceStages = true
rateExp = 1
rateSkill = 3
rateLoot = 2
rateMagic = 2
rateSpawn = 0

-- Monsters
deSpawnRange = 2
deSpawnRadius = 50

-- Scripts
warnUnsafeScripts = true
convertUnsafeScripts = true

-- Startup
-- NOTE: defaultPriority only works on Windows and sets process
-- priority, valid values are: "normal", "above-normal", "high"
defaultPriority = "high"
startupDatabaseOptimization = true

-- Status server information
ownerName = ""
ownerEmail = ""
url = ""
location = ""
