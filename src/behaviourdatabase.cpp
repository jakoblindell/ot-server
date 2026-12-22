/**
* Tibia GIMUD Server - a free and open-source MMORPG server emulator
* Copyright (C) 2019 Sabrehaven and Mark Samman <mark.samman@gmail.com>
*
* This program is free software; you can redistribute it and/or modify
* it under the terms of the GNU General Public License as published by
* the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program is distributed in the hope that it will be useful,
* but WITHOUT ANY WARRANTY; without even the implied warranty of
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License along
* with this program; if not, write to the Free Software Foundation, Inc.,
* 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
*/

#include "otpch.h"

#include "iologindata.h"
#include "behaviourdatabase.h"
#include "npc.h"
#include "player.h"
#include "game.h"
#include "spells.h"
#include "monster.h"
#include "scheduler.h"
#include "luascript.h"

extern Game g_game;
extern Monsters g_monsters;
extern Spells* g_spells;
extern LuaEnvironment g_luaEnvironment;

BehaviourDatabase::BehaviourDatabase(Npc * _npc) : npc(_npc) {
	topic = 0;
	clearExchangeValues();
	greetingValues = getExchangeValues();
	delay = 1000;
}

BehaviourDatabase::~BehaviourDatabase() {
	for (NpcBehaviour* behaviour : behaviourEntries) {
		delete behaviour;
	}
}

bool BehaviourDatabase::loadDatabase(ScriptReader& script)
{
	script.readSymbol('{');
	script.nextToken();
	while (true) {
		if (script.Token == ENDOFFILE) {
			break;
		}

		if (script.Token == SPECIAL && script.getSpecial() == '}') {
			break;
		}

		if (!loadBehaviour(script)) {
			return false;
		}
	}

	return true;
}

bool BehaviourDatabase::loadBehaviour(ScriptReader& script)
{
	NpcBehaviour* behaviour = new NpcBehaviour();

	if (!loadConditions(script, behaviour)) {
		return false;
	}

	if (script.Token != SPECIAL || script.getSpecial() != 'I') {
		script.error("'->' expected");
		delete behaviour;
		return false;
	}

	script.nextToken();
	if (!loadActions(script, behaviour)) {
		delete behaviour;
		return false;
	}

	// set this behaviour priority to condition size
	behaviour->priority += behaviour->conditions.size();

	if (priorityBehaviour) {
		priorityBehaviour->priority += behaviour->priority + 1;
		priorityBehaviour = nullptr;
	}

	// order it correctly
	auto it = std::lower_bound(behaviourEntries.begin(), behaviourEntries.end(), behaviour, compareBehaviour);
	behaviourEntries.insert(it, behaviour);

	// set previous behaviour (*) functionality
	previousBehaviour = behaviour;
	return true;
}

bool BehaviourDatabase::loadConditions(ScriptReader& script, NpcBehaviour* behaviour)
{
	while (true) {
		std::unique_ptr<NpcBehaviourCondition> condition(new NpcBehaviourCondition);

		bool searchTerm = false;
		if (script.Token == IDENTIFIER) {
			std::string identifier = script.getIdentifier();
			if (identifier == "address") {
				condition->situation = SITUATION_ADDRESS;
				behaviour->situation = SITUATION_ADDRESS;
				searchTerm = true;
			} else if (identifier == "busy") {
				condition->situation = SITUATION_BUSY;
				behaviour->situation = SITUATION_BUSY;
				searchTerm = true;
			} else if (identifier == "vanish") {
				condition->situation = SITUATION_VANISH;
				behaviour->situation = SITUATION_VANISH;
				searchTerm = true;
			} else if (identifier == "sorcerer") {
				condition->type = BEHAVIOUR_TYPE_SORCERER;
				searchTerm = true;
			} else if (identifier == "knight") {
				condition->type = BEHAVIOUR_TYPE_KNIGHT;
				searchTerm = true;
			} else if (identifier == "paladin") {
				condition->type = BEHAVIOUR_TYPE_PALADIN;
				searchTerm = true;
			} else if (identifier == "druid") {
				condition->type = BEHAVIOUR_TYPE_DRUID;
				searchTerm = true;
			} else if (identifier == "premium") {
				condition->type = BEHAVIOUR_TYPE_ISPREMIUM;
				searchTerm = true;
			} else if (identifier == "realpremium") {
				condition->type = BEHAVIOUR_TYPE_ISREALPREMIUM;
				searchTerm = true;
			} else if (identifier == "pvpenforced") {
				condition->type = BEHAVIOUR_TYPE_PVPENFORCED;
				searchTerm = true;
			} else if (identifier == "female") {
				condition->type = BEHAVIOUR_TYPE_FEMALE;
				searchTerm = true;
			} else if (identifier == "male") {
				condition->type = BEHAVIOUR_TYPE_MALE;
				searchTerm = true;
			} else if (identifier == "pzblock") {
				condition->type = BEHAVIOUR_TYPE_PZLOCKED;
				searchTerm = true;
			} else if (identifier == "pzfree") {
				condition->type = BEHAVIOUR_TYPE_PZFREE;
				searchTerm = true;
			} else if (identifier == "promoted") {
				condition->type = BEHAVIOUR_TYPE_PROMOTED;
				searchTerm = true;
			}
		} else if (script.Token == STRING) {
			const std::string keyString = asLowerCaseString(script.getString());
			condition->setCondition(BEHAVIOUR_TYPE_STRING, 0, keyString);
			behaviour->priority += keyString.length();

			searchTerm = true;
		} else if (script.Token == SPECIAL) {
			if (script.getSpecial() == '!') {
				condition->setCondition(BEHAVIOUR_TYPE_NOP, 0, "");
				searchTerm = true;

				// set this one for behaviour
				priorityBehaviour = behaviour;
			} else if (script.getSpecial() == '%') {
				condition->setCondition(BEHAVIOUR_TYPE_MESSAGE_COUNT, script.readNumber(), "");
				searchTerm = true;
			} else if (script.getSpecial() == '$') {
				condition->setCondition(BEHAVIOUR_TYPE_MESSAGE_COUNT_NO_LIMIT, script.readNumber(), "");
				searchTerm = true;
			} else if (script.getSpecial() == ',') {
				script.nextToken();
				continue;
			} else {
				break;
			}
		}

		// relational operation search
		if (!searchTerm) {
			condition->type = BEHAVIOUR_TYPE_OPERATION;
			NpcBehaviourNode* headNode = readValue(script);
			NpcBehaviourNode* nextNode = readFactor(script, headNode);

			// relational operators
			if (script.Token != SPECIAL) {
				script.error("relational operator expected");
				delete nextNode;
				return false;
			}

			NpcBehaviourOperator_t operatorType;
			switch (script.getSpecial()) {
			case '<':
				operatorType = BEHAVIOUR_OPERATOR_LESSER_THAN;
				break;
			case '=':
				operatorType = BEHAVIOUR_OPERATOR_EQUALS;
				break;
			case '>':
				operatorType = BEHAVIOUR_OPERATOR_GREATER_THAN;
				break;
			case 'G':
				operatorType = BEHAVIOUR_OPERATOR_GREATER_OR_EQUALS;
				break;
			case 'N':
				operatorType = BEHAVIOUR_OPERATOR_NOT_EQUALS;
				break;
			case 'L':
				operatorType = BEHAVIOUR_OPERATOR_LESSER_OR_EQUALS;
				break;
			default:
				script.error("relational operator expected");
				delete nextNode;
				return false;
			}

			script.nextToken();
			headNode = new NpcBehaviourNode();
			headNode->type = BEHAVIOUR_TYPE_OPERATION;
			headNode->number = operatorType;
			headNode->left = nextNode;
			nextNode = readValue(script);
			nextNode = readFactor(script, nextNode);
			headNode->right = nextNode;

			condition->expression = headNode;
		} else {
			script.nextToken();
		}

		behaviour->conditions.push_back(condition.release());
	}

	return true;
}

