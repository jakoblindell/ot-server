#!/bin/sh
# Gives an account a staff role (the first god has to be made this way; after
# that, gods can also change roles on the website under Admin > Staff & roles)
# and adds its staff character.
#   ./make-staff.sh ACCOUNT_NAME god|gamemaster|player ["Character Name"]
# Staff need two-step login (set up on the account page) before the admin
# pages open. The account's characters move to the matching game group.
#
# The staff character is "God ..." or "GM ...", after the given name or else
# the account's highest character. It starts in Thais at level 2 without a
# vocation, in the gamemaster outfit. An account that has one for the role
# gets no second one.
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
	god) type=5; group=3; prefix=God ;;
	gamemaster) type=4; group=2; prefix=GM ;;
	player) type=1; group=1; prefix='' ;;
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

# The staff character to add (none for players, or when there is one). The
# website allows no other character a name that starts with GM or God.
create=''
if [ -n "$prefix" ]; then
	existing=$(echo "SELECT name FROM players WHERE account_id = $id AND name LIKE '$prefix %' AND deletion = 0 ORDER BY id LIMIT 1;" | sql)
	if [ -z "$existing" ]; then
		if [ -z "$name" ]; then
			name=$(echo "SELECT name FROM players WHERE account_id = $id AND deletion = 0
				AND name NOT LIKE 'GM %' AND name NOT LIKE 'God %' ORDER BY level DESC, id LIMIT 1;" | sql)
		fi
		name=${name#"$prefix "}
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
VALUES ('$create', $group, $id, 2, 0, 155, 155, 100,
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
else
	left=$(echo "SELECT GROUP_CONCAT(name SEPARATOR ', ') FROM players WHERE account_id = $id AND deletion = 0
		AND (name LIKE 'GM %' OR name LIKE 'God %') HAVING COUNT(*) > 0;" | sql)
	if [ -n "$left" ]; then
		echo "Still on the account, now without powers: $left. Delete it so nobody takes it for staff."
	fi
fi
