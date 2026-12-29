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

#include "party.h"
#include "game.h"
#include "configmanager.h"
#include "events.h"
#include "chat.h"

extern Game g_game;
extern Chat* g_chat;
extern ConfigManager g_config;
extern Events* g_events;

Party::Party(Player* leader) : leader(leader)
{
	leader->setParty(this);
}

void Party::disband()
{
	if (!g_events->eventPartyOnDisband(this)) {
		return;
	}


	Player* currentLeader = leader;
	leader = nullptr;

	// leave the party channel while still in the party (the channel is
	// found through the player's party)
	currentLeader->sendClosePrivate(CHANNEL_PARTY);
	currentLeader->setParty(nullptr);
	currentLeader->sendPartyStatus();
	g_game.updatePlayerShield(currentLeader);
	currentLeader->sendCreatureSkull(currentLeader);
	currentLeader->sendTextMessage(MESSAGE_INFO_DESCR, "Your party has been disbanded.");

	for (Player* invitee : inviteList) {
		invitee->removePartyInvitation(this);
		currentLeader->sendCreatureShield(invitee);
	}
	inviteList.clear();

	for (Player* member : memberList) {
		member->sendClosePrivate(CHANNEL_PARTY);
		member->setParty(nullptr);
		member->sendPartyStatus();
		member->sendTextMessage(MESSAGE_INFO_DESCR, "Your party has been disbanded.");
	}

	for (Player* member : memberList) {
		g_game.updatePlayerShield(member);

		for (Player* otherMember : memberList) {
			otherMember->sendCreatureSkull(member);
		}

		member->sendCreatureSkull(currentLeader);
		currentLeader->sendCreatureSkull(member);
	}

	memberList.clear();
	g_chat->deletePartyChannel(this);
	delete this;
}

bool Party::leaveParty(Player* player)
{
	if (!player) {
		return false;
	}

	if (player->getParty() != this && leader != player) {
		return false;
	}

	if (!g_events->eventPartyOnLeave(this, player)) {
		return false;
	}

	bool missingLeader = false;
	if (leader == player) {
		if (!memberList.empty()) {
			if (memberList.size() == 1 && inviteList.empty()) {
				missingLeader = true;
			} else {
				passPartyLeadership(memberList.front());
			}
		} else {
			missingLeader = true;
		}
	}

	//since we already passed the leadership, we remove the player from the list
	auto it = std::find(memberList.begin(), memberList.end(), player);
	if (it != memberList.end()) {
		memberList.erase(it);
	}

	// leave the party channel while still in the party
	player->sendClosePrivate(CHANNEL_PARTY);
	player->setParty(nullptr);
	player->sendPartyStatus();
	ticksMap.erase(player->getID());
	g_game.updatePlayerShield(player);

	for (Player* member : memberList) {
		member->sendCreatureSkull(player);
		player->sendPlayerPartyIcons(member);
	}

	leader->sendCreatureSkull(player);
	player->sendCreatureSkull(player);
	player->sendPlayerPartyIcons(leader);

	player->sendTextMessage(MESSAGE_INFO_DESCR, "You have left the party.");

	updateSharedExperience();

	std::ostringstream ss;
	ss << player->getName() << " has left the party.";
	broadcastPartyMessage(MESSAGE_INFO_DESCR, ss.str());

	if (missingLeader || empty()) {
		disband();
	} else {
		updateStatus();
	}

	return true;
}

bool Party::passPartyLeadership(Player* player)
{
	if (!player || leader == player || player->getParty() != this) {
		return false;
	}

	//Remove it before to broadcast the message correctly
	auto it = std::find(memberList.begin(), memberList.end(), player);
	if (it != memberList.end()) {
		memberList.erase(it);
	}

	std::ostringstream ss;
	ss << player->getName() << " is now the leader of the party.";
	broadcastPartyMessage(MESSAGE_INFO_DESCR, ss.str(), true);

	Player* oldLeader = leader;
	leader = player;

	memberList.insert(memberList.begin(), oldLeader);

	updateSharedExperience();

	for (Player* member : memberList) {
		member->sendCreatureShield(oldLeader);
		member->sendCreatureShield(leader);
	}

	for (Player* invitee : inviteList) {
		invitee->sendCreatureShield(oldLeader);
		invitee->sendCreatureShield(leader);
	}

	leader->sendCreatureShield(oldLeader);
	leader->sendCreatureShield(leader);

	player->sendTextMessage(MESSAGE_INFO_DESCR, "You are now the leader of the party.");
	updateStatus();
	return true;
}