bool BehaviourDatabase::loadActions(ScriptReader& script, NpcBehaviour* behaviour)
{
	while (true) {
		std::unique_ptr<NpcBehaviourAction> action(new NpcBehaviourAction);
		NpcBehaviourParameterSearch_t searchType = BEHAVIOUR_PARAMETER_NONE;

		if (script.Token == STRING) {
			action->type = BEHAVIOUR_TYPE_STRING;
			action->string = script.getString();
		} else if (script.Token == IDENTIFIER) {
			std::string identifier = script.getIdentifier();
			if (identifier == "idle") {
				action->type = BEHAVIOUR_TYPE_IDLE;
			} else if (identifier == "nop") {
				action->type = BEHAVIOUR_TYPE_NOP;
			} else if (identifier == "queue") {
				action->type = BEHAVIOUR_TYPE_QUEUE;
			} else if (identifier == "createmoney") {
				action->type = BEHAVIOUR_TYPE_CREATEMONEY;
			} else if (identifier == "deletemoney") {
				action->type = BEHAVIOUR_TYPE_DELETEMONEY;
			} else if (identifier == "promote") {
				action->type = BEHAVIOUR_TYPE_PROMOTE;
			} else if (identifier == "topic") {
				action->type = BEHAVIOUR_TYPE_TOPIC;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "price") {
				action->type = BEHAVIOUR_TYPE_PRICE;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "amount") {
				action->type = BEHAVIOUR_TYPE_AMOUNT;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "data") {
				action->type = BEHAVIOUR_TYPE_DATA;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "type") {
				action->type = BEHAVIOUR_TYPE_ITEM;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "string") {
				action->type = BEHAVIOUR_TYPE_TEXT;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "hp") {
				action->type = BEHAVIOUR_TYPE_HEALTH;
				searchType = BEHAVIOUR_PARAMETER_ASSIGN;
			} else if (identifier == "withdraw") {
				action->type = BEHAVIOUR_TYPE_WITHDRAW;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "guildwithdraw") {
				action->type = BEHAVIOUR_TYPE_GUILDWITHDRAW;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "deposit") {
				action->type = BEHAVIOUR_TYPE_DEPOSIT;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "guilddeposit") {
				action->type = BEHAVIOUR_TYPE_GUILDDEPOSIT;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "transfer") {
				action->type = BEHAVIOUR_TYPE_TRANSFER;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "bless") {
				action->type = BEHAVIOUR_TYPE_BLESS;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "effectme") {
				action->type = BEHAVIOUR_TYPE_EFFECTME;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "effectopp") {
				action->type = BEHAVIOUR_TYPE_EFFECTOPP;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "create") {
				action->type = BEHAVIOUR_TYPE_CREATE;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "delete") {
				action->type = BEHAVIOUR_TYPE_DELETE;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "deleteamount") {
				action->type = BEHAVIOUR_TYPE_DELETEAMOUNT;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "teachspell") {
				action->type = BEHAVIOUR_TYPE_TEACHSPELL;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "town") {
				action->type = BEHAVIOUR_TYPE_TOWN;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "profession") {
				action->type = BEHAVIOUR_TYPE_PROFESSION;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "experience") {
				action->type = BEHAVIOUR_TYPE_EXPERIENCE;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "summon") {
				action->type = BEHAVIOUR_TYPE_SUMMON;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "burning") {
				action->type = BEHAVIOUR_TYPE_BURNING;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "drunk") {
				action->type = BEHAVIOUR_TYPE_BURNING;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "setquestvalue") {
				action->type = BEHAVIOUR_TYPE_QUESTVALUE;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "setexpiringquestvalue") {
				action->type = BEHAVIOUR_TYPE_EXPIRINGQUESTVALUE;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "addoutfitaddon") {
				action->type = BEHAVIOUR_TYPE_ADDOUTFITADDON;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "addoutfit") {
				action->type = BEHAVIOUR_TYPE_ADDOUTFIT;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "poison") {
				action->type = BEHAVIOUR_TYPE_POISON;
				searchType = BEHAVIOUR_PARAMETER_TWO;
			} else if (identifier == "teleport") {
				action->type = BEHAVIOUR_TYPE_TELEPORT;
				searchType = BEHAVIOUR_PARAMETER_THREE;
			} else if (identifier == "script") {
				action->type = BEHAVIOUR_TYPE_SCRIPT;
				searchType = BEHAVIOUR_PARAMETER_ONE;
			} else if (identifier == "createcontainer") {
				action->type = BEHAVIOUR_TYPE_CREATECONTAINER;
				searchType = BEHAVIOUR_PARAMETER_THREE;
			} else {
				script.error("illegal action term");
				return false;
			}
		} else if (script.Token == SPECIAL) {
			if (script.getSpecial() == '*') {
				if (previousBehaviour == nullptr) {
					script.error("no previous pattern");
					return false;
				}

				for (NpcBehaviourAction* actionCopy : previousBehaviour->actions) {
					behaviour->actions.push_back(actionCopy->clone());
				}
				script.nextToken();
				return true;
			}
		}

		if (searchType == BEHAVIOUR_PARAMETER_ASSIGN) {
			script.readSymbol('=');
			script.nextToken();
			NpcBehaviourNode* headNode = readValue(script);
			NpcBehaviourNode* nextNode = readFactor(script, headNode);
			action->expression = nextNode;
		} else if (searchType == BEHAVIOUR_PARAMETER_ONE) {
			script.readSymbol('(');
			script.nextToken();
			NpcBehaviourNode* headNode = readValue(script);
			NpcBehaviourNode* nextNode = readFactor(script, headNode);
			action->expression = nextNode;
			if (script.Token != SPECIAL || script.getSpecial() != ')') {
				script.error("')' expected");
				return false;
			}
			script.nextToken();
		} else if (searchType == BEHAVIOUR_PARAMETER_TWO) {
			script.readSymbol('(');
			script.nextToken();
			NpcBehaviourNode* headNode = readValue(script);
			NpcBehaviourNode* nextNode = readFactor(script, headNode);
			action->expression = nextNode;
			if (script.Token != SPECIAL || script.getSpecial() != ',') {
				script.error("',' expected");
				return false;
			}
			script.nextToken();
			headNode = readValue(script);
			nextNode = readFactor(script, headNode);
			action->expression2 = nextNode;
			if (script.Token != SPECIAL || script.getSpecial() != ')') {
				script.error("')' expected");
				return false;
			}
			script.nextToken();
		} else if (searchType == BEHAVIOUR_PARAMETER_THREE) {
			script.readSymbol('(');
			script.nextToken();
			NpcBehaviourNode* headNode = readValue(script);
			NpcBehaviourNode* nextNode = readFactor(script, headNode);
			action->expression = nextNode;
			if (script.Token != SPECIAL || script.getSpecial() != ',') {
				script.error("',' expected");
				return false;
			}
			script.nextToken();
			headNode = readValue(script);
			nextNode = readFactor(script, headNode);
			action->expression2 = nextNode;
			if (script.Token != SPECIAL || script.getSpecial() != ',') {
				script.error("',' expected");
				return false;
			}
			script.nextToken();
			headNode = readValue(script);
			nextNode = readFactor(script, headNode);
			action->expression3 = nextNode;
			if (script.Token != SPECIAL || script.getSpecial() != ')') {
				script.error("')' expected");
				return false;
			}
			script.nextToken();
		} else {
			script.nextToken();
		}

		behaviour->actions.push_back(action.release());

		if (script.Token == SPECIAL) {
			if (script.getSpecial() == ',') {
				script.nextToken();
				continue;
			}
		}

		break;
	}

	return true;
}

NpcBehaviourNode* BehaviourDatabase::readValue(ScriptReader& script)
{
	if (script.Token == NUMBER) {
		NpcBehaviourNode* node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_NUMBER;
		node->number = script.getNumber();
		script.nextToken();
		return node;
	}

	if (script.Token == STRING) {
		NpcBehaviourNode* node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_STRING;
		node->string = asLowerCaseString(script.getString());
		script.nextToken();
		return node;
	}

	if (script.Token == SPECIAL) {
		if (script.getSpecial() == '%') {
			NpcBehaviourNode* node = new NpcBehaviourNode();
			node->type = BEHAVIOUR_TYPE_MESSAGE_COUNT;
			node->number = script.readNumber();
			script.nextToken();
			return node;
		}

		if (script.getSpecial() == '$') {
			NpcBehaviourNode* node = new NpcBehaviourNode();
			node->type = BEHAVIOUR_TYPE_MESSAGE_COUNT_NO_LIMIT;
			node->number = script.readNumber();
			script.nextToken();
			return node;
		}

		script.error("illegal character");
		return nullptr;
	}

	NpcBehaviourNode* node = nullptr;
	NpcBehaviourParameterSearch_t searchType = BEHAVIOUR_PARAMETER_NONE;

	std::string identifier = script.getIdentifier();
	if (identifier == "topic") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_TOPIC;
	} else if (identifier == "price") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_PRICE;
	} else if (identifier == "type") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_ITEM;
	} else if (identifier == "string") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_TEXT;
	} else if (identifier == "data") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_DATA;
	} else if (identifier == "amount") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_AMOUNT;
	} else if (identifier == "countmoney") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_COUNTMONEY;
	} else if (identifier == "hp") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_HEALTH;
	} else if (identifier == "burning") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_BURNING;
	} else if (identifier == "drunk") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_DRUNK;
	} else if (identifier == "level") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_LEVEL;
	} else if (identifier == "guildlevel") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_GUILDLEVEL;
	} else if (identifier == "poison") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_POISON;
	} else if (identifier == "balance") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_BALANCE;
	} else if (identifier == "guildbalance") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_GUILDBALANCE;
	} else if (identifier == "transfertoplayernamestate") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_MESSAGE_TRANSFERTOPLAYERNAME_STATE;
	} else if (identifier == "spellknown") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_SPELLKNOWN;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "spelllevel") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_SPELLLEVEL;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "questvalue") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_QUESTVALUE;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "expiringquestvalue") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_EXPIRINGQUESTVALUE;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "count") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_COUNT;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "experiencestage") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_EXPERIENCESTAGE;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "random") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_RANDOM;
		searchType = BEHAVIOUR_PARAMETER_TWO;
	} else if (identifier == "slotitem") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_SLOTITEM;
		searchType = BEHAVIOUR_PARAMETER_ONE;
	} else if (identifier == "clientversion") {
		node = new NpcBehaviourNode();
		node->type = BEHAVIOUR_TYPE_CLIENTVERSION;
	}

	if (searchType == BEHAVIOUR_PARAMETER_ONE) {
		script.readSymbol('(');
		script.nextToken();
		NpcBehaviourNode* nextNode = readValue(script);
		nextNode = readFactor(script, nextNode);
		node->left = nextNode;
		if (script.Token != SPECIAL || script.getSpecial() != ')') {
			script.error("')' expected");
		}
	} else if (searchType == BEHAVIOUR_PARAMETER_TWO) {
		script.readSymbol('(');
		script.nextToken();
		NpcBehaviourNode* nextNode = readValue(script);
		nextNode = readFactor(script, nextNode);
		node->left = nextNode;
		if (script.Token != SPECIAL || script.getSpecial() != ',') {
			script.error("',' expected");
		}
		script.nextToken();
		nextNode = readValue(script);
		nextNode = readFactor(script, nextNode);
		node->right = nextNode;
		if (script.Token != SPECIAL || script.getSpecial() != ')') {
			script.error("')' expected");
		}
	}

	if (!node) {
		script.error("unknown value");
	}

	script.nextToken();
	return node;
}

