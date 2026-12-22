-- An item by its id or name, or nil
local function findItemType(text)
	text = text:match("^%s*(.-)%s*$")
	if text == "" then
		return nil
	end
	local itemType = ItemType(tonumber(text) or text)
	return itemType:getId() ~= 0 and itemType or nil
end

function onSay(player, words, param)
	if not player:getGroup():getAccess() then
		return true
	end

	if player:getAccountType() < ACCOUNT_TYPE_GOD then
		player:sendCancelMessage("Only a god account may create items.")
		return false
	end

	-- "plate armor, 5" or "plate armor 5" (the whole text first: a name may
	-- end with a number)
	local name, count = param:match("^(.-)%s*,%s*(%d*)%s*$")
	local itemType = findItemType(name or param)
	if not itemType and not name then
		name, count = param:match("^(.-)%s+(%d+)%s*$")
		itemType = name and findItemType(name)
	end
	if not itemType then
		player:sendCancelMessage(param:match("%S") and "There is no item with that id or name." or "Write an item's name or id, and how many: /i plate armor, 5")
		return false
	end

	local keynumber = 0
	count = tonumber(count)
	if count ~= nil then
		if itemType:isStackable() then
			count = math.min(10000, math.max(1, count))
		elseif itemType:isKey() then
			keynumber = count
			count = 1
		elseif not itemType:hasSubType() then
			count = math.min(100, math.max(1, count))
		else
			count = math.max(1, count)
		end
	else
		count = 1
	end

	local result = player:addItem(itemType:getId(), count)
	if result ~= nil then
		if not itemType:isStackable() then
			if type(result) == "table" then
				for _, item in ipairs(result) do
					if itemType:isKey() then
						item:setAttribute(ITEM_ATTRIBUTE_KEYNUMBER, keynumber)
					end
					item:decay()
				end
			else
				if itemType:isKey() then
					result:setAttribute(ITEM_ATTRIBUTE_KEYNUMBER, keynumber)
				end
				result:decay()
			end
		end

		player:getPosition():sendMagicEffect(CONST_ME_MAGIC_GREEN)
	end
	return false
end
