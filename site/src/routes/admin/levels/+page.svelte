<script lang="ts">
	import { enhance } from '$app/forms';
	import RemoveButton from '$lib/components/admin/RemoveButton.svelte';
	import SaveBar from '$lib/components/admin/SaveBar.svelte';
	import { trackDirty } from '$lib/dirty';
	import { saveForm } from '$lib/saveform';
	import { VOCATION_TABLES } from '$lib/progress';

	let { data, form } = $props();

	const loaded = () => (data.available ? data.stages.map(({ from, rate }) => ({ from: String(from), rate: String(rate) })) : []);
	let stages = $state(loaded());
	const stagesDirty = $derived(JSON.stringify(stages) !== JSON.stringify(loaded()));
	let vocationsDirty = $state(false);

	const until = (index: number) => {
		const next = Number(stages[index + 1]?.from);
		return index === stages.length - 1 ? 'and up' : Number.isFinite(next) && next > Number(stages[index].from) ? `to ${next - 1}` : '…';
	};
	const add = () => {
		const last = stages.at(-1);
		stages.push({ from: String((Number(last?.from) || 0) + (last ? 10 : 1)), rate: last?.rate ?? '1' });
	};
	const remove = (index: number) => {
		stages.splice(index, 1);
		if (stages.length) stages[0].from = '1';
	};
</script>

<svelte:head>
	<title>Experience & vocations · Admin · {data.serverName}</title>
</svelte:head>

<div class="page-head">
	<div>
		<h1>Experience &amp; vocations</h1>
		<p>How fast players level, and what each vocation gets. Players who are online get the new values at once.</p>
	</div>
</div>