NpcBehaviourNode* BehaviourDatabase::readFactor(ScriptReader& script, NpcBehaviourNode* nextNode)
{
	// * operator
	while (true) {
		if (script.Token != SPECIAL) {
			break;
		}

		if (script.getSpecial() != '*') {
			break;
		}

		NpcBehaviourNode* headNode = new NpcBehaviourNode();
		headNode->type = BEHAVIOUR_TYPE_OPERATION;
		headNode->number = BEHAVIOUR_OPERATOR_MULTIPLY;
		headNode->left = nextNode;

		script.nextToken();
		nextNode = readValue(script);

		headNode->right = nextNode;
		nextNode = headNode;
	}

	// / operator
	while (true) {
		if (script.Token != SPECIAL) {
			break;
		}

		if (script.getSpecial() != '/') {
			break;
		}

		NpcBehaviourNode* headNode = new NpcBehaviourNode();
		headNode->type = BEHAVIOUR_TYPE_OPERATION;
		headNode->number = BEHAVIOUR_OPERATOR_DIVIDE;
		headNode->left = nextNode;

		script.nextToken();
		nextNode = readValue(script);

		headNode->right = nextNode;
		nextNode = headNode;
	}

	// + - operators
	while (true) {
		if (script.Token != SPECIAL) {
			break;
		}

		if (script.getSpecial() != '+' && script.getSpecial() != '-') {
			break;
		}

		NpcBehaviourNode* headNode = new NpcBehaviourNode();
		headNode->type = BEHAVIOUR_TYPE_OPERATION;
		headNode->number = BEHAVIOUR_OPERATOR_SUM;
		if (script.getSpecial() == '-') {
			headNode->number = BEHAVIOUR_OPERATOR_RES;
		}

		headNode->left = nextNode;
		script.nextToken();
		nextNode = readValue(script);

		headNode->right = nextNode;
		nextNode = headNode;
	}

	return nextNode;
}

namespace {

bool nodeUses(const NpcBehaviourNode* node, NpcBehaviourType_t type)
{
	return node && (node->type == type || nodeUses(node->left, type) || nodeUses(node->right, type));
}

// The rule asks for a topic (Topic=1,"yes"): it goes on with what the rule
// that set the topic began. MIRRORED IN tools/npc-dialog-check.py
// (continues_topic)
bool continuesTopic(const NpcBehaviour* behaviour)
{
	for (const NpcBehaviourCondition* condition : behaviour->conditions) {
		if (condition->type == BEHAVIOUR_TYPE_OPERATION && nodeUses(condition->expression, BEHAVIOUR_TYPE_TOPIC)) {
			return true;
		}
	}
	return false;
}

}

void BehaviourDatabase::clearExchangeValues()
{
	data = -1;
	type = 0;
	price = 0;
	amount = 0;
}

BehaviourDatabase::ExchangeValues BehaviourDatabase::getExchangeValues() const
{
	ExchangeValues values;
	values.data = data;
	values.type = type;
	values.price = price;
	values.amount = amount;
	return values;
}

void BehaviourDatabase::setExchangeValues(const ExchangeValues& values)
{
	data = values.data;
	type = values.type;
	price = values.price;
	amount = values.amount;
}

void BehaviourDatabase::react(BehaviourSituation_t situation, Player* player, const std::string& message)
{
	// The Type, Amount, Price and Data a rule works with, in its conditions
	// and its actions: for a rule of the customer that continues a topic,
	// what the rule that set the topic left; for the customer's other rules,
	// what the greeting left; for a greeting or someone else's rule (BUSY),
	// the defaults. Someone else's rule leaves the customer's topic and
	// values as they were.
	const uint32_t customerId = npc->focusCreature;
	const bool fromCustomer = customerId != 0 && player->getID() == customerId;
	const int32_t customerTopic = topic;
	const ExchangeValues customerValues = getExchangeValues();
	if (!fromCustomer) {
		topic = 0;
	}

	for (NpcBehaviour* behaviour : behaviourEntries) {
		bool fulfilled = true;

		if (situation == SITUATION_ADDRESS && behaviour->situation != SITUATION_ADDRESS) {
			continue;
		}

		if (situation == SITUATION_BUSY && behaviour->situation != SITUATION_BUSY) {
			continue;
		}

		if (situation == SITUATION_VANISH && behaviour->situation != SITUATION_VANISH) {
			continue;
		}

		if (situation == SITUATION_NONE && behaviour->situation != SITUATION_NONE) {
			continue;
		}

		if (!fromCustomer) {
			clearExchangeValues();
		} else if (continuesTopic(behaviour)) {
			setExchangeValues(customerValues);
		} else {
			setExchangeValues(greetingValues);
		}

		for (const NpcBehaviourCondition* condition : behaviour->conditions) {
			if (!checkCondition(condition, player, message)) {
				fulfilled = false;
				break;
			}
		}

		if (!fulfilled) {
			continue;
		}

		if (fromCustomer) {
			topic = 0;
		}

		reset();

		if (situation == SITUATION_ADDRESS || npc->focusCreature == player->getID()) {
			attendCustomer(player->getID());
		}

		if (situation == SITUATION_VANISH) {
			npc->conversationEndTime = 0;
			idle();
		}

		scriptText.clear();
		for (const NpcBehaviourAction* action : behaviour->actions) {
			checkAction(action, player, message);
		}

		if (situation == SITUATION_ADDRESS) {
			greetingValues = getExchangeValues();
		} else if (!fromCustomer && npc->focusCreature == customerId) {
			topic = customerTopic;
			setExchangeValues(customerValues);
		}

		if (situation != SITUATION_VANISH && npc->focusCreature == player->getID()) {
			lastDialog = behaviour;
			sendDialog(player, behaviour);
		}

		return;
	}

	topic = customerTopic;
	setExchangeValues(customerValues);

	// "hi" to an NPC already talking to the player (their client reconnected,
	// or the window was lost): the NPC has no answer, so show the dialog again
	if (situation == SITUATION_NONE && lastDialog && npc->focusCreature == player->getID()) {
		const std::string greeting = asLowerCaseString(message);
		if (greeting == "hi" || greeting == "hello") {
			sendDialog(player, lastDialog);
		}
	}
}

bool BehaviourDatabase::checkCondition(const NpcBehaviourCondition* condition, Player* player, const std::string& message)
{
	switch (condition->type) {
	case BEHAVIOUR_TYPE_NOP: break;
	case BEHAVIOUR_TYPE_MESSAGE_COUNT: {
		int32_t value = searchDigit(message);
		if (value < condition->number) {
			return false;
		}
		break;
	}
	case BEHAVIOUR_TYPE_MESSAGE_COUNT_NO_LIMIT: {
		int32_t value = searchDigitNoLimit(message);
		if (value < condition->number) {
			return false;
		}
		break;
	}
	case BEHAVIOUR_TYPE_STRING:
		if (!searchWord(condition->string, message)) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_SORCERER:
		if (player->getVocationId() != 1 && player->getVocationId() != 5) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_DRUID:
		if (player->getVocationId() != 2 && player->getVocationId() != 6) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_PALADIN:
		if (player->getVocationId() != 3 && player->getVocationId() != 7) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_KNIGHT:
		if (player->getVocationId() != 4 && player->getVocationId() != 8) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_ISPREMIUM:

		break;
	case BEHAVIOUR_TYPE_ISREALPREMIUM:
		if (!player->isPremium()) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_PVPENFORCED:
		if (g_game.getWorldType() != WORLD_TYPE_PVP_ENFORCED) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_FEMALE:
		if (player->getSex() != PLAYERSEX_FEMALE) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_MALE:
		if (player->getSex() != PLAYERSEX_MALE) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_PZLOCKED:
		if (!player->isPzLocked()) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_PZFREE:
		if (player->isPzLocked()) {
			return false;
		}
		break;
	case BEHAVIOUR_TYPE_PROMOTED: {
		int32_t value = 0;
		player->getStorageValue(30018, value);
		if (value != 1) {
			return false;
		}
		break;
	}
	case BEHAVIOUR_TYPE_OPERATION:
		return checkOperation(player, condition->expression, message) > 0;
	case BEHAVIOUR_TYPE_SPELLKNOWN: {
		if (!player->hasLearnedInstantSpell(string)) {
			return false;
		}

		break;
	}
	default:
		std::cout << "[Warning - BehaviourDatabase::react]: Unhandled node type " << condition->type << std::endl;
		return false;
	}

	return true;
}

// Script("name"): the NPC's answer comes from Lua (data/lib: onNpcScript).
// It returns nothing, a line, or a list of lines; each is said like a "..."
// answer (with %N etc.).
void BehaviourDatabase::callScript(const std::string& name, Player* player, const std::string& message)
{
	lua_State* L = g_luaEnvironment.getLuaState();
	if (!L) {
		return;
	}

	if (!LuaScriptInterface::reserveScriptEnv()) {
		std::cout << "[Error - BehaviourDatabase::callScript] Call stack overflow" << std::endl;
		return;
	}

	ScriptEnvironment* env = LuaScriptInterface::getScriptEnv();
	env->setScriptId(-1, &g_luaEnvironment);

	std::vector<std::string> replies;
	lua_getglobal(L, "onNpcScript");
	if (lua_isfunction(L, -1)) {
		LuaScriptInterface::pushUserdata<Npc>(L, npc);
		LuaScriptInterface::setMetatable(L, -1, "Npc");
		LuaScriptInterface::pushUserdata<Player>(L, player);
		LuaScriptInterface::setMetatable(L, -1, "Player");
		LuaScriptInterface::pushString(L, name);
		LuaScriptInterface::pushString(L, message);
		if (LuaScriptInterface::protectedCall(L, 4, 1) != 0) {
			LuaScriptInterface::reportError(nullptr, LuaScriptInterface::popString(L));
		} else {
			if (lua_isstring(L, -1)) {
				replies.push_back(lua_tostring(L, -1));
			} else if (lua_istable(L, -1)) {
				size_t length = lua_objlen(L, -1);
				for (size_t i = 1; i <= length; ++i) {
					lua_rawgeti(L, -1, i);
					if (lua_isstring(L, -1)) {
						replies.push_back(lua_tostring(L, -1));
					}
					lua_pop(L, 1);
				}
			}
			lua_pop(L, 1);
		}
	} else {
		lua_pop(L, 1);
		std::cout << "[Warning - BehaviourDatabase::callScript] onNpcScript is not defined (Script(\"" << name << "\"))" << std::endl;
	}

	LuaScriptInterface::resetScriptEnv();

	for (const std::string& reply : replies) {
		const std::string said = parseResponse(player, reply);
		scriptText += (scriptText.empty() ? "" : " ") + said;
		delayedEvents.push_back(g_scheduler.addEvent(createSchedulerTask(delay, std::bind(&Npc::doSay, npc, said))));
		delay += 100 * (message.length() / 5) + 10000;
	}
}

