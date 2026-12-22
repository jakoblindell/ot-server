function onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end

	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		return false
	end
	
	local wanted = param:trim():lower()
	local raid
	for _, name in ipairs(Game.getRaids()) do
		if name:lower() == wanted then
			raid = name
		end
	end
	if not raid then
		player:sendTextMessage(MESSAGE_STATUS_CONSOLE_BLUE, "There is no raid called \"" .. param .. "\". Nothing was started.")
		return false
	end

	-- (only one raid runs at a time)
	if not Game.startRaid(raid) then
		player:sendTextMessage(MESSAGE_STATUS_CONSOLE_BLUE, "Another raid is still running. " .. raid .. " was not started.")
		return false
	end
	player:sendTextMessage(MESSAGE_STATUS_CONSOLE_BLUE, "Raid " .. raid .. " started.")
	return false
end
