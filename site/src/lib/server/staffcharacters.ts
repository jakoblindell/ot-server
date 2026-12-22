import type { ResultSetHeader } from 'mysql2/promise';
import { transaction } from './accounts';
import type { Row } from './db';

// An account's role and its staff character. Only the "GM ..." or "God ..."
// character has powers in the game; all others on the account are normal
// players. deploy/make-staff.sh does the same; keep the two alike.

const GOD = 5;
const GAMEMASTER = 4;
/** The game group each character gets: 3 god, 2 gamemaster, 1 player */
const GROUP = `CASE WHEN ? >= ${GOD} AND name LIKE 'God %' THEN 3 WHEN ? >= ${GAMEMASTER} AND name LIKE 'GM %' THEN 2 ELSE 1 END`;

/**
 * Sets the account's type, and adds the staff character when a gamemaster or
 * god has none. `name` is the character's name without the prefix; empty
 * takes the account's main character's.
 */
export async function setStaffRole(accountId: number, type: number, name = ''): Promise<{ error: string } | { created: string | null; left: string[] }> {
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
		const prefix = type >= GOD ? 'God' : type >= GAMEMASTER ? 'GM' : null;
		if (prefix) {
			const [existing] = await names('SELECT name FROM players WHERE account_id = ? AND name LIKE ? AND deletion = 0 LIMIT 1', [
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
				if (base.startsWith(`${prefix} `)) base = base.slice(prefix.length + 1);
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
		return { created, left };
	});
}
