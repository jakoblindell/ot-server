<script lang="ts">
	import { askFirst } from '$lib/ask.svelte';
	import AskDialog from '$lib/components/admin/AskDialog.svelte';
	import { page } from '$app/state';
	import { scrollRow } from '$lib/scrollrow';
	import './admin.css';

	let { data, children } = $props();

	const sections = $derived([
		{ title: 'Overview', links: [{ href: '/admin', label: 'Dashboard', show: true }] },
		{
			title: 'Server',
			links: [
				{ href: '/admin/log', label: 'Console', show: data.staff.can.server },
				{ href: '/admin/files', label: 'Server files', show: data.staff.can.files },
				{ href: '/admin/monsters', label: 'Monsters', show: data.staff.can.files },
				{ href: '/admin/library', label: 'Library', show: data.staff.can.files },
				{ href: '/admin/changes', label: 'Pending changes', show: data.staff.can.files },
				{ href: '/admin/config', label: 'Config & rates', show: data.staff.can.files },
				{ href: '/admin/levels', label: 'Experience & vocations', show: data.staff.can.files },
				{ href: '/admin/backups', label: 'Backups', show: data.staff.can.server }
			]
		},
		{
			title: 'Players',
			links: [
				{ href: '/admin/players', label: 'Players & accounts', show: data.staff.can.players },
				{ href: '/admin/reports', label: 'Reports', show: data.staff.can.players, count: data.openReports },
				{ href: '/admin/client-reports', label: 'Client reports', show: data.staff.can.players, count: data.openClientReports },
				{ href: '/admin/bans', label: 'Bans', show: data.staff.can.punish }
			]
		},
		{ title: 'Content', links: [{ href: '/admin/news', label: 'News posts', show: data.staff.can.news }] },
		{
			title: 'System',
			links: [
				{ href: '/admin/audit', label: 'Audit log', show: true },
				{ href: '/admin/staff', label: 'Staff & roles', show: data.staff.can.staff }
			]
		}
	]);
	const current = (href: string) => (href === '/admin' ? page.url.pathname === '/admin' : page.url.pathname.startsWith(href));
</script>

<div class="admin">
	<div class="stripe" aria-hidden="true"></div>
	<header class="top">
		<a class="brand" href="/admin">
			<span class="name">{data.serverName}</span>
			<span class="tag mono">ADMIN</span>
		</a>
		<form class="search" method="GET" action="/admin/players" role="search">
			<label for="admin-q" class="visually-hidden">Search players and accounts</label>
			<input id="admin-q" name="q" type="search" placeholder="Search characters, accounts, emails, IPs…" />
		</form>
		<div class="me">
			<a href="/">View site ↗</a>
			<span class="who"><span class="avatar mono">{data.staff.role === 'God' ? 'GD' : 'GM'}</span>{data.staff.name} <span class="muted">· {data.staff.role}</span></span>
		</div>
	</header>
	<div class="body">
		<nav class="side" aria-label="Admin">
			<div class="side-links scroll-row" data-scroll-x use:scrollRow={page.url.pathname}>
				{#each sections as section (section.title)}
					{#if section.links.some((link) => link.show)}
						<div class="group">
							<span class="mono heading">{section.title.toUpperCase()}</span>
							{#each section.links.filter((link) => link.show) as link (link.href)}
								<a href={link.href} aria-current={current(link.href) ? 'page' : undefined}
									>{link.label}{#if 'count' in link && link.count}<span class="count mono">{link.count}</span>{/if}</a
								>
							{/each}
						</div>
					{/if}
				{/each}
			</div>
		</nav>
		<main class="content">
			{#if data.serverSilent}
				<p class="flash error">The game server is not running, or it is starting. Saved changes are used as soon as it is up.</p>
			{/if}
			{#if data.pending.reloadable + data.pending.restart}
				{@const count = data.pending.reloadable + data.pending.restart}
				<div class="flash warning waiting-bar">
					<span>{count} saved {count === 1 ? 'file is' : 'files are'} not used by the server yet.</span>
					{#if data.pending.reloadable}
						<form method="POST" action="/admin/changes?/applyAll"><button class="btn primary">Use now{data.pending.restart ? ` (${data.pending.reloadable})` : ''}</button></form>
					{/if}
					{#if data.pending.restart && data.staff.can.server}
						<form
							method="POST"
							action="/admin/changes?/restart"
							use:askFirst={{ title: 'Restart the server in 5 minutes?', text: 'Players see a warning first.', button: 'Restart' }}
						>
							<input type="hidden" name="minutes" value="5" /><button class="btn">Restart in 5 minutes</button>
						</form>
					{/if}
					{#if page.url.pathname !== '/admin/changes'}<a href="/admin/changes">See what</a>{/if}
				</div>
			{/if}
			{@render children()}
		</main>
	</div>
	<AskDialog />
</div>
