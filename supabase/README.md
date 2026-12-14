# The level server

Custom levels are shared through Crash 1 N-Hanced's own [Supabase](https://supabase.com) project. The tools call its HTTP API directly (`tools/level_editor/scripts/supabase.ts`):

- **Auth** signs players in with an emailed code.
- **The database** has a row for each level, each player's creator name, and each announcement the launcher shows.
- **Storage** holds each version of a level as a zip. The launcher only unzips one that holds just the level's own folder, and keeps only a level's kinds of files from it (`tools/level_editor/launcher/levelUnzip.ts`).

`migrations/` sets all of this up, and `templates/` holds the sign-in email.

## Setting up a project

1. Make a Supabase project.
2. Put its URL and publishable key in `SUPABASE` in `tools/level_editor/scripts/supabase.ts`. The key only reads what's public and signs players in, so it ships with the game.
3. In the SQL Editor, run each file in `migrations/`, oldest first.
4. In Authentication, then Sign In / Providers:
   - turn off every provider but **Email**;
   - under Email, set **Email OTP Length** to 6.
5. In Authentication, then Emails, then SMTP Settings, add a custom SMTP sender. The built-in one only emails the project's own team.
6. In Authentication, then Emails, then Templates, paste [templates/sign_in_code.html](templates/sign_in_code.html) into both of these, in **Source**, each with the subject `Your Crash 1 N-Hanced sign-in code`:
   - **Confirm signup**: an email's first sign-in;
   - **Magic Link**: every sign-in after that.

   Styles are written on each tag, as most mail apps ignore `<style>` blocks.

## Posting an announcement

In the Table Editor, open **announcements** and insert a row with its `message`, up to 250 characters. Every launcher shows the newest 5 when it opens, until the player dismisses them. Line breaks in a message show as spaces.

To take one down, set its `hidden` to true.

## Taking a level down

In the Table Editor, open **levels**, find the level's row and set `hidden` to true. The launcher stops listing it.

To rename a player who picked an unsuitable creator name, edit their row's `name` in **profiles**.