bool Party::joinParty(Player& player)
{
	if (!g_events->eventPartyOnJoin(this, &player)) {
		return false;
	}

	auto it = std::find(inviteList.begin(), inviteList.end(), &player);
	if (it == inviteList.end()) {
		return false;
	}

	inviteList.erase(it);

	std::ostringstream ss;
	ss << player.getName() << " has joined the party.";
	broadcastPartyMessage(MESSAGE_INFO_DESCR, ss.str());

	player.setParty(this);

	g_game.updatePlayerShield(&player);

	for (Player* member : memberList) {
		member->sendCreatureSkull(&player);
		player.sendPlayerPartyIcons(member);
	}

	player.sendCreatureSkull(&player);
	leader->sendCreatureSkull(&player);
	player.sendPlayerPartyIcons(leader);

	memberList.push_back(&player);

	player.removePartyInvitation(this);
	updateStatus();

	const std::string& leaderName = leader->getName();
	ss.str(std::string());
	ss << "You have joined " << leaderName << "'" << (leaderName.back() == 's' ? "" : "s") <<
	   " party. Open the party channel to communicate with your companions.";
	player.sendTextMessage(MESSAGE_INFO_DESCR, ss.str());
	return true;
}

bool Party::removeInvite(Player& player, bool removeFromPlayer/* = true*/)
{
	auto it = std::find(inviteList.begin(), inviteList.end(), &player);
	if (it == inviteList.end()) {
		return false;
	}

	inviteList.erase(it);

	leader->sendCreatureShield(&player);
	player.sendCreatureShield(leader);

	if (removeFromPlayer) {
		player.removePartyInvitation(this);
	}

	if (empty()) {
		disband();
	} else {
		updateStatus();
	}

	return true;
}

void Party::revokeInvitation(Player& player)
{
	std::ostringstream ss;
	ss << leader->getName() << " has revoked " << (leader->getSex() == PLAYERSEX_FEMALE ? "her" : "his") << " invitation.";
	player.sendTextMessage(MESSAGE_INFO_DESCR, ss.str());

	ss.str(std::string());
	ss << "Invitation for " << player.getName() << " has been revoked.";
	leader->sendTextMessage(MESSAGE_INFO_DESCR, ss.str());

	removeInvite(player);
}

bool Party::invitePlayer(Player& player)
{
	if (isPlayerInvited(&player)) {
		return false;
	}

	std::ostringstream ss;
	ss << player.getName() << " has been invited.";

	if (memberList.empty() && inviteList.empty()) {
		ss << " Open the party channel to communicate with your members. Type !share to enable/disable party experience share.";
		g_game.updatePlayerShield(leader);
		leader->sendCreatureSkull(leader);
	}

	leader->sendTextMessage(MESSAGE_INFO_DESCR, ss.str());

	inviteList.push_back(&player);

	leader->sendCreatureShield(&player);
	player.sendCreatureShield(leader);

	player.addPartyInvitation(this);

	ss.str(std::string());
	ss << leader->getName() << " has invited you to " << (leader->getSex() == PLAYERSEX_FEMALE ? "her" : "his") << " party.";
	player.sendTextMessage(MESSAGE_INFO_DESCR, ss.str());
	updateStatus();
	return true;
}

bool Party::isPlayerInvited(const Player* player) const
{
	return std::find(inviteList.begin(), inviteList.end(), player) != inviteList.end();
}

void Party::updateAllPartyIcons()
{
	for (Player* member : memberList) {
		for (Player* otherMember : memberList) {
			member->sendCreatureShield(otherMember);
		}

		member->sendCreatureShield(leader);
		leader->sendCreatureShield(member);
	}
	leader->sendCreatureShield(leader);
}

void Party::broadcastPartyMessage(MessageClasses msgClass, const std::string& msg, bool sendToInvitations /*= false*/)
{
	for (Player* member : memberList) {
		member->sendTextMessage(msgClass, msg);
	}

	leader->sendTextMessage(msgClass, msg);

	if (sendToInvitations) {
		for (Player* invitee : inviteList) {
			invitee->sendTextMessage(msgClass, msg);
		}
	}
}

void Party::broadcastPartyLoot(const std::string& loot)
{
	leader->sendTextMessage(MESSAGE_INFO_DESCR, loot);

	for (Player* member : memberList) {
		member->sendTextMessage(MESSAGE_INFO_DESCR, loot);
	}
}

uint32_t Party::getHighestLevel() const
{
	uint32_t highestLevel = leader->getLevel();
	for (const Player* member : memberList) {
		highestLevel = std::max<uint32_t>(highestLevel, member->getLevel());
	}
	return highestLevel;
}

