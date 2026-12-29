function Party:onJoin(player)
	return true
end

function Party:onLeave(player)
	return true
end

function Party:onDisband()
	return true
end

-- exp: what each member gets, already divided and with the party bonus
-- (Party::shareExperience; settings partyShare... in config.lua)
function Party:onShareExperience(exp)
	return exp
end