void BehaviourDatabase::checkAction(const NpcBehaviourAction* action, Player* player, const std::string& message)
{
	switch (action->type) {
	case BEHAVIOUR_TYPE_NOP: break;
	case BEHAVIOUR_TYPE_STRING: {
		delayedEvents.push_back(g_scheduler.addEvent(createSchedulerTask(delay, std::bind(&Npc::doSay, npc, parseResponse(player, action->string)))));
		delay += 100 * (message.length() / 5) + 10000;
		break;
	}
	case BEHAVIOUR_TYPE_IDLE:
		idle();
		break;
	case BEHAVIOUR_TYPE_QUEUE:
		queueCustomer(player->getID(), message);
		break;
	case BEHAVIOUR_TYPE_TOPIC:
		topic = evaluate(action->expression, player, message);
		break;
	case BEHAVIOUR_TYPE_PRICE:
		price = evaluate(action->expression, player, message);
		break;
	case BEHAVIOUR_TYPE_DATA:
		data = evaluate(action->expression, player, message);
		break;
	case BEHAVIOUR_TYPE_ITEM:
		type = evaluate(action->expression, player, message);
		break;
	case BEHAVIOUR_TYPE_AMOUNT:
		amount = evaluate(action->expression, player, message);
		break;
	case BEHAVIOUR_TYPE_TEXT:
		string = action->expression->string;
		break;
	case BEHAVIOUR_TYPE_HEALTH: {
		int32_t newHealth = evaluate(action->expression, player, message);
		player->changeHealth(-player->getHealth() + newHealth);
		break;
	}
	case BEHAVIOUR_TYPE_CREATEMONEY:
		g_game.addMoney(player, price);
		break;
	case BEHAVIOUR_TYPE_DELETEMONEY:
		g_game.removeMoney(player, price);
		break;
	case BEHAVIOUR_TYPE_CREATE: {
		int32_t itemId = evaluate(action->expression, player, message);
		const ItemType& it = Item::items[itemId];

		if (it.stackable) {
			do {
				int32_t count = std::min<int32_t>(100, amount);
				amount -= count;

				Item* item = Item::CreateItem(itemId, count);
				if (!item) {
					break;
				}

				ReturnValue ret = g_game.internalPlayerAddItem(player, item);
				if (ret != RETURNVALUE_NOERROR) {
					delete item;
					break;
				}
			} while (amount);
		} else {
			for (int32_t i = 0; i < std::max<int32_t>(1, amount); i++) {
				Item* item = Item::CreateItem(itemId, data == -1 ? 0 : data);
				if (!item) {
					break;
				}

				ReturnValue ret = g_game.internalPlayerAddItem(player, item);
				if (ret != RETURNVALUE_NOERROR) {
					delete item;
					break;
				}
			}
		}

		break;
	}
	case BEHAVIOUR_TYPE_DELETE: {
		type = evaluate(action->expression, player, message);
		const ItemType& itemType = Item::items[type];
		if (itemType.stackable || !itemType.hasSubType()) {
			data = -1;
		}

		if (!player->removeItemOfType(type, amount, data, true)) {
			player->removeItemOfType(type, amount, data, false);
		}
		break;
	}
	case BEHAVIOUR_TYPE_DELETEAMOUNT: {
		type = evaluate(action->expression, player, message);
		int32_t amount = evaluate(action->expression2, player, message);
		const ItemType& itemType = Item::items[type];
		if (itemType.stackable || !itemType.hasSubType()) {
			data = -1;
		}

		if (!player->removeItemOfType(type, amount, data, true)) {
			player->removeItemOfType(type, amount, data, false);
		}
		break;
	}
	case BEHAVIOUR_TYPE_EFFECTME:
		g_game.addMagicEffect(npc->getPosition(), evaluate(action->expression, player, message));
		break;
	case BEHAVIOUR_TYPE_EFFECTOPP:
		g_game.addMagicEffect(player->getPosition(), evaluate(action->expression, player, message));
		break;
	case BEHAVIOUR_TYPE_BURNING: {
		const int32_t cycles = evaluate(action->expression, player, message);
		const int32_t count = evaluate(action->expression2, player, message);

		if (cycles == 0) {
			player->removeCondition(CONDITION_FIRE, true);
			break;
		}

		ConditionDamage* conditionDamage = new ConditionDamage(CONDITIONID_COMBAT, CONDITION_FIRE);
		conditionDamage->setParam(CONDITION_PARAM_CYCLE, cycles);
		conditionDamage->setParam(CONDITION_PARAM_COUNT, count);
		conditionDamage->setParam(CONDITION_PARAM_MAX_COUNT, count);
		player->addCondition(conditionDamage);
		break;
	}
	case BEHAVIOUR_TYPE_POISON: {
		const int32_t cycles = evaluate(action->expression, player, message);
		const int32_t count = evaluate(action->expression2, player, message);

		if (cycles == 0) {
			player->removeCondition(CONDITION_POISON, true);
			break;
		}

		ConditionDamage* conditionDamage = new ConditionDamage(CONDITIONID_COMBAT, CONDITION_POISON);
		conditionDamage->setParam(CONDITION_PARAM_CYCLE, cycles);
		conditionDamage->setParam(CONDITION_PARAM_COUNT, count);
		conditionDamage->setParam(CONDITION_PARAM_MAX_COUNT, count);
		player->addCondition(conditionDamage);
		break;
	}
	case BEHAVIOUR_TYPE_TOWN:
		player->setTown(g_game.map.towns.getTown(evaluate(action->expression, player, message)));
		break;
	case BEHAVIOUR_TYPE_TEACHSPELL:
		player->learnInstantSpell(string);
		break;
	case BEHAVIOUR_TYPE_QUESTVALUE: {
		int32_t questNumber = evaluate(action->expression, player, message);
		int32_t questValue = evaluate(action->expression2, player, message);
		player->addStorageValue(questNumber, questValue);
		break;
	}
	case BEHAVIOUR_TYPE_EXPIRINGQUESTVALUE: {
		int32_t questNumber = evaluate(action->expression, player, message);
		int32_t ticks = evaluate(action->expression2, player, message);
		player->addStorageValue(questNumber, OTSYS_TIME_MINUTES() + (ticks / 60 / 1000));
		break;
	}
	case BEHAVIOUR_TYPE_ADDOUTFITADDON: {
		int32_t lookType = evaluate(action->expression, player, message);
		int32_t addon = evaluate(action->expression2, player, message);
		player->addOutfit(lookType, addon);
		break;
	}
	case BEHAVIOUR_TYPE_ADDOUTFIT: {
		int32_t lookType = evaluate(action->expression, player, message);

		player->addOutfit(lookType, 0);
		break;
	}
	case BEHAVIOUR_TYPE_SCRIPT: {
		if (action->expression && action->expression->type == BEHAVIOUR_TYPE_STRING) {
			callScript(action->expression->string, player, message);
		}
		break;
	}
	case BEHAVIOUR_TYPE_TELEPORT: {
		Position pos;
		pos.x = evaluate(action->expression, player, message);
		pos.y = evaluate(action->expression2, player, message);
		pos.z = evaluate(action->expression3, player, message);
		g_game.internalTeleport(player, pos);
		break;
	}
	case BEHAVIOUR_TYPE_PROFESSION: {
		int32_t newVocation = evaluate(action->expression, player, message);
		player->setVocation(newVocation);
		break;
	}
	case BEHAVIOUR_TYPE_PROMOTE: {
		int32_t newVocation = player->getVocationId() + 4;
		player->setVocation(newVocation);
		player->addStorageValue(30018, 1);
		break;
	}
	case BEHAVIOUR_TYPE_SUMMON: {
		std::string name = action->expression->string;

		Monster* monster = Monster::createMonster(name);
		if (!monster) {
			break;
		}

		if (!g_game.placeCreature(monster, npc->getPosition(), true, true)) {
			delete monster;
		}

		break;
	}
	case BEHAVIOUR_TYPE_EXPERIENCE: {
		int32_t experience = evaluate(action->expression, player, message);
		player->addExperience(nullptr, experience, false);
		break;
	}
	case BEHAVIOUR_TYPE_WITHDRAW: {
		int32_t money = evaluate(action->expression, player, message);
		player->setBankBalance(player->getBankBalance() - money);
		break;
	}
	case BEHAVIOUR_TYPE_GUILDWITHDRAW: {
		int32_t money = evaluate(action->expression, player, message);
		const Guild* playerGuild = player->getGuild();
		if (!playerGuild) {
			break;
		}

		if (player->getGuildRank()->level <= 1) {
			break;
		}

		if (money <= 0) {
			break;
		}


		if (IOGuild::getGuildBalance(playerGuild->getId()) < static_cast<uint64_t>(money)) {
			break;
		}

		if (IOGuild::decreaseGuildBankBalance(playerGuild->getId(), money)) {
			player->setBankBalance(player->getBankBalance() + money);
		}

		break;
	}
	case BEHAVIOUR_TYPE_DEPOSIT: {
		int32_t money = evaluate(action->expression, player, message);
		player->setBankBalance(player->getBankBalance() + money);
		break;
	}
	case BEHAVIOUR_TYPE_GUILDDEPOSIT: {
		int32_t money = evaluate(action->expression, player, message);
		const Guild* playerGuild = player->getGuild();
		if (!playerGuild) {
			break;
		}

		if (money <= 0) {
			break;
		}

		if (player->getBankBalance() < static_cast<uint64_t>(money)) {
			break;
		}

		if (IOGuild::increaseGuildBankBalance(playerGuild->getId(), money)) {
			player->setBankBalance(player->getBankBalance() - money);
		}

		break;
	}
	case BEHAVIOUR_TYPE_TRANSFER: {
		int32_t money = evaluate(action->expression, player, message);
		uint16_t state = 0;
		Player* transferToPlayer = g_game.getPlayerByName(string);
		if (!transferToPlayer) {
			state = IOLoginData::canTransferMoneyToByName(string);
		}
		else {
			state = transferToPlayer->getVocationId() == 0 ? 1 : 2;
		}

		if (state != 2) {
			break;
		}

		player->setBankBalance(player->getBankBalance() - money);

		if (!transferToPlayer) {
			IOLoginData::increaseBankBalance(string, money);
		}
		else {
			transferToPlayer->setBankBalance(transferToPlayer->getBankBalance() + money);
		}

		break;
	}
	case BEHAVIOUR_TYPE_BLESS: {
		uint8_t number = static_cast<uint8_t>(evaluate(action->expression, player, message)) - 1;

		if (!player->hasBlessing(number)) {
			player->addBlessing(1 << number);
		}
		break;
	}
	case BEHAVIOUR_TYPE_CREATECONTAINER: {
		int32_t containerId = evaluate(action->expression, player, message);
		int32_t itemId = evaluate(action->expression2, player, message);
		int32_t data = evaluate(action->expression3, player, message);

		for (int32_t i = 0; i < std::max<int32_t>(1, amount); i++) {
			Item* container = Item::CreateItem(containerId);
			if (!container) {
				std::cout << "[Error - BehaviourDatabase::checkAction]: CreateContainer - failed to create container item" << std::endl;
				break;
			}

			Container* realContainer = container->getContainer();
			for (int32_t c = 0; c < std::max<int32_t>(1, realContainer->capacity()); c++) {
				Item* item = Item::CreateItem(itemId, data == -1 ? 0 : data);
				if (!item) {
					std::cout << "[Error - BehaviourDatabase::checkAction]: CreateContainer - failed to create item" << std::endl;
					break;
				}

				realContainer->internalAddThing(item);
			}

			ReturnValue ret = g_game.internalPlayerAddItem(player, container);
			if (ret != RETURNVALUE_NOERROR) {
				delete container;
				break;
			}
		}

		break;
	}
	default:
		std::cout << "[Warning - BehaviourDatabase::checkAction]: Unhandled node type " << action->type << std::endl;
		break;
	}
}

