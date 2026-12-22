-- The whole map without exploring it (ot-server#173): for players while
-- showFullMap is on (Admin > Config & rates), always for game masters and gods.
--
-- The client asks at login (extended opcode 106, "worldMap"). The answer is
-- {"worldMap":{"url":"/data/worldmap/<key>.otmm"}}: a minimap file the website
-- serves, under a name only those who may see it are told (made by
-- deploy/world-map.sh). No answer: the client shows what was explored.

WorldMap = WorldMap or {}

local function readKey()
	local file = io.open((os.getenv('GAME_FILES') or '/srv/game-files') .. '/worldmap/key', 'r')
	if not file then
		return nil
	end
	local key = file:read('*l')
	file:close()
	return key and key:match('^%x+$')
end

-- (made before the server starts, and only then)
local key = readKey()

function WorldMap.send(player)
	if not key then
		return
	end
	if configManager.getBoolean(configKeys.SHOW_FULL_MAP) or player:getGroup():getAccess() then
		player:sendExtendedOpcode(DailyHunts.OPCODE, json.encode({ worldMap = { url = '/data/worldmap/' .. key .. '.otmm' } }))
	end
end
