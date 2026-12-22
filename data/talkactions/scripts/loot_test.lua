-- /loottest monster, kills: rolls the monster's loot that many times, with the
-- loot code of real kills, and shows what dropped. Nothing is placed on the map.
local DEFAULT_KILLS = 1000
local MAX_KILLS = 10000

function onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end

	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return false
	end

	local function say(text)
		player:sendTextMessage(MESSAGE_STATUS_CONSOLE_BLUE, text)
	end

	local split = param:split(",")
	local name = (split[1] or ""):trim()
	if name == "" then
		say("Usage: /loottest monster, kills (for example: /loottest dragon, 1000)")
		return false
	end

	local monsterType = MonsterType(name)
	if not monsterType then
		say("There is no monster called \"" .. name .. "\".")
		return false
	end

	local kills = DEFAULT_KILLS
	if split[2] then
		kills = tonumber(split[2])
		if not kills or kills < 1 or kills > MAX_KILLS or kills % 1 ~= 0 then
			say("Kills must be a whole number from 1 to " .. MAX_KILLS .. ".")
			return false
		end
	end

	local loot = monsterType:testLoot(kills)
	table.sort(loot, function(a, b)
		if a.drops ~= b.drops then
			return a.drops > b.drops
		end
		return a.itemId < b.itemId
	end)

	say(monsterType:getName() .. ", " .. kills .. " kills:" .. (#loot == 0 and " nothing dropped." or ""))
	for _, item in ipairs(loot) do
		local line = string.format("%s: %d times (%.1f%%)", ItemType(item.itemId):getName(), item.drops, item.drops / kills * 100)
		if item.total > item.drops then
			line = line .. ", " .. item.total .. " in total"
		end
		say(line)
	end
	return false
end