int32_t BehaviourDatabase::evaluate(NpcBehaviourNode* node, Player* player, const std::string& message)
{
	switch (node->type) {
	case BEHAVIOUR_TYPE_NUMBER:
		return node->number;
	case BEHAVIOUR_TYPE_TOPIC:
		return topic;
	case BEHAVIOUR_TYPE_PRICE:
		return price;
	case BEHAVIOUR_TYPE_DATA:
		return data;
	case BEHAVIOUR_TYPE_ITEM:
		return type;
	case BEHAVIOUR_TYPE_AMOUNT:
		return amount;
	case BEHAVIOUR_TYPE_HEALTH:
		return player->getHealth();
	case BEHAVIOUR_TYPE_COUNT: {
		int32_t itemId = evaluate(node->left, player, message);
		const ItemType& itemType = Item::items[itemId];
		if (itemType.stackable || !itemType.hasSubType()) {
			data = -1;
		}
		return player->getItemTypeCount(itemId, data);
	}
	case BEHAVIOUR_TYPE_EXPERIENCESTAGE: {
		int32_t level = evaluate(node->left, player, message);
		return g_game.getExperienceStage(level);
	}
	case BEHAVIOUR_TYPE_COUNTMONEY:
		return player->getMoney();
	case BEHAVIOUR_TYPE_BURNING: {
		Condition* condition = player->getCondition(CONDITION_FIRE);
		if (!condition) {
			return false;
		}

		ConditionDamage* damage = static_cast<ConditionDamage*>(condition);
		if (damage == nullptr) {
			return false;
		}

		return damage->getTotalDamage();
	}
	case BEHAVIOUR_TYPE_DRUNK: {
		Condition* condition = player->getCondition(CONDITION_DRUNK);
		if (!condition) {
			return false;
		}

		return true;
	}
	case BEHAVIOUR_TYPE_POISON: {
		Condition* condition = player->getCondition(CONDITION_POISON);
		if (!condition) {
			return false;
		}

		ConditionDamage* damage = static_cast<ConditionDamage*>(condition);
		if (damage == nullptr) {
			return false;
		}

		return damage->getTotalDamage();
	}
	case BEHAVIOUR_TYPE_LEVEL:
		return player->getLevel();
	case BEHAVIOUR_TYPE_GUILDLEVEL: {
		const Guild* playerGuild = player->getGuild();
		if (!playerGuild) {
			return -1;
		}

		return player->getGuildRank()->level;
	}
	case BEHAVIOUR_TYPE_RANDOM: {
		int32_t min = evaluate(node->left, player, message);
		int32_t max = evaluate(node->right, player, message);
		return uniform_random(min, max);
	}
	case BEHAVIOUR_TYPE_QUESTVALUE: {
		int32_t questNumber = evaluate(node->left, player, message);
		int32_t questValue;
		player->getStorageValue(questNumber, questValue);
		return questValue;
	}
	case BEHAVIOUR_TYPE_SLOTITEM: {
		int32_t slot = evaluate(node->left, player, message);
		
		Thing* thing = player->getThing(slot);
		if (!thing) {
			return 0;
		}

		Item* item = thing->getItem();
		if (!item) {
			return 0;
		}

		return item->getID();
	}
	case BEHAVIOUR_TYPE_EXPIRINGQUESTVALUE: {
		int32_t questNumber = evaluate(node->left, player, message);
		int32_t questValue;
		player->getStorageValue(questNumber, questValue);
		return questValue - OTSYS_TIME_MINUTES();
	}
	case BEHAVIOUR_TYPE_MESSAGE_COUNT: {
		int32_t value = searchDigit(message);
		if (value < node->number) {
			return false;
		}
		return value;
	}
	case BEHAVIOUR_TYPE_MESSAGE_COUNT_NO_LIMIT: {
		int32_t value = searchDigitNoLimit(message);
		if (value < node->number) {
			return false;
		}
		return value;
	}
	case BEHAVIOUR_TYPE_OPERATION:
		return checkOperation(player, node, message);
	case BEHAVIOUR_TYPE_BALANCE:
		return player->getBankBalance();
	case BEHAVIOUR_TYPE_GUILDBALANCE: {
		const Guild* playerGuild = player->getGuild();
		if (!playerGuild) {
			return false;
		}

		return IOGuild::getGuildBalance(playerGuild->getId());
	}
	case BEHAVIOUR_TYPE_CLIENTVERSION:
		return g_game.getClientVersion();
	case BEHAVIOUR_TYPE_MESSAGE_TRANSFERTOPLAYERNAME_STATE: {
		std::string lowerMessage = asLowerCaseString(message);
		if (lowerMessage.find("to ") != std::string::npos) {
			string = asCamelCaseString(message.substr(lowerMessage.find("to ") + 3, message.size()));
		}
		else {
			string = asCamelCaseString(message);
		}

		Player* transferToPlayer = g_game.getPlayerByName(string);
		if (!transferToPlayer) {
			return IOLoginData::canTransferMoneyToByName(string);
		}

		return transferToPlayer->getVocationId() == 0 ? 1 : 2;
	}
	case BEHAVIOUR_TYPE_SPELLKNOWN: {
		if (player->hasLearnedInstantSpell(string)) {
			return true;
		}

		break;
	}
	case BEHAVIOUR_TYPE_SPELLLEVEL: {
		InstantSpell* spell = g_spells->getInstantSpellByName(string);
		if (!spell) {
			std::cout << "[Warning - BehaviourDatabase::evaluate]: SpellLevel unknown spell " << node->string << std::endl;
			return std::numeric_limits<int32_t>::max();
		}

		return spell->getLevel();
	}
	default:
		std::cout << "[Warning - BehaviourDatabase::evaluate]: Unhandled node type " << node->type << std::endl;
		break;
	}

	return false;
}

int32_t BehaviourDatabase::checkOperation(Player* player, NpcBehaviourNode* node, const std::string& message)
{
	int32_t leftResult = evaluate(node->left, player, message);
	int32_t rightResult = evaluate(node->right, player, message);
	switch (node->number) {
	case BEHAVIOUR_OPERATOR_LESSER_THAN:
		return leftResult < rightResult;
	case BEHAVIOUR_OPERATOR_EQUALS:
		return leftResult == rightResult;
	case BEHAVIOUR_OPERATOR_GREATER_THAN:
		return leftResult > rightResult;
	case BEHAVIOUR_OPERATOR_GREATER_OR_EQUALS:
		return leftResult >= rightResult;
	case BEHAVIOUR_OPERATOR_LESSER_OR_EQUALS:
		return leftResult <= rightResult;
	case BEHAVIOUR_OPERATOR_NOT_EQUALS:
		return leftResult != rightResult;
	case BEHAVIOUR_OPERATOR_MULTIPLY:
		return leftResult * rightResult;
	case BEHAVIOUR_OPERATOR_DIVIDE:
		return leftResult / rightResult;
	case BEHAVIOUR_OPERATOR_SUM:
		return leftResult + rightResult;
	case BEHAVIOUR_OPERATOR_RES:
		return leftResult - rightResult;
	default:
		break;
	}
	return false;
}

int32_t BehaviourDatabase::searchDigit(const std::string& message)
{
	int32_t value = searchDigitNoLimit(message);

	if (value > 500) {
		value = 500;
	}

	return value;
}

int32_t BehaviourDatabase::searchDigitNoLimit(const std::string& message)
{
	int32_t start = -1;
	int32_t end = -1;
	int32_t value = 0;
	int32_t i = -1;

	for (char c : message) {
		i++;
		if (start == -1 && IsDigit(c)) {
			start = i;
		}
		else if (start != -1 && !IsDigit(c)) {
			end = i;
			break;
		}
	}

	try {
		value = std::stoi(message.substr(start, end).c_str());
	}
	catch (std::invalid_argument const&) {
		return 0;
	}
	catch (std::out_of_range const&) {
		return 0;
	}

	return value;
}

