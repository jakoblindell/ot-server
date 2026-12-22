import { emailError } from './accounts';
import { execute, query } from './db';
import { themeIds } from '$lib/themes';

// Site-wide settings staff can change (site_settings), with defaults. These
// are on Admin > Config & rates.
export const SITE_FIELDS = [
	{ key: 'guildMinLevel', label: 'Level to found a guild', kind: 'number', initial: '8' },
	{ key: 'commentMinLevel', label: 'Level to comment on news', kind: 'number', initial: '8' },
	{ key: 'discordUrl', label: 'Discord link', kind: 'text', initial: '', hint: 'On the home and support pages. Empty: none' },
	{ key: 'supportEmail', label: 'Support email', kind: 'text', initial: '', hint: 'On the support page. Empty: none' },
	{ key: 'defaultTheme', label: 'Colour scheme', kind: 'choice', choices: themeIds, initial: 'gold', hint: 'For visitors who have not picked one' }
] as const;

const defaults: Record<string, string> = Object.fromEntries(SITE_FIELDS.map((field) => [field.key, field.initial]));

let cache: Record<string, string> | undefined;

export async function getSettings() {
	if (!cache) {
		const rows = await query<{ name: string; value: string }>('SELECT name, value FROM site_settings');
		cache = { ...defaults, ...Object.fromEntries(rows.map((row) => [row.name, row.value])) };
	}
	return cache;
}

export async function setSetting(name: string, value: string) {
	await execute('INSERT INTO site_settings (name, value) VALUES (:name, :value) ON DUPLICATE KEY UPDATE value = :value', { name, value });
	cache = undefined;
}

export async function guildMinLevel() {
	return Number((await getSettings()).guildMinLevel);
}

export async function commentMinLevel() {
	return Number((await getSettings()).commentMinLevel);
}

/** Why a value of SITE_FIELDS cannot be saved, or null */
export function siteFieldError(field: (typeof SITE_FIELDS)[number], value: string): string | null {
	if (field.kind === 'number' && !/^[1-9]\d{0,3}$/.test(value)) return `${field.label}: enter a level from 1.`;
	if (field.kind === 'choice' && !field.choices.includes(value)) return `${field.label}: pick one of the choices.`;
	if (field.key === 'discordUrl' && value && !/^https:\/\/[^\s"'<>]+$/.test(value)) return `${field.label}: enter an https:// address.`;
	if (field.key === 'supportEmail' && value && emailError(value)) return `${field.label}: ${emailError(value)}`;
	return null;
}