{#if form?.warning}<p class="flash warning" role="status">{form.warning}</p>{/if}
{#if form?.message}<p class="flash" role="status">{form.message}</p>{/if}
{#if form?.error}<p class="flash error" role="alert">{form.error}</p>{/if}

{#if !data.available}
	<p class="flash error">The game files are not set up yet: the server creates them on its first start.</p>
{:else}
	<form method="POST" action="?/stages" class="stacked" use:enhance={saveForm(() => (stages = loaded()))}>
		<section class="panel">
			<div class="panel-head"><h2>Experience stages</h2><a href="/admin/files?file=data%2FXML%2Fstages.xml">Edit as a file</a></div>
			<div class="panel-body">
				{#if data.stagesOn}
					<p class="muted intro">A monster's experience times this. It counts for every vocation, also none.</p>
				{:else}
					<p class="flash warning">The stages are off: every level gets {data.rateExp}×. Turn them on under <a href="/admin/config">Config &amp; rates</a>.</p>
				{/if}
				<div class="stages">
					<div class="stage head" aria-hidden="true"><span>From level</span><span></span><span>Experience</span><span></span></div>
					{#each stages as stage, index (index)}
						<div class="stage">
							<input name="from" aria-label="Stage {index + 1}: from level" inputmode="numeric" bind:value={stage.from} readonly={index === 0} />
							<span class="muted">{until(index)}</span>
							<span class="with-unit"><input name="rate" aria-label="Stage {index + 1}: experience" inputmode="numeric" bind:value={stage.rate} /><span class="muted">times</span></span>
							{#if stages.length > 1}<RemoveButton what="the stage from level {stage.from}" onremove={() => remove(index)} />{/if}
						</div>
					{/each}
				</div>
				<button type="button" class="btn small-btn" onclick={add}>Add stage</button>
			</div>
		</section>
		<SaveBar dirty={stagesDirty} />
	</form>

	{#key JSON.stringify(data.vocations)}
	<form method="POST" action="?/vocations" class="stacked" use:trackDirty={(now) => (vocationsDirty = now)} use:enhance={saveForm()}>
		{#each VOCATION_TABLES as table (table.title)}
			<section class="panel">
				<div class="panel-head"><h2>{table.title}</h2></div>
				{#if table.hint}<p class="muted hint">{table.hint}</p>{/if}
				<div class="scroll">
					<table class="values">
						<thead>
							<tr><th>Vocation</th>{#each table.columns as column (column.key)}<th>{column.label}</th>{/each}<th class="rest"></th></tr>
						</thead>
						<tbody>
							{#each data.vocations as vocation (vocation.id)}
								<tr>
									<th scope="row">{vocation.name === 'None' ? 'No vocation' : vocation.name}</th>
									{#each table.columns as column (column.key)}
										<td data-label={column.label}>
											<span class="with-unit"
												><input name="{vocation.id}.{column.key}" aria-label="{vocation.name}: {column.label}" inputmode="decimal" value={vocation.values[column.key] ?? ''} />{#if column.unit}<span class="muted">{column.unit}</span>{/if}</span
											>
										</td>
									{/each}
									<td class="rest"></td>
								</tr>
							{/each}
						</tbody>
					</table>
				</div>
			</section>
		{/each}
		<SaveBar dirty={vocationsDirty} />
	</form>
	{/key}
{/if}

<style>
	.stacked {
		display: grid;
		gap: 16px;
		grid-template-columns: minmax(0, 1fr);
	}
	.intro {
		margin: 0 0 14px;
	}
	.hint {
		margin: 0;
		padding: 12px 16px 0;
		font-size: 13px;
	}
	.stages {
		display: grid;
		gap: 8px;
		margin-bottom: 12px;
	}
	.stage {
		display: grid;
		grid-template-columns: minmax(0, 90px) 62px minmax(0, 130px) 78px;
		gap: 10px;
		align-items: center;
	}
	.head {
		font-size: 13px;
		color: var(--a-muted);
	}
	.stage input {
		width: 100%;
		min-width: 0;
	}
	.stage .with-unit input {
		flex: 1 1 0;
	}
	.stage input:read-only {
		border-color: transparent;
		color: var(--a-muted);
	}
	.with-unit {
		display: flex;
		align-items: center;
		gap: 6px;
	}
	.values th[scope='row'] {
		border-bottom-color: var(--a-line-soft);
		position: sticky;
		left: 0;
		z-index: 1;
		width: 150px;
		min-width: 130px;
		background: var(--a-panel);
		text-align: left;
		font: inherit;
		letter-spacing: normal;
		text-transform: none;
		color: var(--a-text);
	}
	.values td,
	.values th {
		padding-top: 6px;
		padding-bottom: 6px;
		vertical-align: middle;
	}
	.values input {
		width: 72px;
	}
	/* takes the space that is left, so the columns stay together */
	.rest {
		width: 99%;
		padding: 0;
	}
	@media (max-width: 700px) {
		.stage {
			grid-template-columns: minmax(0, 90px) 62px minmax(0, 130px) 32px;
		}
	}
	/* Phones: a block for each vocation, with the names over the fields */
	@media (max-width: 760px) {
		.values,
		.values tbody {
			display: block;
		}
		.values thead,
		.values .rest {
			display: none;
		}
		.values tr {
			display: grid;
			grid-template-columns: repeat(auto-fill, minmax(70px, 1fr));
			gap: 6px 12px;
			padding: 12px 16px;
			border-bottom: 1px solid var(--a-line-soft);
		}
		.values tr:last-child {
			border-bottom: 0;
		}
		.values tr > :is(td, th) {
			display: block;
			width: auto;
			min-width: 0;
			padding: 0 !important;
			border: 0;
		}
		.values th[scope='row'] {
			position: static;
			grid-column: 1 / -1;
			width: auto;
			font-weight: 600;
		}
		.values td::before {
			content: attr(data-label);
			display: block;
			overflow: hidden;
			font-size: 12px;
			text-overflow: ellipsis;
			white-space: nowrap;
			color: var(--a-muted);
		}
		.values input {
			width: 100%;
			min-width: 0;
		}
	}
</style>