bool BehaviourDatabase::searchWord(const std::string& pattern, const std::string& message)
{
	if (pattern.empty() || message.empty()) {
		return false;
	}

	size_t len = pattern.length();
	bool wholeWord = false;

	if (pattern[len - 1] == '$') {
		len--;
		wholeWord = true;
	}

	std::string newPattern = pattern.substr(0, len);
	std::string actualMessage = asLowerCaseString(message);

	if (actualMessage.find(newPattern) == std::string::npos) {
		return false;
	}

	if (wholeWord) {
		size_t wordPos = actualMessage.find(newPattern);
		size_t wordEnd = wordPos + newPattern.length() - 1;

		if (wordEnd + 1 > actualMessage.length()) {
			return false;
		}

		if (wordEnd + 1 == actualMessage.length()) {
			return true;
		}

		if (!isspace(actualMessage[wordEnd + 1])) {
			return false;
		}
	}

	return true;
}

std::string BehaviourDatabase::parseResponse(Player* player, const std::string& message)
{
	std::string response = message;
	replaceString(response, "%A", std::to_string(amount));
	replaceString(response, "%D", std::to_string(data));
	replaceString(response, "%N", player->getName());
	replaceString(response, "%P", std::to_string(price));
	replaceString(response, "%S", string);

	int32_t worldTime = g_game.getLightHour();
	int32_t hours = std::floor<int32_t>(worldTime / 60);
	int32_t minutes = worldTime % 60;
	
	std::stringstream ss;
	ss << hours << ":";
	if (minutes < 10) {
		ss << '0' << minutes;
	} else {
		ss << minutes;
	}

	replaceString(response, "%T", ss.str());
	return response;
}

void BehaviourDatabase::attendCustomer(uint32_t playerId)
{
	std::lock_guard<std::recursive_mutex> lock(mutex);

	reset();
	npc->conversationStartTime = OTSYS_TIME();
	npc->conversationEndTime = OTSYS_TIME() + 60000;
	npc->focusCreature = playerId;
}

void BehaviourDatabase::queueCustomer(uint32_t playerId, const std::string& message)
{
	std::lock_guard<std::recursive_mutex> lock(mutex);

	for (NpcQueueEntry entry : queueList) {
		if (entry.playerId == playerId) {
			return;
		}
	}

	NpcQueueEntry customer;
	customer.playerId = playerId;
	customer.text = message;
	queueList.push_back(customer);
}

void BehaviourDatabase::idle()
{
	std::lock_guard<std::recursive_mutex> lock(mutex);

	if (Player* customer = g_game.getPlayerByID(npc->focusCreature)) {
		sendDialogClose(customer);
	}
	lastDialog = nullptr;

	if (queueList.empty()) {
		if (OTSYS_TIME() - npc->conversationStartTime <= 3000) {
			npc->staticMovementTime = OTSYS_TIME() + 5000;
		}

		npc->focusCreature = 0;
	} else {
		while (!queueList.empty()) {
			NpcQueueEntry nextCustomer = queueList.front();
			queueList.pop_front();
			Player* player = g_game.getPlayerByID(nextCustomer.playerId);
			if (!player) {
				continue;
			} else {
				if (!Position::areInRange<3, 3>(player->getPosition(), npc->getPosition())) {
					continue;
				}

				react(SITUATION_ADDRESS, player, nextCustomer.text);
				return;
			}
		}

		npc->focusCreature = 0;
	}
}

void BehaviourDatabase::reset()
{
	delay = 1000;
	for (uint32_t eventId : delayedEvents) {
		g_scheduler.stopEvent(eventId);
	}
	delayedEvents.clear();
}

bool NpcBehaviourCondition::setCondition(NpcBehaviourType_t _type, int32_t _number, const std::string & _string)
{
	type = _type;
	number = _number;
	string = _string;
	return false;
}

// ---------------------------------------------------------------------------
// Tap-to-talk dialog for our client

namespace {

std::string jsonString(const std::string& text)
{
	std::string out = "\"";
	for (unsigned char c : text) {
		switch (c) {
			case '"': out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n"; break;
			case '\r': break;
			case '\t': out += ' '; break;
			default:
				if (c < 0x20) {
					break;
				}
				if (c < 0x80) {
					out += static_cast<char>(c);
				} else {
					// Latin-1 to UTF-8
					out += static_cast<char>(0xC0 | (c >> 6));
					out += static_cast<char>(0x80 | (c & 0x3F));
				}
		}
	}
	return out + "\"";
}

// Where the word first stands on its own in the text ("job" in "my job.",
// not in "jobless"), or npos
size_t wordAt(const std::string& text, const std::string& word)
{
	for (size_t at = text.find(word); at != std::string::npos; at = text.find(word, at + 1)) {
		const size_t end = at + word.length();
		const bool startsWord = at == 0 || !isalpha(static_cast<unsigned char>(text[at - 1]));
		const bool endsWord = end >= text.length() || !isalpha(static_cast<unsigned char>(text[end]));
		if (startsWord && endsWord) {
			return at;
		}
	}
	return std::string::npos;
}

// "bring me to port hope" -> "Port Hope"
std::string destinationName(const std::string& words)
{
	std::string name = words;
	for (const char* prefix : {"bring me to ", "sail to ", "fly to ", "go to ", "to "}) {
		if (name.compare(0, strlen(prefix), prefix) == 0) {
			name = name.substr(strlen(prefix));
			break;
		}
	}
	bool upper = true;
	for (char& c : name) {
		if (upper && c >= 'a' && c <= 'z') {
			c = static_cast<char>(c - 'a' + 'A');
		}
		upper = (c == ' ' || c == '-');
	}
	return name;
}

// Where the answer first mentions the words (each of them as a word of its
// own), or npos
size_t mentionAt(const std::string& text, const std::string& words)
{
	size_t first = std::string::npos;
	std::istringstream parts(words);
	std::string word;
	while (parts >> word) {
		const size_t found = wordAt(text, word);
		if (found == std::string::npos) {
			return std::string::npos;
		}
		first = std::min(first, found);
	}
	return first;
}

// The rule's words as the player says them: its string conditions, without
// the "$" of whole words ("hi$","nezil" -> "hi nezil").
// MIRRORED IN tools/npc-dialog-check.py (Rule.words)
std::string ruleWords(const NpcBehaviour* behaviour)
{
	std::string words;
	for (const NpcBehaviourCondition* condition : behaviour->conditions) {
		if (condition->type == BEHAVIOUR_TYPE_STRING) {
			std::string word = condition->string;
			if (!word.empty() && word.back() == '$') {
				word.pop_back();
			}
			words += (words.empty() ? "" : " ") + word;
		}
	}
	return words;
}

// The answer helps: it says where to go, who to ask, or talks about a quest.
// MIRRORED IN tools/npc-dialog-check.py (HELPFUL)
bool helpfulAnswer(const std::string& answer)
{
	static const char* const phrases[] = {
		"north", "south", "east", "west", "northern", "southern", "eastern", "western", "northeast", "northwest",
		"southeast", "southwest", "upstairs", "downstairs", "you find", "you ll find", "you will find", "you can find",
		"you get", "you ll get", "you will get", "you can get", "you reach", "you ll reach", "you will reach", "you can reach",
		"look for", "ask", "talk to", "speak to", "speak with", "go to", "visit", "bring", "be careful", "beware", "quest",
		"mission", "reward", "secret", "hidden", "password"
	};
	// only letters, one space between words: "north-east" is "north east"
	std::string plain = " ";
	for (const char c : answer) {
		if (isalpha(static_cast<unsigned char>(c))) {
			plain += static_cast<char>(tolower(static_cast<unsigned char>(c)));
		} else if (plain.back() != ' ') {
			plain += ' ';
		}
	}
	plain += ' ';
	// ("just ask me" helps nobody)
	for (size_t at = plain.find(" ask me "); at != std::string::npos; at = plain.find(" ask me ")) {
		plain.erase(at, 7);
	}
	for (const char* phrase : phrases) {
		if (plain.find(" " + std::string(phrase) + " ") != std::string::npos) {
			return true;
		}
	}
	return false;
}

// The rule only says something, the same for every player, and nothing that
// helps. MIRRORED IN tools/npc-dialog-check.py (small_talk)
bool smallTalk(const NpcBehaviour* behaviour)
{
	for (const NpcBehaviourCondition* condition : behaviour->conditions) {
		// words, and the topic, are the conversation; anything else (premium,
		// level, quest values, items) means the answer is about this player
		if (condition->type != BEHAVIOUR_TYPE_STRING && condition->type != BEHAVIOUR_TYPE_NOP &&
		        !(condition->type == BEHAVIOUR_TYPE_OPERATION && nodeUses(condition->expression, BEHAVIOUR_TYPE_TOPIC))) {
			return false;
		}
	}
	for (const NpcBehaviourAction* action : behaviour->actions) {
		if (action->type != BEHAVIOUR_TYPE_STRING || helpfulAnswer(action->string)) {
			return false;
		}
	}
	return true;
}

// The rule wants a number in the message (%1, $1): "5 torch", "deposit 100"
// MIRRORED IN tools/npc-dialog-check.py (takes_amount)
bool takesAmount(const NpcBehaviour* behaviour)
{
	for (const NpcBehaviourCondition* condition : behaviour->conditions) {
		if (condition->type == BEHAVIOUR_TYPE_MESSAGE_COUNT || condition->type == BEHAVIOUR_TYPE_MESSAGE_COUNT_NO_LIMIT ||
		        (condition->type == BEHAVIOUR_TYPE_OPERATION && (nodeUses(condition->expression, BEHAVIOUR_TYPE_MESSAGE_COUNT) ||
		                                                          nodeUses(condition->expression, BEHAVIOUR_TYPE_MESSAGE_COUNT_NO_LIMIT)))) {
			return true;
		}
	}
	return false;
}

// Words the dialog has buttons for already: Bye, and the greetings (the
// dialog is open). MIRRORED IN tools/npc-dialog-check.py (BYE_WORDS)
bool byeOrGreeting(const std::string& words)
{
	static const std::set<std::string> greetings = {"hello", "hi", "bye", "farewell", "good bye"};
	return greetings.count(words) != 0;
}

}

