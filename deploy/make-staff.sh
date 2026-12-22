#!/bin/sh
# Gives an account a staff role (the first god has to be made this way; after
# that, gods can also change roles on the website under Admin > Staff & roles)
# and adds its staff character.
#   ./make-staff.sh ACCOUNT_NAME god|gamemaster|player ["Character Name"]
# Staff need two-step login (set up on the account page) before the admin
# pages open.
#
# The staff character is "God ..." or "GM ...", after the given name or else
# the account's main character. It starts in Thais at level 2 without a
# vocation, in the gamemaster outfit. An account that has one for the role
# gets no second one. Only that character has powers in the game: all others
# on the account are normal players.
#
# The website does the same (site/src/lib/server/staffcharacters.ts); keep
# the two alike.
set -eu

if [ $# -lt 2 ] || [ $# -gt 3 ]; then
	echo "usage: $0 ACCOUNT_NAME god|gamemaster|player [\"Character Name\"]" >&2
	exit 1
fi

account=$1
name=${3:-}

case $account in
	*[!A-Za-z0-9]*|'') echo "the account name may only contain letters and digits" >&2; exit 1 ;;
esac
case $2 in
	god) type=5; prefix=God ;;
	gamemaster) type=4; prefix=GM ;;
	player) type=1; prefix='' ;;
	*) echo "role must be god, gamemaster or player" >&2; exit 1 ;;
esac

cd "$(dirname "$0")"

sql() {
	docker compose exec -T db sh -c 'mariadb -N -B -u"$MARIADB_USER" -p"$MARIADB_PASSWORD" "$MARIADB_DATABASE"'
}

id=$(echo "SELECT id FROM accounts WHERE name = '$account';" | sql)
if [ -z "$id" ]; then
	echo "there is no account named $account" >&2
	exit 1
fi

# The game group each character gets: 3 god, 2 gamemaster, 1 player
group="CASE WHEN $type >= 5 AND name LIKE 'God %' THEN 3 WHEN $type >= 4 AND name LIKE 'GM %' THEN 2 ELSE 1 END"

# The game writes a character's group back when it logs out
online=$(echo "SELECT GROUP_CONCAT(name SEPARATOR ', ') FROM players WHERE account_id = $id AND group_id <> $group
	AND id IN (SELECT player_id FROM players_online) HAVING COUNT(*) > 0;" | sql)
if [ -n "$online" ]; then
	echo "log out first, then run this again: $online" >&2
	exit 1
fi

# The staff character to add (none for players, or when there is one). The
# website allows no other character a name that starts with GM or God.
create=''
if [ -n "$prefix" ]; then
	existing=$(echo "SELECT name FROM players WHERE account_id = $id AND name LIKE '$prefix %' AND deletion = 0 ORDER BY id LIMIT 1;" | sql)
	if [ -z "$existing" ]; then
		if [ -z "$name" ]; then
			name=$(echo "SELECT name FROM players WHERE account_id = $id AND deletion = 0
				AND name NOT LIKE 'GM %' AND name NOT LIKE 'God %' ORDER BY group_id DESC, level DESC, id LIMIT 1;" | sql)
		fi
		# Without a "GM" or "God" of its own, however it is written
		while :; do
			case $name in
				[Gg][Mm]\ *) name=${name#???} ;;
				[Gg][Oo][Dd]\ *) name=${name#????} ;;
				[Gg][Mm]|[Gg][Oo][Dd]) name='' ;;
				*) break ;;
			esac
		done
		case $name in
			'') echo "the account has no character to name it after; give a name: $0 $account $2 \"Character Name\"" >&2; exit 1 ;;
			*[!A-Za-z\ ]*|' '*|*' '|*'  '*) echo "the character name may only contain letters and single spaces" >&2; exit 1 ;;
		esac
		if [ ${#name} -gt 20 ]; then
			echo "the character name may have at most 20 letters" >&2
			exit 1
		fi
		create="$prefix $name"
		if [ -n "$(echo "SELECT id FROM players WHERE name = '$create';" | sql)" ]; then
			echo "the name $create is taken; give another: $0 $account $2 \"Character Name\"" >&2
			exit 1
		fi
		if [ -t 0 ]; then
			printf 'Name will be %s. OK? [y/N] ' "$create"
			read -r answer
			case $answer in
				[Yy]*) ;;
				*) echo "Nothing changed."; exit 1 ;;
			esac
		fi
	fi
fi

{
	echo "START TRANSACTION;"
	if [ -n "$create" ]; then
		# - looktype 75: the gamemaster outfit
		# - storage 17571: firstitems.lua has run (it would give the
		#   Rookgaard gear and its outfit)
		# - lastlogin: not the first login, which asks for an outfit
		cat <<SQL
INSERT INTO players (name, group_id, account_id, level, vocation, health, healthmax, experience,
                     looktype, maglevel, mana, manamax, soul, town_id, posx, posy, posz, cap, sex,
                     lastlogin, conditions)
VALUES ('$create', 1, $id, 2, 0, 155, 155, 100,
        75, 0, 5, 5, 100, 1, 32369, 32241, 7, 410, 1,
        UNIX_TIMESTAMP(), '');
SET @player_id = LAST_INSERT_ID();
INSERT INTO player_storage (player_id, \`key\`, value) VALUES (@player_id, 17571, 1);
-- Znote AAC and the power gamers statistics expect a row per character
INSERT INTO znote_players (player_id, created, hide_char, comment)
VALUES (@player_id, UNIX_TIMESTAMP(), 0, '');
SQL
	fi
	cat <<SQL
UPDATE accounts SET type = $type WHERE id = $id;
UPDATE players SET group_id = $group WHERE account_id = $id;
COMMIT;
SQL
} | sql

echo "$account is now $2."
if [ -n "$create" ]; then
	echo "Added the character $create."
elif [ -n "$prefix" ]; then
	echo "It already has the character $existing."
fi
left=$(echo "SELECT GROUP_CONCAT(name SEPARATOR ', ') FROM players WHERE account_id = $id AND deletion = 0
	AND group_id = 1 AND (name LIKE 'GM %' OR name LIKE 'God %') HAVING COUNT(*) > 0;" | sql)
if [ -n "$left" ]; then
	echo "Without powers now, but still named like staff: $left. Better delete it."
fi
