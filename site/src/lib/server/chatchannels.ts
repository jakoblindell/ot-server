import { SPEAKERS, type ChannelLimits } from '$lib/chatchannels';
import { attr, withAttr } from './progress';

// The limits of the players' channels in chatchannels.xml. Values are
// written in place, so the rest of the file stays as it is.

export const CHANNELS_FILE = 'data/chatchannels/chatchannels.xml';

const COMMENT_OR_CHANNEL = /<!--[\s\S]*?-->|<channel\s[^>]*>/gi;
const isPublic = (tag: string) => /^(1|true|yes)$/i.test(attr(tag, 'public') ?? '');

const limitsOf = (tag: string): ChannelLimits => ({
	id: attr(tag, 'id') ?? '',
	name: attr(tag, 'name') ?? '?',
	level: attr(tag, 'level') ?? '0',
	seconds: attr(tag, 'seconds') ?? '0',
	speak: attr(tag, 'speak') ?? 'everyone'
});

/** The channels every player can have (staff channels have no limits to set) */
export function readChannels(content: string): ChannelLimits[] {
	return [...content.matchAll(COMMENT_OR_CHANNEL)].map(([tag]) => tag).filter((tag) => !tag.startsWith('<!--') && isPublic(tag)).map(limitsOf);
}

/** `get` gives what staff entered, null for a field that was not sent */
export function writeChannels(content: string, get: (id: string, key: 'level' | 'seconds' | 'speak') => string | null): string {
	return content.replace(COMMENT_OR_CHANNEL, (tag) => {
		if (tag.startsWith('<!--') || !isPublic(tag)) return tag;
		const before = limitsOf(tag);
		for (const { key, label, most } of [
			{ key: 'level', label: 'Lowest level', most: 65535 },
			{ key: 'seconds', label: 'Time between messages', most: 86400 }
		] as const) {
			const value = get(before.id, key)?.trim();
			if (value === undefined || value === before[key]) continue;
			if (!/^\d{1,5}$/.test(value) || Number(value) > most) throw new Error(`${before.name}, ${label.toLowerCase()}: enter a whole number from 0 to ${most}`);
			tag = withAttr(tag, key, String(Number(value)));
		}
		const speak = get(before.id, 'speak');
		if (speak !== null && speak !== before.speak) {
			if (!SPEAKERS.some(({ value }) => value === speak)) throw new Error(`${before.name}: pick who may write from the list`);
			tag = withAttr(tag, 'speak', speak);
		}
		return tag;
	});
}
