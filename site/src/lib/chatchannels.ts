/** Who may write in a channel (the server's `speak` values) */
export const SPEAKERS = [
	{ value: 'everyone', label: 'Everyone' },
	{ value: 'tutors', label: 'Tutors and game masters' },
	{ value: 'gamemasters', label: 'Game masters' }
] as const;

export type ChannelLimits = { id: string; name: string; level: string; seconds: string; speak: string };
