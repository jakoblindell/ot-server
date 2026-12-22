function onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end

	-- Players and NPCs only: a monster's name fits many, anywhere in the world
	-- (Creature() finds a player or NPC of that name before a monster)
	local creature = Creature(param)
	if not creature or creature:isMonster() then
		player:sendCancelMessage("A player or NPC with that name could not be found.")
		return false
	end

	local oldPosition = creature:getPosition()
	local newPosition = creature:getClosestFreePosition(player:getPosition(), false)
	if newPosition.x == 0 then
		player:sendCancelMessage("You can not teleport " .. creature:getName() .. ".")
		return false
	elseif creature:teleportTo(newPosition) then
		if not creature:isInGhostMode() then
			oldPosition:sendMagicEffect(CONST_ME_POFF)
			newPosition:sendMagicEffect(CONST_ME_TELEPORT)
		end
	end
	return false
end
