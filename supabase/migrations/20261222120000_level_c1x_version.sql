-- the c1x version a level was last saved on, from its newest upload's
-- c1x_version.json; null for one last uploaded before this column was added.
-- 15 characters: the launcher keeps a version in RELEASE_VERSION_MAX (16) bytes, its end included

alter table public.levels add column c1x_version text
  check (c1x_version ~ '^([0-9]+\.[0-9]+|dev)$' and char_length(c1x_version) <= 15);

-- a player may change only these columns of their own levels; version counts uploads
revoke update on public.levels from authenticated;
grant update (name, version, c1x_version) on public.levels to authenticated;

create or replace view public.online_levels with (security_invoker = true) as
  select levels.id, levels.owner, levels.folder, levels.name, levels.version,
    levels.downloads, profiles.name as author, levels.updated_at, levels.c1x_version
  from public.levels
  join public.profiles on profiles.id = levels.owner
  where not levels.hidden and levels.version > 0;
