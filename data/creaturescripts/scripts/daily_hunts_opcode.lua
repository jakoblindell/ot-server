-- Daily hunts (ot-server#21): our client asks for the Tasks page (opcode 106)

-- How often (milliseconds) each request is answered per character, at most.
-- A request that comes sooner is answered once, when the interval has
-- passed, however many came in between, so the client still gets current
-- data. Our client asks for the journal when the hub's Journal opens, for the
-- character sheet when the Character button is pressed and for the status
-- when a tasks tab opens.
local INTERVALS = { journal = 5000, character = 2000, status = 1000, party = 1000 }

local senders = {
	-- "journal": the Journal's Quests and Chests (long lists, sent when asked)
	journal = function(player) Journal.send(player) end,
	-- "character": the hub's character sheet (ot-server#50)
	character = function(player) CharacterSheet.send(player) end,
	status = function(player) DailyHunts.sendStatus(player) end,
	-- "party": who is in the party and whether it shares experience
	-- (ot-server#25). Changes are sent by themselves; our client asks when
	-- it (re)connects.
	party = function(player) player:sendPartyStatus() end,
}

local lastAnswered = {} -- [request][guid] = os.mtime() of the last answer
local scheduled = {} -- [request][guid] = creature id the scheduled answer is for
for request in pairs(INTERVALS) do
	lastAnswered[request] = {}
	scheduled[request] = {}
end

local function answer(player, request)
	local guid, cid = player:getGuid(), player:getId()
	if scheduled[request][guid] == cid then
		return
	end

	local wait = (lastAnswered[request][guid] or 0) + INTERVALS[request] - os.mtime()
	if wait <= 0 then
		lastAnswered[request][guid] = os.mtime()
		senders[request](player)
		return
	end

	scheduled[request][guid] = cid
	addEvent(function()
		-- the character may have logged out, or in again (a new creature id)
		if scheduled[request][guid] ~= cid then
			return
		end
		scheduled[request][guid] = nil
		local target = Player(cid)
		if target then
			lastAnswered[request][guid] = os.mtime()
			senders[request](target)
		end
	end, wait)
end

function onExtendedOpcode(player, opcode, buffer)
	if opcode == DailyHunts.OPCODE then
		if buffer == 'journal' and Journal then
			answer(player, 'journal')
		elseif buffer == 'character' and CharacterSheet then
			answer(player, 'character')
		elseif buffer == 'party' then
			answer(player, 'party')
		-- "reportToken": a one-time token for a bug report (ot-server#48),
		-- with its own limit
		elseif buffer == 'reportToken' and ClientReports then
			ClientReports.issue(player)
		-- "worldMap": where to get the whole map (ot-server#173)
		elseif buffer == 'worldMap' then
			WorldMap.send(player)
		-- "weight:...": an item's weight with its contents (ot-server#198),
		-- with its own limit
		elseif buffer:sub(1, 7) == 'weight:' then
			ItemWeight.send(player, buffer:sub(8))
		else
			answer(player, 'status')
		end
	end
	return true
end
