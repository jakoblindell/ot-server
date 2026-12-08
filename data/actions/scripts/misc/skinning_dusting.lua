local config = {
	[5908] = {
		-- Minotaurs
		[4011] = {value = 25000, newItem = 5878},
		[4047] = {value = 25000, newItem = 5878},
		[4057] = {value = 25000, newItem = 5878},
		[4052] = {value = 25000, newItem = 5878},

		-- Low Class Lizards
		[4321] = {value = 25000, newItem = 5876},
		[4327] = {value = 25000, newItem = 5876},
		[4324] = {value = 25000, newItem = 5876},

		-- Dragons
		[4025] = {value = 25000, newItem = 5877},

		-- Dragon Lords
		[4062] = {value = 25000, newItem = 5948},

		-- Behemoths
		[4112] = {value = 35000, newItem = 5893},

		-- Bone Beasts
		[4212] = {value = 25000, newItem = 5925},
	},
	[5942] = {
		-- Demon
		[4097] = {value = 25000, newItem = 5906},

		-- Vampires
		[4137] = {value = 25000, newItem = 5905}
	}
}

-- Whether the player can carry what the tool may give (its weight against
-- the free capacity, then room in a hand or in the bags); if not, says so the
-- way a move that fails for that reason does
local function mayCarry(player, skin)
	local results = type(skin[1]) == 'table' and skin or {skin}
	for i = 1, #results do
		local id, amount = results[i].newItem, results[i].amount or 1
		local ret = RETURNVALUE_NOERROR
		if ItemType(id):getWeight(amount) > player:getFreeCapacity() then
			ret = RETURNVALUE_NOTENOUGHCAPACITY
		else
			ret = player:queryAddItem(id, amount) or RETURNVALUE_NOTPOSSIBLE
		end
		if ret ~= RETURNVALUE_NOERROR then
			player:sendCancelMessage(ret)
			return false
		end
	end
	return true
end

-- Into the bags or a hand, never onto the floor (mayCarry checked first)
local function give(player, skin)
	if not player:addItem(skin.newItem, skin.amount or 1, false) then
		player:sendCancelMessage(RETURNVALUE_NOTENOUGHROOM)
		return false
	end
	return true
end

function onUse(player, item, fromPosition, target, toPosition, isHotkey)
	local skin = config[item.itemid][target.itemid]
	if not skin then
		return false
	end

	if not player:mayUseCorpse(target, item.itemid == 5942 and 'stake it' or 'skin it') then
		return true
	end

	-- before the roll: a skin that cannot be carried leaves the corpse as it is
	if not mayCarry(player, skin) then
		return true
	end

	local random, effect, transform = math.random(1, 100000), CONST_ME_MAGIC_GREEN, true
	local sculpting = isInArray({7441, 7442, 7444, 7445}, target.itemid)
	if type(skin[1]) == 'table' then
		local _skin
		for i = 1, #skin do
			_skin = skin[i]
			if random <= _skin.value then
				if not give(player, _skin) then
					return true
				end
				if sculpting then
					effect = CONST_ME_HITAREA
				end
				break
			end
		end

	elseif random <= skin.value then
		if not give(player, skin) then
			return true
		end
		if sculpting then
			effect = CONST_ME_HITAREA
		end
	else
		if sculpting then
			player:say('The attempt of sculpting failed miserably.', TALKTYPE_MONSTER_SAY)
			effect = CONST_ME_HITAREA
		else
			effect = CONST_ME_POFF
		end
	end

	toPosition:sendMagicEffect(effect)
	if transform then
		target:transform(skin.after or target.itemid + 1)
		target:decay()
	end

	return true
end
