# The level server

Custom levels are shared through Crash 1 N-Hanced's own [Supabase](https://supabase.com) project. The tools call its HTTP API directly (`tools/level_editor/scripts/supabase.ts`):

- **Auth** signs players in with an emailed code.
- **The database** has a row for each level, each player's creator name, and each announcement the launcher shows.
- **Storage** holds each version of a level as a zip. The launcher only unzips one that holds just the level's own folder, and keeps only a level's kinds of files from it (`tools/level_editor/launcher/levelUnzip.ts`).

`migrations/` sets all of this up, and `templates/` holds the sign-in email. When a new file is added to `migrations/`, run it in the live project's SQL Editor before the tools that use it are merged: they ask for its new columns, so listing or sharing levels fails until it has run.

## Setting up a project

1. Make a Supabase project.
2. Put its URL and publishable key in `SUPABASE` in `tools/level_editor/scripts/supabase.ts`. The key only reads what's public and signs players in, so it ships with the game.
3. In the SQL Editor, run each file in `migrations/`, oldest first.
4. In Authentication, then Sign In / Providers:
   - turn off every provider but **Email**;
   - under Email, set **Email OTP Length** to 6.
5. In Authentication, then Emails, then SMTP Settings, add a custom SMTP sender, as in [Changing the sign-in email's sender](#changing-the-sign-in-emails-sender). The built-in one only emails the project's own team.
6. In Authentication, then Emails, then Templates, paste [templates/sign_in_code.html](templates/sign_in_code.html) into both of these, in **Source**, each with the subject `Your Crash 1 N-Hanced sign-in code`:
   - **Confirm signup**: an email's first sign-in;
   - **Magic Link**: every sign-in after that.

   Styles are written on each tag, as most mail apps ignore `<style>` blocks.

## Changing the sign-in email's sender

Sign-in codes are sent through a Gmail account's SMTP. To send them from a different Gmail address:

1. Signed in to the new Gmail account, open myaccount.google.com, then Security, and turn on **2-Step Verification**. Google only offers App Passwords once it's on.
2. Open myaccount.google.com/apppasswords, make one named `Supabase` and copy its 16 characters. Google only shows it once.
3. In Authentication, then Emails, then SMTP Settings, set:
   - **Sender email**: the new address;
   - **Sender name**: `Crash 1 N-Hanced`;
   - **Host**: `smtp.gmail.com`;
   - **Port**: `465`;
   - **Username**: the new address;
   - **Password**: the App Password, without its spaces.

   Then click **Save**.
4. Share a level from the level editor and sign in with your own email. The code's From line should show the new address. If no code comes, Logs, then Auth, shows the SMTP error.
5. Signed in to the old Gmail account, delete its `Supabase` App Password at myaccount.google.com/apppasswords.

Changing only **Sender email** isn't enough: Supabase still logs in as the old account, and Gmail puts the old address back in the From line.

A free Gmail account sends about 500 emails a day.

## Posting an announcement

In the Table Editor, open **announcements** and insert a row with its `message`, up to 250 characters. Every launcher shows the newest 5 when it opens, until the player dismisses them. Line breaks in a message show as spaces.

To take one down, set its `hidden` to true.

## Taking a level down

In the Table Editor, open **levels**, find the level's row and set `hidden` to true. The launcher stops listing it.

To rename a player who picked an unsuitable creator name, edit their row's `name` in **profiles**.
