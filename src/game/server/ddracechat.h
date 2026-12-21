/* (c) Shereef Marzouk. See "licence DDRace.txt" and the readme.txt in the root of the distribution for more information. */

// This file can be included several times.

#ifndef CHAT_COMMAND
#define CHAT_COMMAND(name, params, flags, callback, userdata, help, accesslevel)
#endif

CHAT_COMMAND("emote", "s[emote name] ?i[duration in seconds]", CFGFLAG_CHAT, ConEyeEmote, this, "Sets your tee's eye emote", AUTHED_NO)
CHAT_COMMAND("pause", "?r[player name]", CFGFLAG_CHAT, ConTogglePause, this, "Toggles pause", AUTHED_NO)
CHAT_COMMAND("spec", "?r[player name]", CFGFLAG_CHAT, ConToggleSpec, this, "Toggles spec (if not available behaves as /pause)", AUTHED_NO)
CHAT_COMMAND("timeout", "?s[code]", CFGFLAG_CHAT, ConTimeout, this, "Set timeout protection code s", AUTHED_NO)
CHAT_COMMAND("rank", "?r[player name]", CFGFLAG_CHAT, ConRank, this, "Shows the rank of player with name r (your rank by default)", AUTHED_NO)
CHAT_COMMAND("top5", "?i[rank to start with]", CFGFLAG_CHAT, ConTop5, this, "Shows five ranks of the ladder beginning with rank i (1 by default)", AUTHED_NO)
CHAT_COMMAND("team", "?i[id]", CFGFLAG_CHAT, ConJoinTeam, this, "Lets you join team i (shows your team if left blank)", AUTHED_NO)

CHAT_COMMAND("ninjajetpack", "?i['0'|'1']", CFGFLAG_CHAT, ConNinjaJetpack, this, "Whether to use ninja jetpack or not. Makes jetpack look more awesome", AUTHED_NO)

CHAT_COMMAND("kill", "", CFGFLAG_CHAT, ConProtectedKill, this, "Kill yourself when kill-protected during a long game (use f1, kill for regular kill)", AUTHED_NO)

// S-DDRaceX

//score
CHAT_COMMAND("score", "?s[mode]", CFGFLAG_CHAT, ConScore, this, "Changes the displayed score in scoreboard", AUTHED_NO)

//stats
CHAT_COMMAND("stats", "?r[player name]", CFGFLAG_CHAT, ConStats, this, "Shows stats of player r", AUTHED_NO)
CHAT_COMMAND("account", "", CFGFLAG_CHAT, ConAccount, this, "Shows information about your account", AUTHED_NO)

//info
CHAT_COMMAND("rules", "", CFGFLAG_CHAT, ConRules, this, "Shows the server rules", AUTHED_NO)

//account
CHAT_COMMAND("register", "s[login] s[password] s[password]", CFGFLAG_CHAT, ConRegister, this, "Register an account", AUTHED_NO)
CHAT_COMMAND("login", "s[login] s[password]", CFGFLAG_CHAT, ConLogin, this, "Log into an account", AUTHED_NO)
CHAT_COMMAND("logout", "", CFGFLAG_CHAT, ConLogout, this, "Log out of an account", AUTHED_NO)
CHAT_COMMAND("changepassword", "s[old-pw] s[new-pw] s[new-pw]", CFGFLAG_CHAT, ConChangePassword, this, "Changes account password", AUTHED_NO)
CHAT_COMMAND("contact", "?r[option]", CFGFLAG_CHAT, ConContact, this, "Sets contact information for your account", AUTHED_NO)
CHAT_COMMAND("pin", "?s[pin]", CFGFLAG_CHAT, ConPin, this, "Sets a new security pin for your account", AUTHED_NO)

CHAT_COMMAND("pay", "?s[name] ?i[amount]", CFGFLAG_CHAT, ConPayMoney, this, "Pays amount of money to player name", AUTHED_NO)
CHAT_COMMAND("money", "?s['drop'] ?i[amount]", CFGFLAG_CHAT, ConMoney, this, "Shows your current balance and last transactions, or drops i amount", AUTHED_NO)
CHAT_COMMAND("taser", "?s['on'|'off'|'drop'] ?i[amount]", CFGFLAG_CHAT, ConTaserInfo, this, "Shows your current taser stats, equips/unequips the taser, or drops amount", AUTHED_NO)


