import type { ResultSetHeader } from 'mysql2/promise';
import { transaction } from './accounts';
import { query, type Row } from './db';
import { staffBaseName, staffPrefix } from '$lib/staffname';

// An account's role and its staff character. Only the "GM ..." or "God ..."
// character has powers in the game; all others on the account are normal
// players. deploy/make-staff.sh does the same; keep the two alike.

const GOD = 5;
const GAMEMASTER = 4;
/** The game group each character gets: 3 god, 2 gamemaster, 1 player */
const GROUP = `CASE WHEN ? >= ${GOD} AND name LIKE 'God %' THEN 3 WHEN ? >= ${GAMEMASTER} AND name LIKE 'GM %' THEN 2 ELSE 1 END`;

/**
 * Sets the account's type, and adds the staff character when a gamemaster or
 * god has none. `name` is the character's name, with or without the prefix;
 * empty takes the account's main character's.
 */
export async function setStaffRole(accountId: number, type: number, name = ''): Promise<{ error: string } | { created: string | null; existing: string | null; left: string[] }> {
	return transaction(async (connection) => {
		const names = async (sql: string, values: (string | number)[]) => {
			const [rows] = await connection.query<Row[]>(sql, values);
			return rows.map((row) => String(row.name));
		};
		// The game writes a character's group back when it logs out
		const online = await names(
			`SELECT name FROM players WHERE account_id = ? AND group_id <> ${GROUP} AND id IN (SELECT player_id FROM players_online)`,
			[accountId, type, type]
		);
		if (online.length) return { error: `Log out or kick ${online.join(', ')} first, then set the role again.` };

		let created: string | null = null;
		let existing: string | null = null;
		const prefix = staffPrefix(type);
		if (prefix) {
			[existing = null] = await names('SELECT name FROM players WHERE account_id = ? AND name LIKE ? AND deletion = 0 LIMIT 1', [
				accountId,
				`${prefix} %`
			]);
			if (!existing) {
				let base = name.trim();
				if (!base) {
					[base = ''] = await names(
						`SELECT name FROM players WHERE account_id = ? AND deletion = 0 AND name NOT LIKE 'GM %' AND name NOT LIKE 'God %'
						 ORDER BY group_id DESC, level DESC, id LIMIT 1`,
						[accountId]
					);
				}
				base = staffBaseName(base);
				if (!base) return { error: 'The account has no character to name the staff character after. Give a name.' };
				if (!/^[A-Za-z]+( [A-Za-z]+)*$/.test(base) || base.length > 20) {
					return { error: 'The staff character\'s name may have at most 20 letters, with single spaces. Give another.' };
				}
				created = `${prefix} ${base}`;
				if ((await names('SELECT name FROM players WHERE name = ?', [created])).length) {
					return { error: `The name ${created} is taken. Give another.` };
				}
				// In Thais, in the gamemaster outfit (75). With a last login the
				// game does not ask for an outfit, and storage 17571 says that
				// firstitems.lua has run (it would give the Rookgaard gear and
				// its outfit).
				const [player] = await connection.execute<ResultSetHeader>(
					`INSERT INTO players (name, group_id, account_id, level, vocation, health, healthmax, experience,
						looktype, maglevel, mana, manamax, soul, town_id, posx, posy, posz, cap, sex, lastlogin, conditions)
					 VALUES (?, 1, ?, 2, 0, 155, 155, 100, 75, 0, 5, 5, 100, 1, 32369, 32241, 7, 410, 1, UNIX_TIMESTAMP(), '')`,
					[created, accountId]
				);
				await connection.execute('INSERT INTO player_storage (player_id, `key`, value) VALUES (?, 17571, 1)', [player.insertId]);
				await connection.execute(
					`INSERT INTO znote_players (player_id, created, hide_char, comment) VALUES (?, UNIX_TIMESTAMP(), 0, '')`,
					[player.insertId]
				);
			}
		}
		await connection.execute('UPDATE accounts SET type = ? WHERE id = ?', [type, accountId]);
		await connection.query(`UPDATE players SET group_id = ${GROUP} WHERE account_id = ?`, [type, type, accountId]);
		const left = await names(
			`SELECT name FROM players WHERE account_id = ? AND deletion = 0 AND group_id = 1 AND (name LIKE 'GM %' OR name LIKE 'God %')`,
			[accountId]
		);
		return { created, existing, left };
	});
}

/** The characters named like staff, whoever's they are */
export async function staffCharacters() {
	return query<{ name: string; account: string; group_id: number; online: number }>(
		`SELECT p.name, a.name AS account, p.group_id, (o.player_id IS NOT NULL) AS online
		 FROM players p JOIN accounts a ON a.id = p.account_id LEFT JOIN players_online o ON o.player_id = p.id
		 WHERE (p.name LIKE 'GM %' OR p.name LIKE 'God %') AND p.deletion = 0 ORDER BY p.group_id DESC, p.name`
	);
}

/** Deletes a staff character at once, so its name is free again */
export async function deleteStaffCharacter(name: string): Promise<{ error: string } | { deleted: string; accountId: number }> {
	return transaction(async (connection) => {
		const [rows] = await connection.query<Row[]>(
			`SELECT p.id, p.name, p.account_id, (o.player_id IS NOT NULL) AS online FROM players p LEFT JOIN players_online o ON o.player_id = p.id
			 WHERE p.name = ? AND (p.name LIKE 'GM %' OR p.name LIKE 'God %') FOR UPDATE`,
			[name]
		);
		const character = rows[0];
		if (!character) return { error: 'No such staff character.' };
		if (character.online) return { error: `Log out or kick ${character.name} first.` };
		await connection.execute('DELETE FROM players WHERE id = ?', [character.id]);
		// Znote's per-character row has no foreign key
		await connection.execute('DELETE FROM znote_players WHERE player_id = ?', [character.id]);
		return { deleted: String(character.name), accountId: Number(character.account_id) };
	});
}
