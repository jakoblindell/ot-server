local foodCondition = Condition(CONDITION_REGENERATION, CONDITIONID_DEFAULT)

function Player.feed(self, food)
	local condition = self:getCondition(CONDITION_REGENERATION, CONDITIONID_DEFAULT)
	if condition then
		condition:setTicks(condition:getTicks() + (food * 1000))
	else
		local vocation = self:getVocation()
		if not vocation then
			return nil
		end

		foodCondition:setTicks(food * 1000)
		foodCondition:setParameter(CONDITION_PARAM_HEALTHGAIN, vocation:getHealthGainAmount())
		foodCondition:setParameter(CONDITION_PARAM_HEALTHTICKS, vocation:getHealthGainTicks() * 1000)
		foodCondition:setParameter(CONDITION_PARAM_MANAGAIN, vocation:getManaGainAmount())
		foodCondition:setParameter(CONDITION_PARAM_MANATICKS, vocation:getManaGainTicks() * 1000)

		self:addCondition(foodCondition)
	end
	return true
end

function Player.getClosestFreePosition(self, position, extended)
	if self:getAccountType() >= ACCOUNT_TYPE_GOD then
		return position
	end
	return Creature.getClosestFreePosition(self, position, extended)
end

function Player.getDepotItems(self, depotId)
	return self:getDepotChest(depotId, true):getItemHoldingCount()
end

function Player.isNoVocation(self)
	return self:getVocation():getId() == 0
end

function Player.isSorcerer(self)
	return self:getVocation():getId() == 1 or self:getVocation():getId() == 5
end

function Player.isDruid(self)
	return self:getVocation():getId() == 2 or self:getVocation():getId() == 6
end

function Player.isPaladin(self)
	return self:getVocation():getId() == 3 or self:getVocation():getId() == 7
end

function Player.isKnight(self)
	return self:getVocation():getId() == 4 or self:getVocation():getId() == 8
end

function Player.isPremium(self)
	return self:getPremiumDays() > 0 or configManager.getBoolean(configKeys.FREE_PREMIUM)
end

function Player.sendCancelMessage(self, message)
	if type(message) == "number" then
		message = Game.getReturnMessage(message)
	end
	return self:sendTextMessage(MESSAGE_STATUS_SMALL, message)
end

function Player.isUsingOtClient(self)
	return self:getClient().os >= CLIENTOS_OTCLIENT_LINUX
end

-- Gives `count` of an item the way an NPC trade or monster loot does: one
-- stack of `count` if it is stackable, otherwise `count` items, each with its
-- normal charges. (Player:addItem(id, count) reads count as the charges of an
-- item that has charges.)
function Player.addItemAmount(self, itemId, count)
	if ItemType(itemId):isStackable() then
		return self:addItem(itemId, count)
	end
	return self:addItem(itemId, count, true, 0)
end

-- Player:sendExtendedOpcode(opcode, buffer) is implemented in C++
-- (ProtocolGame::sendExtendedOpcode): it also reaches the browser client,
-- which this Lua version (OTClient only) left out. A buffer over 8 KB goes in
-- parts that the client joins for opcodes it registered with
-- ProtocolGame.registerExtendedJSONOpcode.

APPLY_SKILL_MULTIPLIER = true
local addSkillTriesFunc = Player.addSkillTries
function Player.addSkillTries(...)
	APPLY_SKILL_MULTIPLIER = false
	local ret = addSkillTriesFunc(...)
	APPLY_SKILL_MULTIPLIER = true
	return ret
end

local addManaSpentFunc = Player.addManaSpent
function Player.addManaSpent(...)
	APPLY_SKILL_MULTIPLIER = false
	local ret = addManaSpentFunc(...)
	APPLY_SKILL_MULTIPLIER = true
	return ret
end

-- Corpse ownership: whether the player may use this corpse now (it is not
-- protected, or it is theirs or their party's). If not, says so the way
-- opening it does: "You are not the owner. You may <action> in N seconds."
function Player.mayUseCorpse(self, corpse, action)
	local left = self:getCorpseProtection(corpse)
	if left and left > 0 then
		self:sendCancelMessage(string.format("You are not the owner. You may %s in %d %s.", action, left, left == 1 and "second" or "seconds"))
		return false
	end
	return true
end