//plots

//extras

//other
CHAT_COMMAND("resumemoved", "?i['0'|'1']", CFGFLAG_CHAT, ConResumeMoved, this, "Whether to resume from pause when someone moved your tee (off by default), optional i = 0 for off else for on", AUTHED_NO)
CHAT_COMMAND("design", "?s[name]", CFGFLAG_CHAT, ConDesign, this, "Changes map design or shows a list of available designs", AUTHED_NO)
CHAT_COMMAND("language", "?s[lang-code]", CFGFLAG_CHAT, ConLanguage, this, "Changes language or shows a list of available languages for server language", AUTHED_NO)
CHAT_COMMAND("discord", "", CFGFLAG_CHAT, ConDiscord, this, "Sends Discord invite link", AUTHED_NO)
CHAT_COMMAND("shrug", "", CFGFLAG_CHAT, ConShrug, this, "¯\\_(ツ)_/¯", AUTHED_NO)
CHAT_COMMAND("antiping", "?i['0'|'1']", CFGFLAG_CHAT, ConAntiPing, this, "Whether the server will try aggressively to predict custom features such as weapons (may cause unwanted side-effects)", AUTHED_NO)

//minigames
CHAT_COMMAND("leave", "", CFGFLAG_CHAT, ConLeaveMinigame, this, "Leaves the current minigame", AUTHED_NO)
CHAT_COMMAND("1vs1", "?s[playername] ?s[arena] ?i[scorelimit]", CFGFLAG_CHAT, Con1VS1, this, "Invites a player to a duel in the selected arena", AUTHED_NO)
CHAT_COMMAND("duel", "?s[playername] ?s[arena] ?i[scorelimit]", CFGFLAG_CHAT, Con1VS1, this, "Alias for /1vs1", AUTHED_NO)
CHAT_COMMAND("1vs1_money", "s[playername] i[stake] ?s[arena] ?i[scorelimit]", CFGFLAG_CHAT, Con1VS1Money, this, "Invites a player to a duel for money", AUTHED_NO)
CHAT_COMMAND("duel_money", "s[playername] i[stake] ?s[arena] ?i[scorelimit]", CFGFLAG_CHAT, Con1VS1Money, this, "Alias for /1vs1_money", AUTHED_NO)

//account top5s

//police

//vip
CHAT_COMMAND("rainbow", "", CFGFLAG_CHAT, ConRainbowVIP, this, "Toggles rainbow for yourself", AUTHED_NO)
CHAT_COMMAND("rainbowspeed", "?i[speed]", CFGFLAG_CHAT, ConRainbowSpeedVIP, this, "Sets rainbow speed for yourself", AUTHED_NO)

//premium
CHAT_COMMAND("premium", "", CFGFLAG_CHAT, ConPremium, this, "Shows information about Premium", AUTHED_NO)
CHAT_COMMAND("ultra", "", CFGFLAG_CHAT, ConUltra, this, "Shows information about Ultra", AUTHED_NO)
CHAT_COMMAND("weapons", "", CFGFLAG_CHAT, ConPremiumWeapons, this, "Gives shotgun, grenade and laser to Premium subscribers", AUTHED_NO)
CHAT_COMMAND("report", "s[player name] r[reason]", CFGFLAG_CHAT, ConReport, this, "Reports a player to the moderators", AUTHED_NO)
CHAT_COMMAND("rubles", "", CFGFLAG_CHAT, ConRubles, this, "Shows your rubles", AUTHED_NO)
CHAT_COMMAND("support", "", CFGFLAG_CHAT, ConSupport, this, "Sends support link", AUTHED_NO)
CHAT_COMMAND("telegram", "", CFGFLAG_CHAT, ConTelegram, this, "Sends Telegram channel link", AUTHED_NO)
#undef CHAT_COMMAND
