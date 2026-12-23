-- The weight of an item with everything in it (ot-server#198), for our
-- client's item card: the client knows what an empty bag weighs, not what is
-- in a closed one.
--
-- The client asks (extended opcode 106) with "weight:<y>,<z>,<item id>": the
-- item's position in the protocol (x is always 65535), so an equipment slot
-- (y) or a place in an open container (y = 64 + container, z = place).
-- The answer is {"itemWeight":{"at":"<y>,<z>,<item id>","w":4080}}, in
-- hundredths of an oz. Only the player's own equipment and containers they
-- have open are answered, where looking gives the same weight.

ItemWeight = ItemWeight or {}

-- questions answered per character and second (the client asks when the mouse
-- rests on a container)
local PER_SECOND = 10
local asked = {} -- [guid] = { second, count }

local function allowed(player)
	local guid, now = player:getGuid(), os.time()
	local entry = asked[guid]
	if not entry or entry[1] ~= now then
		asked[guid] = { now, 1 }
		return true
	end
	entry[2] = entry[2] + 1
	return entry[2] <= PER_SECOND
end

local function find(player, y, z)
	if y >= 64 then
		local container = player:getContainerById(y - 64)
		return container and z < container:getSize() and container:getItem(z) or nil
	end
	if y >= CONST_SLOT_HEAD and y <= CONST_SLOT_AMMO then
		return player:getSlotItem(y)
	end
	return nil
end

function ItemWeight.send(player, question)
	local y, z, id = question:match('^(%d%d?),(%d%d?%d?),(%d%d?%d?%d?%d?)$')
	if not y or tonumber(y) > 79 or not allowed(player) then
		return
	end
	local item = find(player, tonumber(y), tonumber(z))
	if item and item:getId() == tonumber(id) then
		player:sendExtendedOpcode(DailyHunts.OPCODE, json.encode({ itemWeight = { at = question, w = item:getWeight() } }))
	end
end
