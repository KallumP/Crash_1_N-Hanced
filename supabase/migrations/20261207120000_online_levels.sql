-- custom levels players share (see doc/custom_levels.md). a level's files are in the
-- levels bucket under its owner's id and its folder:
--   <owner>/<folder>/logo.png       its picture
--   <owner>/<folder>/<version>.zip  each version's zip of its source folder
-- a level is listed once its first version is up (version 1)

create table public.profiles (
  id uuid primary key references auth.users on delete cascade,
  name text not null unique check (char_length(name) between 2 and 32),
  created_at timestamptz not null default now()
);

alter table public.profiles enable row level security;

create policy "anyone reads profiles" on public.profiles
  for select using (true);
create policy "a user adds their own profile" on public.profiles
  for insert to authenticated with check (id = (select auth.uid()));
create policy "a user renames their own profile" on public.profiles
  for update to authenticated
  using (id = (select auth.uid())) with check (id = (select auth.uid()));

create table public.levels (
  id bigint generated always as identity primary key,
  owner uuid not null default auth.uid() references auth.users on delete cascade,
  folder text not null check (folder ~ '^[A-Za-z0-9_-]{1,64}$'),
  name text not null check (char_length(name) between 1 and 64),
  version integer not null default 0 check (version >= 0),
  downloads bigint not null default 0,
  hidden boolean not null default false, -- taken down by hand in the dashboard
  created_at timestamptz not null default now(),
  updated_at timestamptz not null default now(),
  unique (owner, folder)
);

alter table public.levels enable row level security;

-- an owner still sees a level that's hidden, so uploading it again finds it
create policy "anyone reads levels that aren't hidden" on public.levels
  for select using (not hidden or owner = (select auth.uid()));
create policy "a user adds their own levels" on public.levels
  for insert to authenticated with check (owner = (select auth.uid()));
create policy "a user changes their own levels" on public.levels
  for update to authenticated
  using (owner = (select auth.uid())) with check (owner = (select auth.uid()));

-- only these columns are a user's to set: owner comes from the sign-in, and
-- downloads and hidden aren't theirs at all
revoke insert, update on public.levels from anon, authenticated;
grant insert (folder, name) on public.levels to authenticated;
grant update (name, version, updated_at) on public.levels to authenticated;

-- the levels players can download, with their author's display name
create view public.online_levels with (security_invoker = true) as
  select levels.id, levels.owner, levels.folder, levels.name, levels.version,
    levels.downloads, profiles.name as author, levels.updated_at
  from public.levels
  join public.profiles on profiles.id = levels.owner
  where not levels.hidden and levels.version > 0;

grant select on public.online_levels to anon, authenticated;

create function public.count_download(level_id bigint) returns void
  language sql security definer set search_path = '' as $$
    update public.levels set downloads = downloads + 1
    where id = level_id and not hidden;
  $$;

revoke execute on function public.count_download(bigint) from public;
grant execute on function public.count_download(bigint) to anon, authenticated;

insert into storage.buckets (id, name, public, file_size_limit, allowed_mime_types)
values ('levels', 'levels', true, 52428800, array['application/zip', 'image/png']);

-- uploads replace a file that's there (a retried upload), which needs all three
create policy "a user reads their own level files" on storage.objects
  for select to authenticated using (
    bucket_id = 'levels' and (storage.foldername(name))[1] = (select auth.uid())::text
  );
create policy "a user uploads their own level files" on storage.objects
  for insert to authenticated with check (
    bucket_id = 'levels' and (storage.foldername(name))[1] = (select auth.uid())::text
  );
create policy "a user replaces their own level files" on storage.objects
  for update to authenticated using (
    bucket_id = 'levels' and (storage.foldername(name))[1] = (select auth.uid())::text
  );