// MIRRORED IN tools/npc-dialog-check.py (Dialog.analyse): change both
void BehaviourDatabase::analyseDialogRules()
{
	dialogRulesAnalysed = true;
	std::set<std::string> seenOffers;

	// Words that only lead to small talk, by every rule that has them. The
	// opening questions stay: they say what the NPC is there for.
	// MIRRORED IN tools/npc-dialog-check.py (Dialog.small_talk_words)
	std::set<std::string> otherWords = {"job", "help", "quest", "mission", "task", "key"};
	for (const NpcBehaviour* behaviour : behaviourEntries) {
		if (behaviour->situation == SITUATION_NONE) {
			(smallTalk(behaviour) ? dialogSmallTalk : otherWords).insert(ruleWords(behaviour));
		}
	}
	for (const std::string& words : otherWords) {
		dialogSmallTalk.erase(words);
	}

	// Which way the money goes on a topic's "yes": CreateMoney (the NPC pays,
	// the player sells) or DeleteMoney (the player pays, the player buys).
	// "wolf","paw" -> Price=7, Topic=1 and Topic=1,"yes" -> Delete(Type),
	// CreateMoney is a sell offer without the word "sell" (Tom, Rashid). A
	// topic whose "yes" rules go both ways is left to the keywords.
	std::map<int32_t, int32_t>& topicMoney = dialogTopicMoney; // 1: the NPC pays, -1: the player pays, 0: both
	for (const NpcBehaviour* behaviour : behaviourEntries) {
		int32_t money = 0;
		for (const NpcBehaviourAction* action : behaviour->actions) {
			if (action->type == BEHAVIOUR_TYPE_CREATEMONEY) {
				money = 1;
			} else if (action->type == BEHAVIOUR_TYPE_DELETEMONEY) {
				money = -1;
			}
		}
		if (money == 0) {
			continue;
		}
		int32_t onTopic = 0;
		bool yes = false;
		for (const NpcBehaviourCondition* condition : behaviour->conditions) {
			const NpcBehaviourNode* node = condition->expression;
			if (condition->type == BEHAVIOUR_TYPE_STRING && condition->string == "yes") {
				yes = true;
			} else if (condition->type == BEHAVIOUR_TYPE_OPERATION && node && node->number == BEHAVIOUR_OPERATOR_EQUALS &&
			           node->left && node->right && node->left->type == BEHAVIOUR_TYPE_TOPIC && node->right->type == BEHAVIOUR_TYPE_NUMBER) {
				onTopic = node->right->number;
			}
		}
		if (!yes || onTopic == 0) {
			continue;
		}
		auto it = topicMoney.find(onTopic);
		if (it == topicMoney.end()) {
			topicMoney.emplace(onTopic, money);
		} else if (it->second != money) {
			it->second = 0;
		}
	}

	// Topics whose "yes" teleports: "carlin" -> Price=110, Topic=2, and
	// Topic=2,"yes" -> Teleport(...) make a travel offer
	std::set<int32_t> travelTopics;
	for (const NpcBehaviour* behaviour : behaviourEntries) {
		bool teleports = false;
		for (const NpcBehaviourAction* action : behaviour->actions) {
			teleports = teleports || action->type == BEHAVIOUR_TYPE_TELEPORT;
		}
		if (!teleports) {
			continue;
		}
		for (const NpcBehaviourCondition* condition : behaviour->conditions) {
			const NpcBehaviourNode* node = condition->expression;
			if (condition->type == BEHAVIOUR_TYPE_OPERATION && node && node->number == BEHAVIOUR_OPERATOR_EQUALS &&
			        node->left && node->right && node->left->type == BEHAVIOUR_TYPE_TOPIC && node->right->type == BEHAVIOUR_TYPE_NUMBER) {
				travelTopics.insert(node->right->number);
			}
		}
	}

	// Topics whose "yes" creates an item: "parcel" -> Price=15, Topic=37, and
	// Topic=37,"yes",... -> Create(3503) sell that item (the post offices)
	std::map<int32_t, int32_t>& topicItems = dialogTopicItems;
	for (const NpcBehaviour* behaviour : behaviourEntries) {
		int32_t created = 0;
		for (const NpcBehaviourAction* action : behaviour->actions) {
			if (action->type == BEHAVIOUR_TYPE_CREATE && action->expression && action->expression->type == BEHAVIOUR_TYPE_NUMBER) {
				created = action->expression->number;
				break;
			}
		}
		if (created == 0) {
			continue;
		}
		int32_t onTopic = 0;
		bool yes = false;
		for (const NpcBehaviourCondition* condition : behaviour->conditions) {
			const NpcBehaviourNode* node = condition->expression;
			if (condition->type == BEHAVIOUR_TYPE_STRING && condition->string == "yes") {
				yes = true;
			} else if (condition->type == BEHAVIOUR_TYPE_OPERATION && node && node->number == BEHAVIOUR_OPERATOR_EQUALS &&
			           node->left && node->right && node->left->type == BEHAVIOUR_TYPE_TOPIC && node->right->type == BEHAVIOUR_TYPE_NUMBER) {
				onTopic = node->right->number;
			}
		}
		if (yes && onTopic != 0) {
			topicItems.emplace(onTopic, created);
		}
	}

	// Offers: the rules for an item with a price that ask "yes" on a topic.
	// Their other conditions (premium, vocation, quest values) are checked
	// per player when the dialog is sent. Amount rules ("%1,1<%1,"torch"")
	// come second: sendDialog finds the one for an offer's amount, and an
	// item sold by amounts only (Ahmet's "%1,"worms"") is an offer of its own.
	std::set<std::pair<int32_t, bool>> offeredItems;
	for (int pass = 0; pass < 2; ++pass) {
		for (const NpcBehaviour* behaviour : behaviourEntries) {
			const bool amountOnly = pass == 1;
			if (behaviour->situation != SITUATION_NONE || takesAmount(behaviour) != amountOnly) {
				continue;
			}

			const std::string words = ruleWords(behaviour);
			if (words.empty()) {
				continue;
			}

			const DialogTrade trade = tradeOf(behaviour, words);
			if (trade.item != 0 && trade.hasPrice && trade.hasTopic && !continuesTopic(behaviour)) {
				if (!amountOnly) {
					if (seenOffers.insert(words).second) {
						dialogOffers.emplace_back(behaviour, words, trade.item, trade.sell, false);
						offeredItems.emplace(trade.item, trade.sell);
					}
				} else if (offeredItems.emplace(trade.item, trade.sell).second) {
					// said with an amount of one: "1 worms", "sell 1 rat"
					const std::string bare = words.compare(0, 5, "sell ") == 0 ? words.substr(5) : words;
					const std::string withOne = (trade.sell ? "sell 1 " : "1 ") + bare;
					if (seenOffers.insert(withOne).second) {
						dialogOffers.emplace_back(behaviour, withOne, trade.item, trade.sell, false, bare);
					}
				}
			} else if (!amountOnly && ((trade.teleports && trade.hasPrice) ||
			                           (trade.item == 0 && trade.hasPrice && travelTopics.count(trade.setsTopic)))) {
				// several rules per destination (premium, discounts): resolved per player
				if (seenOffers.insert(words).second) {
					dialogOffers.emplace_back(behaviour, words, 0, false, true);
				}
			}
		}
	}

	// Ways to say an amount of each item offer: its own words ("5 torch",
	// "sell 5 rope"), then those of the amount rules for the same item and
	// direction ("5 throwing kni" for "throwing knife")
	for (DialogRule& offer : dialogOffers) {
		if (offer.travel) {
			continue;
		}
		if (offer.sell) {
			offer.amountWays.push_back("sell {n} " + offer.bare);
		}
		offer.amountWays.push_back("{n} " + offer.bare);
		for (const NpcBehaviour* behaviour : behaviourEntries) {
			if (behaviour->situation != SITUATION_NONE || !takesAmount(behaviour)) {
				continue;
			}
			const std::string words = ruleWords(behaviour);
			const DialogTrade trade = tradeOf(behaviour, words);
			if (!words.empty() && trade.item == offer.item && trade.sell == offer.sell) {
				offer.amountWays.push_back(words.compare(0, 5, "sell ") == 0 ? "sell {n} " + words.substr(5) : "{n} " + words);
			}
		}
	}
}

// What the rule trades: its Type (or what the "yes" of the topic it sets
// creates), whether the player sells (the NPC pays on that "yes", or the
// words say "sell"), its price and topic.
// MIRRORED IN tools/npc-dialog-check.py (Dialog.trade_of): change both
BehaviourDatabase::DialogTrade BehaviourDatabase::tradeOf(const NpcBehaviour* behaviour, const std::string& words) const
{
	DialogTrade trade;
	for (const NpcBehaviourAction* action : behaviour->actions) {
		switch (action->type) {
			case BEHAVIOUR_TYPE_ITEM:
				if (action->expression && action->expression->type == BEHAVIOUR_TYPE_NUMBER) {
					trade.item = action->expression->number;
				}
				break;
			case BEHAVIOUR_TYPE_PRICE: trade.hasPrice = true; break;
			case BEHAVIOUR_TYPE_TOPIC:
				trade.hasTopic = true;
				if (action->expression && action->expression->type == BEHAVIOUR_TYPE_NUMBER) {
					trade.setsTopic = action->expression->number;
				}
				break;
			case BEHAVIOUR_TYPE_TELEPORT: trade.teleports = true; break;
			default: break;
		}
	}

	const auto created = dialogTopicItems.find(trade.setsTopic);
	if (trade.item == 0 && trade.hasPrice && !trade.teleports && created != dialogTopicItems.end()) {
		trade.item = created->second;
	}

	// the player sells when the NPC pays on "yes"; otherwise by the keywords
	trade.sell = words.compare(0, 5, "sell ") == 0;
	const auto money = dialogTopicMoney.find(trade.setsTopic);
	if (money != dialogTopicMoney.end() && money->second != 0) {
		trade.sell = money->second > 0;
	}
	return trade;
}