uint32_t Party::getLowestShareLevel(uint32_t highestLevel) const
{
	// partyShareLevelSpan "2/3": a level 120 shares with 80, not with 79
	const auto span = g_config.getPartyShareLevelSpan();
	return (static_cast<uint64_t>(highestLevel) * span.first + span.second - 1) / span.second;
}

PartyShareProblem_t Party::getShareProblem(const Player* player, uint32_t highestLevel) const
{
	if (player->getLevel() < getLowestShareLevel(highestLevel)) {
		return PARTYSHARE_LEVEL;
	}

	const Position& leaderPos = leader->getPosition();
	const Position& playerPos = player->getPosition();
	const int32_t range = g_config.getNumber(ConfigManager::PARTY_SHARE_RANGE);
	if (leaderPos.z != playerPos.z || Position::getDistanceX(leaderPos, playerPos) > range || Position::getDistanceY(leaderPos, playerPos) > range) {
		return PARTYSHARE_RANGE;
	}

	const int64_t activeTicks = static_cast<int64_t>(g_config.getNumber(ConfigManager::PARTY_SHARE_ACTIVE_MINUTES)) * 60 * 1000;
	if (activeTicks > 0) {
		auto it = ticksMap.find(player->getID());
		if (it == ticksMap.end() || OTSYS_TIME() - it->second > activeTicks) {
			return PARTYSHARE_INACTIVE;
		}
	}
	return PARTYSHARE_OK;
}

void Party::updateSharedExperience()
{
	if (sharedExpActive) {
		bool result = canEnableSharedExperience();
		if (result != sharedExpEnabled) {
			sharedExpEnabled = result;
			updateAllPartyIcons();
		}
	}
}

bool Party::setSharedExperience(Player* player, bool sharedExpActive)
{
	if (!player || leader != player) {
		return false;
	}

	if (this->sharedExpActive == sharedExpActive) {
		return true;
	}

	this->sharedExpActive = sharedExpActive;
	this->sharedExpEnabled = sharedExpActive && canEnableSharedExperience();

	if (!sharedExpActive) {
		leader->sendTextMessage(MESSAGE_INFO_DESCR, "Shared Experience has been deactivated.");
	} else if (sharedExpEnabled) {
		leader->sendTextMessage(MESSAGE_INFO_DESCR, "Shared Experience is now active.");
	} else {
		leader->sendTextMessage(MESSAGE_INFO_DESCR, "Shared Experience has been activated, but is waiting. " + getShareReason());
	}

	updateAllPartyIcons();
	updateStatus();
	return true;
}

uint32_t Party::getSharedExperienceBonus() const
{
	const int32_t bonus = g_config.getNumber(ConfigManager::PARTY_SHARE_BONUS) * static_cast<int32_t>(memberList.size() + 1);
	return std::max<int32_t>(0, std::min<int32_t>(bonus, g_config.getNumber(ConfigManager::PARTY_SHARE_BONUS_MAX)));
}

void Party::shareExperience(uint64_t experience, Creature* source/* = nullptr*/)
{
	if (experience == 0) {
		return;
	}

	// Everyone gets an equal part, rounded up. Each member's own experience
	// stage and other rates come on top (Player:onGainExperience).
	const uint64_t parts = 100 * (memberList.size() + 1);
	uint64_t shareExperience = (experience * (100 + getSharedExperienceBonus()) + parts - 1) / parts;
	g_events->eventPartyOnShareExperience(this, shareExperience);

	for (Player* member : memberList) {
		member->onGainSharedExperience(shareExperience, source);
	}
	leader->onGainSharedExperience(shareExperience, source);
}

bool Party::canUseSharedExperience(const Player* player) const
{
	return !memberList.empty() && getShareProblem(player, getHighestLevel()) == PARTYSHARE_OK;
}

bool Party::canEnableSharedExperience() const
{
	if (memberList.empty()) {
		return false;
	}

	const uint32_t highestLevel = getHighestLevel();
	if (getShareProblem(leader, highestLevel) != PARTYSHARE_OK) {
		return false;
	}

	for (const Player* member : memberList) {
		if (getShareProblem(member, highestLevel) != PARTYSHARE_OK) {
			return false;
		}
	}
	return true;
}

void Party::updatePlayerTicks(Player* player, uint32_t points)
{
	if (points != 0 && !player->hasFlag(PlayerFlag_NotGainInFight)) {
		ticksMap[player->getID()] = OTSYS_TIME();
		updateSharedExperience();
	}
}