// The behaviour's conditions, without the money checks (the dialog shows
// offers the player cannot pay for yet; the NPC still checks on "yes").
// MIRRORED IN tools/npc-dialog-check.py (could_pass)
bool BehaviourDatabase::dialogConditionsPass(const NpcBehaviour* behaviour, Player* player, const std::string& message)
{
	for (const NpcBehaviourCondition* condition : behaviour->conditions) {
		if (condition->type == BEHAVIOUR_TYPE_OPERATION && nodeUses(condition->expression, BEHAVIOUR_TYPE_COUNTMONEY)) {
			continue;
		}
		if (!checkCondition(condition, player, message)) {
			return false;
		}
	}
	return true;
}

// What the player says for an amount of an offer, "{n}" for the number:
// of the ways analyseDialogRules found, the first whose first rule takes the
// amount and trades that item the same way. Empty when the NPC sells it one
// at a time. Called with the topic at 0.
// MIRRORED IN tools/npc-dialog-check.py (Dialog.amount_words): change both
std::string BehaviourDatabase::offerAmountWords(Player* player, const DialogRule& offer)
{
	for (const std::string& way : offer.amountWays) {
		std::string said = way;
		said.replace(said.find("{n}"), 3, "2");
		for (const NpcBehaviour* candidate : behaviourEntries) {
			if (candidate->situation != SITUATION_NONE) {
				continue;
			}
			setExchangeValues(greetingValues);
			if (!dialogConditionsPass(candidate, player, said)) {
				continue;
			}
			const DialogTrade trade = tradeOf(candidate, ruleWords(candidate));
			if (takesAmount(candidate) && trade.item == offer.item && trade.sell == offer.sell) {
				return way;
			}
			break;
		}
	}
	return std::string();
}

void BehaviourDatabase::sendDialog(Player* player, const NpcBehaviour* behaviour)
{
	if (!dialogRulesAnalysed) {
		analyseDialogRules();
	}

	// What the NPC answers (its strings, as the player will see them)
	std::string text;
	for (const NpcBehaviourAction* action : behaviour->actions) {
		if (action->type == BEHAVIOUR_TYPE_STRING) {
			text += (text.empty() ? "" : " ") + parseResponse(player, action->string);
		} else if (action->type == BEHAVIOUR_TYPE_SCRIPT && !scriptText.empty()) {
			text += (text.empty() ? "" : " ") + scriptText;
		}
	}
	const std::string lowerText = asLowerCaseString(text);

	// The lookups below evaluate rules (Count() changes Data, for one); the
	// conversation goes on with the values the answer left
	const int32_t savedTopic = topic;
	const ExchangeValues savedValues = getExchangeValues();
	const std::string savedString = string;

	// The words the NPC takes now, as this player gets them: every rule with
	// words whose other conditions pass on the current topic (the money
	// aside, as for the offers), with the values react would give it. Rules
	// that ask for the topic answer what the NPC just said; the others are
	// its keywords. Catch-alls (no words) and amount rules ("%1") are not
	// words to say. Neither are the words that only lead to small talk, until
	// the NPC mentions them.
	// MIRRORED IN tools/npc-dialog-check.py (Dialog.words): change both
	std::vector<std::string> answers, others;
	std::set<std::string> answerSet, otherSet;
	bool takesYes = false;
	for (const NpcBehaviour* candidate : behaviourEntries) {
		if (candidate->situation != SITUATION_NONE || takesAmount(candidate)) {
			continue;
		}
		const std::string words = ruleWords(candidate);
		if (words.empty()) {
			continue;
		}
		const bool onTopic = continuesTopic(candidate);
		setExchangeValues(onTopic ? savedValues : greetingValues);
		if (!dialogConditionsPass(candidate, player, words)) {
			continue;
		}
		takesYes = takesYes || (words == "yes" && (onTopic || savedTopic == 0));
		if (onTopic) {
			if (answerSet.insert(words).second) {
				answers.push_back(words);
			}
		} else if (dialogSmallTalk.count(words) != 0 && mentionAt(lowerText, words) == std::string::npos) {
			// small talk nobody asked for: no button, unless the NPC just
			// said the word (typed, it still gets its answer)
			continue;
		} else if (otherSet.insert(words).second) {
			others.push_back(words);
		}
	}
	setExchangeValues(savedValues);

	// Yes and No: the NPC asks something and takes "yes" for an answer: on
	// its topic, or, with no topic, a "yes" for any time (the Oracle's
	// greeting). On a topic, a "yes" for any time is one of the keywords.
	const bool question = takesYes && text.find('?') != std::string::npos;

	// Offers as this player gets them: the first rule that answers the words
	// decides (premium, quest discounts, vocation); the current topic is set
	// aside while looking
	std::ostringstream buy, sell, travel;
	std::set<std::string> listedOffers;
	topic = 0;
	for (const DialogRule& offer : dialogOffers) {
		for (const NpcBehaviour* candidate : behaviourEntries) {
			if (candidate->situation != SITUATION_NONE) {
				continue;
			}
			setExchangeValues(greetingValues);
			if (!dialogConditionsPass(candidate, player, offer.words)) {
				continue;
			}
			int32_t offerPrice = -1;
			price = 0;
			for (const NpcBehaviourAction* action : candidate->actions) {
				if (action->type == BEHAVIOUR_TYPE_PRICE) {
					offerPrice = evaluate(action->expression, player, offer.words);
					price = offerPrice;
				}
			}
			if (offerPrice >= 0) {
				listedOffers.insert(offer.words);
				if (offer.travel) {
					travel << (travel.tellp() > 0 ? "," : "") << "{\"name\":" << jsonString(destinationName(offer.words))
					       << ",\"price\":" << offerPrice << ",\"words\":" << jsonString(offer.words) << "}";
				} else {
					const std::string amountWords = offerAmountWords(player, offer);
					const ItemType& it = Item::items[offer.item];
					std::ostringstream& list = offer.sell ? sell : buy;
					list << (list.tellp() > 0 ? "," : "") << "{\"item\":" << (it.disguise ? it.disguiseId : it.id)
					     << ",\"name\":" << jsonString(it.name) << ",\"price\":" << offerPrice
					     << ",\"weight\":" << it.weight << ",\"stackable\":" << (it.stackable ? "true" : "false")
					     << ",\"words\":" << jsonString(offer.words)
					     << ",\"amounts\":" << (amountWords.empty() ? "false" : "true");
					if (!amountWords.empty()) {
						list << ",\"amountWords\":" << jsonString(amountWords);
					}
					// How many the player could sell now, and how many of them are
					// worn (the NPC takes those last). Not for vials and the like:
					// there it depends on what is in them.
					if (offer.sell && (it.stackable || !it.hasSubType())) {
						uint32_t worn = 0;
						for (int32_t slot = CONST_SLOT_FIRST; slot <= CONST_SLOT_LAST; ++slot) {
							const Item* item = player->getInventoryItem(static_cast<slots_t>(slot));
							if (item && item->getID() == offer.item) {
								worn += Item::countByType(item, -1);
							}
						}
						list << ",\"have\":" << player->getItemTypeCount(offer.item) << ",\"worn\":" << worn;
					}
					list << "}";
				}
			}
			break;
		}
	}
	topic = savedTopic;
	setExchangeValues(savedValues);
	string = savedString;

	// The buttons: the answers first, then the keywords; each in the order
	// the NPC's line mentions them, then the usual opening topics, then by
	// name. Yes and No, Bye and the listed offers (Trade, Travel) have
	// buttons of their own.
	// MIRRORED IN tools/npc-dialog-check.py (Dialog.keywords): change both
	auto ordered = [&lowerText](std::vector<std::string>& words) {
		static const std::vector<std::string> usual = {"job", "name", "offer", "trade"};
		std::vector<std::pair<std::pair<size_t, size_t>, std::string>> keyed;
		for (const std::string& word : words) {
			const size_t rank = std::find(usual.begin(), usual.end(), word) - usual.begin();
			keyed.emplace_back(std::make_pair(mentionAt(lowerText, word), rank), word);
		}
		std::sort(keyed.begin(), keyed.end());
		words.clear();
		for (const auto& entry : keyed) {
			words.push_back(entry.second);
		}
	};
	ordered(answers);
	ordered(others);

	std::ostringstream json;
	json << "{\"npc\":" << jsonString(npc->getName()) << ",\"id\":" << npc->getID() << ",\"text\":" << jsonString(text);
	json << ",\"money\":" << player->getMoney();
	json << ",\"question\":" << (question ? "true" : "false");
	json << ",\"keywords\":[";
	int keywords = 0;
	for (const std::string& words : answers) {
		if (!byeOrGreeting(words) && !(question && (words == "yes" || words == "no"))) {
			json << (keywords++ ? "," : "") << jsonString(words);
		}
	}
	for (const std::string& words : others) {
		if (!byeOrGreeting(words) && !(question && (words == "yes" || words == "no")) && !answerSet.count(words) &&
		        !listedOffers.count(words)) {
			json << (keywords++ ? "," : "") << jsonString(words);
		}
	}
	json << "]";

	json << ",\"buy\":[" << buy.str() << "],\"sell\":[" << sell.str() << "],\"travel\":[" << travel.str() << "]}";
	// Any size: a text over 8 KB goes in parts (ProtocolGame::sendExtendedOpcode).
	// tools/npc-dialog-size.py estimates it from this format: change both
	player->sendNpcDialog(json.str());
}

void BehaviourDatabase::sendDialogClose(Player* player)
{
	std::ostringstream json;
	json << "{\"npc\":" << jsonString(npc->getName()) << ",\"id\":" << npc->getID() << ",\"close\":true}";
	player->sendNpcDialog(json.str());
}