// Why the party does not share, in one sentence; empty when nothing is in the
// way. The level span comes first: moving or fighting does not fix that one.
std::string Party::getShareReason() const
{
	if (memberList.empty()) {
		return "Nobody else is in the party yet.";
	}

	const uint32_t highestLevel = getHighestLevel();
	const Player* player = leader;
	PartyShareProblem_t problem = getShareProblem(leader, highestLevel);
	for (const Player* member : memberList) {
		PartyShareProblem_t memberProblem = getShareProblem(member, highestLevel);
		if (memberProblem != PARTYSHARE_OK && (problem == PARTYSHARE_OK || memberProblem < problem)) {
			player = member;
			problem = memberProblem;
		}
	}

	std::ostringstream ss;
	switch (problem) {
		case PARTYSHARE_LEVEL:
			ss << "Level span: " << player->getName() << " is too low (level " << player->getLevel() << ", needs " << getLowestShareLevel(highestLevel) << ").";
			break;
		case PARTYSHARE_RANGE:
			ss << "Too far away: " << player->getName() << " must be on the same floor as " << leader->getName() << ", within " << g_config.getNumber(ConfigManager::PARTY_SHARE_RANGE) << " squares.";
			break;
		case PARTYSHARE_INACTIVE: {
			const int32_t minutes = g_config.getNumber(ConfigManager::PARTY_SHARE_ACTIVE_MINUTES);
			ss << "Not active: " << player->getName() << " has not attacked a monster or healed a member in the last " << (minutes == 1 ? "minute." : std::to_string(minutes) + " minutes.");
			break;
		}
		default:
			break;
	}
	return ss.str();
}

static std::string jsonText(const std::string& text)
{
	std::string out = "\"";
	for (char c : text) {
		if (c == '"' || c == '\\') {
			out += '\\';
		}
		if (static_cast<unsigned char>(c) >= 0x20) {
			out += c;
		}
	}
	return out + '"';
}

// The party for our client's Party page (extended opcode 106, "party"):
// {"party":{"sharing":"off|on|waiting","reason":"...","bonus":10,
//  "members":[{"name":"...","level":80,"problem":"level|range|inactive"}],
//  "invited":["..."]}}
// The first member is the leader; no members: not in a party.
std::string Party::getStatus() const
{
	const uint32_t highestLevel = getHighestLevel();
	std::ostringstream ss;

	auto addMember = [&](const Player* player) {
		ss << "{\"name\":" << jsonText(player->getName()) << ",\"level\":" << player->getLevel();
		PartyShareProblem_t problem = getShareProblem(player, highestLevel);
		if (problem == PARTYSHARE_LEVEL) {
			ss << ",\"problem\":\"level\"";
		} else if (sharedExpActive && problem == PARTYSHARE_RANGE) {
			ss << ",\"problem\":\"range\"";
		} else if (sharedExpActive && problem == PARTYSHARE_INACTIVE) {
			ss << ",\"problem\":\"inactive\"";
		}
		ss << '}';
	};

	ss << "{\"party\":{\"sharing\":\"" << (!sharedExpActive ? "off" : (sharedExpEnabled ? "on" : "waiting")) << '"';
	if (sharedExpActive && !sharedExpEnabled) {
		ss << ",\"reason\":" << jsonText(getShareReason());
	}
	ss << ",\"bonus\":" << getSharedExperienceBonus() << ",\"members\":[";
	addMember(leader);
	for (const Player* member : memberList) {
		ss << ',';
		addMember(member);
	}
	ss << "],\"invited\":[";
	for (size_t i = 0; i < inviteList.size(); ++i) {
		ss << (i ? "," : "") << jsonText(inviteList[i]->getName());
	}
	ss << "]}}";
	return ss.str();
}

// Every second (Player::onThink of the leader) and when the party changes:
// members become inactive just by time passing
void Party::updateStatus()
{
	updateSharedExperience();

	std::string status = getStatus();
	if (status == lastStatus) {
		return;
	}
	lastStatus = std::move(status);

	if (sharedExpActive) {
		// who blinks (is in the way) may have changed
		updateAllPartyIcons();
	}

	leader->sendPartyStatus();
	for (const Player* member : memberList) {
		member->sendPartyStatus();
	}
}

bool Party::canOpenCorpse(uint32_t ownerId) const
{
	if (Player* player = g_game.getPlayerByID(ownerId)) {
		return leader->getID() == ownerId || player->getParty() == this;
	}
	return false;
}
