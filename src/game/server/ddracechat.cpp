/* (c) Shereef Marzouk. See "licence DDRace.txt" and the readme.txt in the root of the distribution for more information. */
#include "gamecontext.h"
#include <engine/engine.h>
#include <engine/shared/config.h>
#include <engine/shared/protocol.h>
#include <game/server/teams.h>
#include <game/server/gamemodes/DDRace.h>
#include <game/version.h>
#include <game/server/entities/character.h>
#include <stdio.h>
#include "score.h"
#include <engine/server/server.h>

bool CheckClientID(int ClientID);

void CGameContext::ConRules(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	const std::vector<const char *> vRules = {
		"=== Правила сервера ===",
		"1. Запрещены читы, макросы и стороннее ПО.",
		"2. Запрещён багоюз (использование недоработок карты и мода).",
		"3. Запрещено покупать/продавать/передавать/обменивать аккаунт.",
		"4. Запрещена реклама сторонних проектов.",
		"5. Запрещены оскорбления проекта. Конструктивная критика и предложения приветствуются.",
		"6. Незнание правил не защищает от блокировки.",
		"7. В любых спорных ситуациях финальное решение остается за администрацией.",
	};
	for (const char *pRule : vRules)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pRule);
	}
}

void CGameContext::ConPremium(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	pSelf->SendChatTarget(pResult->m_ClientID, "★ ~~~ Premium ~~~ ★");
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("+1 XP and money per sec on farm platforms"));
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("+1 extra XP when holding the flag"));
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("/rainbow - Toggles rainbow effect"));
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("/weapons - Gives shotgun, grenade and laser"));
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Spooky Ghost - Hold TAB and shoot pistol twice"));
}

void CGameContext::ConUltra(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	pSelf->SendChatTarget(pResult->m_ClientID, "~~~ Ultra ~~~");
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Ultra status is currently in development."));
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("New functionality and pricing will be announced soon!"));
}

void CGameContext::ConPremiumWeapons(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pPlayer->IsMinigame() || pSelf->Arenas()->GetClientFight(pResult->m_ClientID, false) >= 0)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can't use this command in a minigame or duel"));
		return;
	}

	CAccounts::AccountInfo *pAccount = &pSelf->m_Accounts.Get(pPlayer->GetAccID());
	if (!pAccount->m_VIP)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You need Premium subscription to use this command"));
		return;
	}

	CCharacter *pChr = pPlayer->GetCharacter();
	if (!pChr)
		return;

	int Amount = pPlayer->m_Gamemode == GAMEMODE_VANILLA ? 10 : -1;
	pChr->GiveWeapon(WEAPON_SHOTGUN, false, Amount);
	pChr->GiveWeapon(WEAPON_GRENADE, false, Amount);
	pChr->GiveWeapon(WEAPON_LASER, false, Amount);
}

void CGameContext::ConReport(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	int ReporterAccID = pPlayer->GetAccID();
	CAccounts::AccountInfo *pReporterAccount = &pSelf->m_Accounts.Get(ReporterAccID);
	if (ReporterAccID < ACC_START || pReporterAccount->m_Level < 10)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You must be logged in and at least level 10 to use this command"));
		return;
	}

	int TargetID = pSelf->GetCIDByName(pResult->GetString(0));
	if (TargetID < 0 || !pSelf->m_apPlayers[TargetID])
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Player not found"));
		return;
	}

	if (TargetID == pResult->m_ClientID)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You cannot report yourself"));
		return;
	}

	CPlayer *pTarget = pSelf->m_apPlayers[TargetID];
	int TargetAccID = pTarget->GetAccID();
	const char *pTargetClientName = pSelf->Server()->ClientName(TargetID);
	char aTargetAcc[32] = "";
	if (TargetAccID >= ACC_START)
		str_copy(aTargetAcc, pSelf->m_Accounts.Get(TargetAccID).m_Username, sizeof(aTargetAcc));
	const char *pReporterName = pReporterAccount->m_Username;

	time_t Now;
	time(&Now);

	pSelf->LoadReports();

	int ReportsLastMinute = 0;
	for (const auto &Report : pSelf->m_Reports)
	{
		if (str_comp(Report.m_aReporter, pReporterName) != 0)
			continue;

		int64 Elapsed = (int64)Now - (int64)Report.m_Time;
		if (Elapsed < 60)
			ReportsLastMinute++;

		bool SameTarget = aTargetAcc[0] != '\0'
			? (Report.m_aTargetAcc[0] != '\0' && str_comp_nocase(Report.m_aTargetAcc, aTargetAcc) == 0)
			: (Report.m_aTargetAcc[0] == '\0' && str_comp_nocase(Report.m_aTargetName, pTargetClientName) == 0);
		const int64 CooldownSec = 180 * 60;
		if (SameTarget && Elapsed < CooldownSec)
		{
			int RemainingMinutes = (int)((CooldownSec - Elapsed + 59) / 60);
			char aBuf[256];
			str_format(aBuf, sizeof(aBuf), pPlayer->Localize("You can report this player again in %d minutes."), RemainingMinutes);
			pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
			return;
		}
	}

	if (ReportsLastMinute >= 3)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can send up to 3 reports per minute"));
		return;
	}

	SPlayerReport Report;
	mem_zero(&Report, sizeof(Report));
	str_copy(Report.m_aReporter, pReporterName, sizeof(Report.m_aReporter));
	str_copy(Report.m_aTargetAcc, aTargetAcc, sizeof(Report.m_aTargetAcc));
	str_copy(Report.m_aTargetName, pTargetClientName, sizeof(Report.m_aTargetName));
	str_copy(Report.m_aReason, pResult->GetString(1), sizeof(Report.m_aReason));
	Report.m_Time = Now;
	Report.m_Port = pSelf->Config()->m_SvPort;
	pSelf->m_Reports.push_back(Report);
	if ((int)pSelf->m_Reports.size() > CGameContext::MAX_REPORTS)
		pSelf->m_Reports.erase(pSelf->m_Reports.begin(), pSelf->m_Reports.begin() + (pSelf->m_Reports.size() - CGameContext::MAX_REPORTS));
	pSelf->SaveReports();

	char aBuf[256];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Your report against '%s' was sent to the moderators"), pTargetClientName);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConRubles(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pPlayer->GetAccID() < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You must be logged in to use rubles."));
		return;
	}

	CAccounts::AccountInfo *pAccount = &pSelf->m_Accounts.Get(pPlayer->GetAccID());
	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("You have %lld rubles"), pAccount->m_Rubles);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConSupport(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	const char *pSupportURL = pSelf->Config()->m_SvSupportURL;
	char aBuf[256];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Support: %s"), pSupportURL[0] ? pSupportURL : pPlayer->Localize("None"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConTelegram(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	const char *pTelegramURL = pSelf->Config()->m_SvTelegramURL;
	char aBuf[256];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Telegram channel: %s"), pTelegramURL[0] ? pTelegramURL : pPlayer->Localize("None"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void ToggleSpecPause(IConsole::IResult *pResult, void *pUserData, int PauseType)
{
	if(!CheckClientID(pResult->m_ClientID))
		return;

	CGameContext *pSelf = (CGameContext *) pUserData;
	IServer* pServ = pSelf->Server();
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if(!pPlayer)
		return;

	int PauseState = pPlayer->IsPaused();
	if(PauseState > 0)
	{
		char aBuf[128];
		str_format(aBuf, sizeof(aBuf), "You are force-paused for %d seconds.", (PauseState - pServ->Tick()) / pServ->TickSpeed());
		pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "spec", aBuf);
	}
	else if(pResult->NumArguments() > 0)
	{
		if(-PauseState == PauseType && pPlayer->GetSpectatorID() != pResult->m_ClientID && pServ->ClientIngame(pPlayer->GetSpectatorID()) && !str_comp(pServ->ClientName(pPlayer->GetSpectatorID()), pResult->GetString(0)))
		{
			pPlayer->Pause(CPlayer::PAUSE_NONE, false);
		}
		else
		{
			pPlayer->Pause(PauseType, false);
			pPlayer->SpectatePlayerName(pResult->GetString(0));
		}
	}
	else if(-PauseState != CPlayer::PAUSE_NONE && PauseType != CPlayer::PAUSE_NONE)
	{
		pPlayer->Pause(CPlayer::PAUSE_NONE, false);
	}
	else if(-PauseState != PauseType)
	{
		pPlayer->Pause(PauseType, false);
	}
}

void ToggleSpecPauseVoted(IConsole::IResult *pResult, void *pUserData, int PauseType)
{
	if(!CheckClientID(pResult->m_ClientID))
		return;

	CGameContext *pSelf = (CGameContext *) pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if(!pPlayer)
		return;

	int PauseState = pPlayer->IsPaused();
	if(PauseState > 0)
	{
		IServer* pServ = pSelf->Server();
		char aBuf[128];
		str_format(aBuf, sizeof(aBuf), "You are force-paused for %d seconds.", (PauseState - pServ->Tick()) / pServ->TickSpeed());
		pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "spec", aBuf);
		return;
	}

	bool IsPlayerBeingVoted = pSelf->m_VoteCloseTime &&
		(pSelf->m_VoteKick || pSelf->m_VoteSpec) &&
		pResult->m_ClientID != pSelf->m_VoteClientID;
	if((!IsPlayerBeingVoted && -PauseState == PauseType) ||
		(IsPlayerBeingVoted && PauseState && pPlayer->GetSpectatorID() == pSelf->m_VoteClientID))
	{
		pPlayer->Pause(CPlayer::PAUSE_NONE, false);
	}
	else
	{
		pPlayer->Pause(PauseType, false);
		if(IsPlayerBeingVoted)
			pPlayer->SetSpectatorID(SPEC_PLAYER, pSelf->m_VoteClientID);
	}
}

void CGameContext::ConToggleSpec(IConsole::IResult *pResult, void *pUserData)
{
	ToggleSpecPause(pResult, pUserData, ((CGameContext*)pUserData)->Config()->m_SvPauseable ? CPlayer::PAUSE_SPEC : CPlayer::PAUSE_PAUSED);
}

void CGameContext::ConTogglePause(IConsole::IResult *pResult, void *pUserData)
{
	ToggleSpecPause(pResult, pUserData, CPlayer::PAUSE_PAUSED);
}

void CGameContext::ConTop5(IConsole::IResult *pResult, void *pUserData)
{
	// Kept registered for the command list, but disabled to match the target server.
	(void)pResult;
	(void)pUserData;
}

void CGameContext::ConTimeout(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *) pUserData;
	if (!CheckClientID(pResult->m_ClientID))
		return;

	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pSelf->m_Accounts.AllowTimeoutAttempt(pResult->m_ClientID))
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Too many timeout code attempts. Please wait."));
		return;
	}

	const char* pTimeout = pResult->NumArguments() > 0 ? pResult->GetString(0) : pPlayer->m_TimeoutCode;
	if (str_length(pTimeout) < 8)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Timeout code has to be at least 8 characters long, make sure to use a safe code."));
		return;
	}

	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if (i == pResult->m_ClientID) continue;
		if (!pSelf->m_apPlayers[i]) continue;
		if (str_comp(pSelf->m_apPlayers[i]->m_TimeoutCode, pTimeout)) continue;

		if (pSelf->Server()->SetTimedOut(i, pResult->m_ClientID))
		{
			if (pSelf->m_apPlayers[i]->GetCharacter())
				pSelf->SendTuningParams(i, pSelf->m_apPlayers[i]->GetCharacter()->m_TuneZone);
			return;
		}
	}

	pSelf->Server()->SetTimeoutProtected(pResult->m_ClientID);
	str_copy(pPlayer->m_TimeoutCode, pTimeout, sizeof(pPlayer->m_TimeoutCode));
	pSelf->m_SavedTees.CheckLoadPlayer(pResult->m_ClientID);

	if (pSelf->Config()->m_SvAccounts)
	{
		if (pPlayer->GetAccID() >= ACC_START)
		{
			// player is logged in (loaded save or manually), refresh the stored code as used now
			CAccounts::AccountInfo &Acc = pSelf->m_Accounts.Get(pPlayer->GetAccID());
			str_copy(Acc.m_aTimeoutCode, pPlayer->m_TimeoutCode, sizeof(Acc.m_aTimeoutCode));
			time_t Now;
			time(&Now);
			Acc.m_aTimeoutCodeDate = Now;
		}
		else
		{
			char aUsername[32] = "";
			if (pSelf->m_Accounts.FindUsernameByTimeoutCode(pPlayer->m_TimeoutCode, aUsername, sizeof(aUsername)))
				pSelf->m_Accounts.Login(pResult->m_ClientID, aUsername, "", false, true);
		}
	}

	pPlayer->OnTimeoutCodeSet();
}

void CGameContext::ConRank(IConsole::IResult *pResult, void *pUserData)
{
	// Kept registered for the command list, but disabled to match the target server.
	(void)pResult;
	(void)pUserData;
}

void CGameContext::ConJoinTeam(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *) pUserData;
	CGameControllerDDRace*pController = (CGameControllerDDRace*)pSelf->m_pController;
	if (!CheckClientID(pResult->m_ClientID))
		return;

	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pSelf->m_VoteCloseTime && pSelf->m_VoteCreator == pResult->m_ClientID && (pSelf->m_VoteKick || pSelf->m_VoteSpec))
	{
		pSelf->Console()->Print(
				IConsole::OUTPUT_LEVEL_RESPONSE,
				"join",
				pPlayer->Localize("You are running a vote please try again after the vote is done!"));
		return;
	}
	else if (pSelf->Config()->m_SvTeam == 2 && pResult->GetInteger(0) == 0 && pPlayer->GetCharacter() && pPlayer->GetCharacter()->m_LastStartWarning < pSelf->Server()->Tick() - 3 * pSelf->Server()->TickSpeed())
	{
		pSelf->Console()->Print(
				IConsole::OUTPUT_LEVEL_RESPONSE,
				"join",
				pPlayer->Localize("You must join a team and play with somebody or else you can't play"));
		pPlayer->GetCharacter()->m_LastStartWarning = pSelf->Server()->Tick();
	}

	if (pResult->NumArguments() > 0)
	{
		if (pPlayer->GetCharacter() == 0)
		{
			pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join",
					pPlayer->Localize("You can't change teams while you are dead/a spectator."));
		}
		else
		{
			int Team = pResult->GetInteger(0);

			if (pPlayer->m_Last_Team
					+ pSelf->Server()->TickSpeed()
					* pSelf->Config()->m_SvTeamChangeDelay
					> pSelf->Server()->Tick())
			{
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join",
						pPlayer->Localize("You can't change teams that fast!"));
			}
			else if (pPlayer->IsMinigame() && pResult->NumArguments() > 0)
			{
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join",
					pPlayer->Localize("You can't join teams in this minigame"));
			}
			else if(Team > 0 && Team < MAX_CLIENTS && pController->m_Teams.TeamLocked(Team) && !pController->m_Teams.IsInvited(Team, pResult->m_ClientID))
			{
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join",
					pSelf->Config()->m_SvInvite ?
						pPlayer->Localize("This team is locked using /lock. Only members of the team can unlock it using /lock."):
						pPlayer->Localize("This team is locked using /lock. Only members of the team can invite you or unlock it using /lock."));
			}
			else if(Team > 0 && Team < MAX_CLIENTS && pController->m_Teams.Count(Team) >= pSelf->Config()->m_SvTeamMaxSize)
			{
				char aBuf[512];
				str_format(aBuf, sizeof(aBuf), pPlayer->Localize("This team already has the maximum allowed size of %d players"), pSelf->Config()->m_SvTeamMaxSize);
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join", aBuf);
			}
			else if (pSelf->Config()->m_SvTeam == 0 || pSelf->Config()->m_SvTeam == 3 || pSelf->Config()->m_SvTeam == 4)
			{
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join", pPlayer->Localize("Teams are disabled"));
			}
			else if(pController->m_Teams.SetCharacterTeam(pPlayer->GetCID(), Team))
			{
				pSelf->SendChatFormat(-1, CHAT_ALL, -1, CHATFLAG_ALL, Localizable("%s joined team %d"), pSelf->Server()->ClientName(pPlayer->GetCID()), Team);
				pPlayer->m_Last_Team = pSelf->Server()->Tick();

				if(pController->m_Teams.IsPractice(Team))
					pSelf->SendChatTarget(pPlayer->GetCID(), "Practice mode enabled for your team, happy practicing!");
			}
			else
			{
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join",
						pPlayer->Localize("You cannot join this team at this time"));
			}
		}
	}
	else
	{
		char aBuf[512];
		if (!pPlayer->IsPlaying())
		{
			pSelf->Console()->Print(
					IConsole::OUTPUT_LEVEL_RESPONSE,
					"join",
					pPlayer->Localize("You can't check your team while you are dead/a spectator."));
		}
		else
		{
			str_format(
					aBuf,
					sizeof(aBuf),
					pPlayer->Localize("You are in team %d"),
					((CGameControllerDDRace*) pSelf->m_pController)->m_Teams.m_Core.Team(
							pResult->m_ClientID));
			pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "join",
					aBuf);
		}
	}
}

void CGameContext::ConEyeEmote(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *) pUserData;
	if (pSelf->Config()->m_SvEmotionalTees == -1)
	{
		pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE, "emote",
				"Emotes are disabled.");
		return;
	}

	if (!CheckClientID(pResult->m_ClientID))
		return;

	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pPlayer->GetCharacter() && pPlayer->GetCharacter()->m_IsZombie)
		return;

	if (pResult->NumArguments() == 0)
	{
		pSelf->Console()->Print(
				IConsole::OUTPUT_LEVEL_RESPONSE,
				"emote",
				"Emote commands are: /emote surprise /emote blink /emote close /emote angry /emote happy /emote pain");
		pSelf->Console()->Print(
				IConsole::OUTPUT_LEVEL_RESPONSE,
				"emote",
				"Example: /emote surprise 10 for 10 seconds or /emote surprise (default 1 second)");
	}
	else
	{
			if(pPlayer->m_LastEyeEmote + pSelf->Config()->m_SvEyeEmoteChangeDelay * pSelf->Server()->TickSpeed() >= pSelf->Server()->Tick())
				return;

			if (!str_comp(pResult->GetString(0), "angry"))
				pPlayer->m_DefEmote = EMOTE_ANGRY;
			else if (!str_comp(pResult->GetString(0), "blink"))
				pPlayer->m_DefEmote = EMOTE_BLINK;
			else if (!str_comp(pResult->GetString(0), "close"))
				pPlayer->m_DefEmote = EMOTE_BLINK;
			else if (!str_comp(pResult->GetString(0), "happy"))
				pPlayer->m_DefEmote = EMOTE_HAPPY;
			else if (!str_comp(pResult->GetString(0), "pain"))
				pPlayer->m_DefEmote = EMOTE_PAIN;
			else if (!str_comp(pResult->GetString(0), "surprise"))
				pPlayer->m_DefEmote = EMOTE_SURPRISE;
			else if (!str_comp(pResult->GetString(0), "normal"))
				pPlayer->m_DefEmote = EMOTE_NORMAL;
			else
				pSelf->Console()->Print(IConsole::OUTPUT_LEVEL_RESPONSE,
						"emote", "Unknown emote... Say /emote");

			int Duration = 1;
			if (pResult->NumArguments() > 1)
				Duration = pResult->GetInteger(1);

			pPlayer->m_DefEmoteReset = pSelf->Server()->Tick()
							+ Duration * pSelf->Server()->TickSpeed();
			pPlayer->m_LastEyeEmote = pSelf->Server()->Tick();
	}
}

void CGameContext::ConNinjaJetpack(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *) pUserData;
	if (!CheckClientID(pResult->m_ClientID))
		return;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (pPlayer) pPlayer->SetNinjaJetpack(pResult->NumArguments() ? pResult->GetInteger(0) : !pPlayer->m_NinjaJetpack);
}

bool CheckClientID(int ClientID)
{
	if (ClientID < 0 || ClientID >= MAX_CLIENTS)
		return false;
	return true;
}

void CGameContext::ConProtectedKill(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *) pUserData;
	if (!CheckClientID(pResult->m_ClientID))
		return;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;
	CCharacter* pChr = pPlayer->GetCharacter();
	if (!pChr)
		return;

	int CurrTime = (pSelf->Server()->Tick() - pChr->m_StartTime) / pSelf->Server()->TickSpeed();
	if(pSelf->Config()->m_SvKillProtection != 0 && CurrTime >= (60 * pSelf->Config()->m_SvKillProtection) && pChr->m_DDRaceState == DDRACE_STARTED)
	{
			pPlayer->KillCharacter(WEAPON_SELF);
	}
}

// S-DDRaceX

void CGameContext::ConScore(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;
	char aFormat[32];
	str_copy(aFormat, pResult->GetString(0), sizeof(aFormat));

	for (int i = 0; i < NUM_SCORE_MODES; i++)
	{
		if (i == SCORE_BONUS && !pSelf->Config()->m_SvAllowBonusScoreMode)
			continue;
		if (!str_comp_nocase(aFormat, pSelf->GetScoreModeCommand(i)))
		{
			pPlayer->ChangeScoreMode(i);
			return;
		}
	}

	char aBuf[64];
	str_format(aBuf, sizeof(aBuf), "~~~ %s ~~~", pPlayer->Localize("Score Format"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Use '/score <format>' to change the displayed score."));
	str_format(aBuf, sizeof(aBuf), "time, level, points%s", pSelf->Config()->m_SvAllowBonusScoreMode ? ", bonus" : "");
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConAccount(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pPlayer->GetAccID() < ACC_START)
	{
		char aBuf[64];
		str_format(aBuf, sizeof(aBuf), "~~~ %s ~~~", pPlayer->Localize("Accounts"));
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are used to save your stats."));
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can farm money and buy things in the shop, kill tees and get points."));
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("These stats will be saved inside of your account."));
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can create an account using '/register'."));
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Once you are logged in, you can use this command again to see information about your account."));
		return;
	}

	char aBuf[128];
	time_t tmp;
	CAccounts::AccountInfo *pAccount = &pSelf->m_Accounts.Get(pPlayer->GetAccID());

	str_format(aBuf, sizeof(aBuf), "--- %s ---", pPlayer->Localize("Account Info"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s: %s", pPlayer->Localize("Account Name"), pAccount->m_Username);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);

	if (pAccount->m_RegisterDate != 0)
	{
		tmp = pAccount->m_RegisterDate;
		str_format(aBuf, sizeof(aBuf), "%s: %s", pPlayer->Localize("Registered"), pSelf->GetDate(tmp, false));
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}
	else
	{
		str_format(aBuf, sizeof(aBuf), "%s: before April 9th 2021", pPlayer->Localize("Registered"));
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}

	str_format(aBuf, sizeof(aBuf), "%s: %lld", pPlayer->Localize("Rubles"), pAccount->m_Rubles);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);

	if (pAccount->m_VIP)
	{
		tmp = pAccount->m_ExpireDateVIP;
		str_format(aBuf, sizeof(aBuf), "%s: %s %s %s", pPlayer->Localize("Subscription"), pAccount->m_VIP == VIP_PLUS ? "Ultra" : "Premium", pPlayer->Localize("until", "/account"), pSelf->GetDate(tmp));
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}
	else
	{
		str_format(aBuf, sizeof(aBuf), "%s: %s", pPlayer->Localize("Subscription"), pPlayer->Localize("None"));
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}

	str_format(aBuf, sizeof(aBuf), "%s: %s", pPlayer->Localize("Contact"), pAccount->m_aContact[0] ? pAccount->m_aContact : pPlayer->Localize("not specified"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

static void FormatNumberWithSpaces(int64 Value, char *pOut, int OutSize)
{
	char aRaw[32];
	str_format(aRaw, sizeof(aRaw), "%lld", (long long)Value);
	int Len = str_length(aRaw);
	int OutPos = 0;
	for (int i = 0; i < Len && OutPos < OutSize - 1; i++)
	{
		if (i > 0 && (Len - i) % 3 == 0 && OutPos < OutSize - 1)
			pOut[OutPos++] = ' ';
		pOut[OutPos++] = aRaw[i];
	}
	pOut[OutPos] = '\0';
}

void CGameContext::ConStats(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	int AskerID = pResult->m_ClientID;
	CPlayer *pAsker = pSelf->m_apPlayers[AskerID];
	if (!pAsker)
		return;

	if (pResult->NumArguments() && !str_comp_nocase(pResult->GetString(0), "chuits"))
	{
		char aTotal[64], aCoins[64], aHits[64], aFines[64];
		FormatNumberWithSpaces(pSelf->m_ShopStats.m_TotalPurchases, aTotal, sizeof(aTotal));
		FormatNumberWithSpaces(pSelf->m_ShopStats.m_CoinsSpent, aCoins, sizeof(aCoins));
		FormatNumberWithSpaces(pSelf->m_ShopStats.m_MerchantHits, aHits, sizeof(aHits));
		FormatNumberWithSpaces(pSelf->m_ShopStats.m_FineCoins, aFines, sizeof(aFines));

		char aBuf[256];
		pSelf->SendChatTarget(AskerID, pAsker->Localize("--- Shop statistics ---"));
		str_format(aBuf, sizeof(aBuf), pAsker->Localize("Total purchases: %s"), aTotal);
		pSelf->SendChatTarget(AskerID, aBuf);
		str_format(aBuf, sizeof(aBuf), pAsker->Localize("Coins spent on purchases: %s"), aCoins);
		pSelf->SendChatTarget(AskerID, aBuf);
		str_format(aBuf, sizeof(aBuf), pAsker->Localize("Hits on the merchant: %s"), aHits);
		pSelf->SendChatTarget(AskerID, aBuf);
		str_format(aBuf, sizeof(aBuf), pAsker->Localize("Coins collected in fines: %s"), aFines);
		pSelf->SendChatTarget(AskerID, aBuf);
		return;
	}
	int ID = pResult->NumArguments() ? pSelf->GetCIDByName(pResult->GetString(0)) : pResult->m_ClientID;
	CPlayer *pPlayer = ID >= 0 ? pSelf->m_apPlayers[ID] : 0;
	if (!pPlayer)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pAsker->Localize("Player not found"));
		return;
	}

	char aBuf[128];
	if (pPlayer->GetAccID() < ACC_START)
	{
		str_format(aBuf, sizeof(aBuf), pAsker->Localize("%s' is not logged in"), pSelf->Server()->ClientName(ID));
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
		return;
	}
	CAccounts::AccountInfo *pAccount = &pSelf->m_Accounts.Get(pPlayer->GetAccID());

	str_format(aBuf, sizeof(aBuf), "--- %s's %s ---", pSelf->Server()->ClientName(ID), pAsker->Localize("Stats"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s [%d]", pAsker->Localize("Level"), pAccount->m_Level);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "XP [%lld/%lld]", pAccount->m_XP, pSelf->m_Accounts.GetNeededXP(pAccount->m_Level));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s [%lld]", pAsker->Localize("Money"), pPlayer->GetUsableMoney());
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	pSelf->SendChatTarget(pResult->m_ClientID, "--- Block ---");
	str_format(aBuf, sizeof(aBuf), "%s: %d", pAsker->Localize("Points"), pAccount->m_BlockPoints);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s: %d", pAsker->Localize("Kills"), pAccount->m_Kills);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s: %d", pAsker->Localize("Deaths"), pAccount->m_Deaths);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConRegister(IConsole::IResult * pResult, void * pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pSelf->Config()->m_SvAccounts)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are not supported on this server"));
		return;
	}

	char aUsername[32];
	const char *pPassword = pResult->GetString(1);
	const char *pPassword2 = pResult->GetString(2);
	str_copy(aUsername, pResult->GetString(0), sizeof(aUsername));

	if (str_length(aUsername) > MAX_USERNAME_LENGTH || str_length(aUsername) < MIN_USERNAME_LENGTH)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("The login is too long or too short"));
		return;
	}

	if (str_check_special_chars(aUsername) == 0)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Your login can only consist of letters and numbers"));
		return;
	}

	if (str_comp_nocase(pPassword, pPassword2) != 0)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("The passwords need to be identical"));
		return;
	}

	if (str_length(pPassword) > MAX_PASSWORD_LENGTH || str_length(pPassword) < 4)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("The password is too long or too short"));
		return;
	}

	int ID = pSelf->m_Accounts.AddAccount();
	pSelf->m_Accounts.ReadAccountStats(ID, aUsername);

	if (!str_comp_nocase(pSelf->m_Accounts.Get(ID).m_Username, aUsername))
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Login already exists"));
		pSelf->m_Accounts.FreeAccount(ID);
		return;
	}

	// we reset the account again and read it again to get the correct values
	pSelf->m_Accounts.FreeAccount(ID);

	// process register spam protection before really adding the account
	if (pSelf->m_Accounts.ProcessAccountSystemBan(pResult->m_ClientID, CAccounts::ACC_SYS_REGISTER))
		return;

	ID = pSelf->m_Accounts.AddAccount();

	pSelf->m_Accounts.SetPassword(ID, pPassword);
	str_copy(pSelf->m_Accounts.Get(ID).m_Username, aUsername, sizeof(pSelf->m_Accounts.Get(ID).m_Username));
	str_copy(pSelf->m_Accounts.Get(ID).m_aLastPlayerName, pSelf->Server()->ClientName(pResult->m_ClientID), sizeof(pSelf->m_Accounts.Get(ID).m_aLastPlayerName));
	time_t Now;
	time(&Now);
	pSelf->m_Accounts.Get(ID).m_RegisterDate = Now;
	pSelf->m_Accounts.Logout(ID);

	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Successfully registered! Login using '/login <login> <password>'"));
	dbg_msg("acc", "account created, file '%s/%s.acc'", pSelf->Config()->m_SvAccFilePath, aUsername);
}

void CGameContext::ConLogin(IConsole::IResult * pResult, void * pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pSelf->Config()->m_SvAccounts)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are not supported on this server"));
		return;
	}

	if (pSelf->m_Accounts.Login(pResult->m_ClientID, pResult->GetString(0), pResult->GetString(1)))
		pSelf->m_SavedTees.CheckLoadPlayer(pResult->m_ClientID, pSelf->Config()->m_SvSaveTeeForceAccMatch);
}

void CGameContext::ConLogout(IConsole::IResult * pResult, void * pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	int ID = pPlayer->GetAccID();
	if (!pSelf->Config()->m_SvAccounts && ID < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are not supported on this server"));
		return;
	}

	if (ID < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You are not logged in"));
		return;
	}

	if (pPlayer->IsMinigame())
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can't logout in a minigame"));
		return;
	}

	CCharacter *pChr = pPlayer->GetCharacter();
	if (pChr && pSelf->Config()->m_SvKillLogout && pSelf->Server()->Tick() - pChr->m_SpawnTick > pSelf->Server()->TickSpeed() * pSelf->Config()->m_SvKillLogout)
		return;

	pSelf->m_Accounts.Logout(ID);
}

void CGameContext::ConChangePassword(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pSelf->Config()->m_SvAccounts)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are not supported on this server"));
		return;
	}

	int ID = pPlayer->GetAccID();
	if (ID < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You are not logged in"));
		return;
	}

	if (pSelf->m_Accounts.CheckPassword(ID, pResult->GetString(0)))
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Wrong password"));
		return;
	}

	if (str_comp(pResult->GetString(1), pResult->GetString(2)))
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("The passwords need to be identical"));
		return;
	}

	if (str_length(pResult->GetString(1)) > MAX_PASSWORD_LENGTH || str_length(pResult->GetString(1)) < 4)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("The password is too long or too short"));
		return;
	}

	pSelf->m_Accounts.SetPassword(ID, pResult->GetString(1));
	pSelf->m_Accounts.WriteAccountStats(ID);
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Successfully changed password"));
}

void CGameContext::ConContact(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pSelf->Config()->m_SvAccounts)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are not supported on this server"));
		return;
	}

	if (pPlayer->GetAccID() < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You must be logged in to use money."));
		return;
	}

	const char *pContact = pResult->GetString(0);
	if (!pContact || !pContact[0])
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You need to enter a way to contact you, for example: Discord, E-Mail, Telegram, etc."));
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("To see your current contact information, use '/account'"));
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Example: '/contact Tg: MyTelegramTag'"));
		return;
	}

	if (pSelf->m_Accounts.Get(pPlayer->GetAccID()).m_aContact[0] == '\0')
		pPlayer->GiveXP(500, "for setting initial contact info");

	str_copy(pSelf->m_Accounts.Get(pPlayer->GetAccID()).m_aContact, pContact, sizeof(pSelf->m_Accounts.Get(pPlayer->GetAccID()).m_aContact));
	pSelf->m_Accounts.WriteAccountStats(pPlayer->GetAccID());
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Successfully updated contact information, check '/account'"));
}

void CGameContext::ConPin(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Security pins are disabled on this server"));
}

void CGameContext::ConPayMoney(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pResult->NumArguments() < 2)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Usage: /pay <name> <amount>"));
		return;
	}

	if (!pSelf->Config()->m_SvAccounts)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Accounts are not supported on this server"));
		return;
	}
	if (pPlayer->GetAccID() < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You must be logged in to use money."));
		return;
	}
	if (pPlayer->m_LastMoneyPay > pSelf->Server()->Tick() - pSelf->Server()->TickSpeed() * 3)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can't pay money that frequently"));
		return;
	}

	int ID = pSelf->GetCIDByName(pResult->GetString(0));
	CPlayer* pTo = ID >= 0 ? pSelf->m_apPlayers[ID] : 0;
	if (!pTo)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("That player doesn't exist"));
		return;
	}
	if (pTo->GetCID() == pResult->m_ClientID)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can't pay money to yourself"));
		return;
	}

	int64 Money = pResult->GetInteger(1);
	if (Money < 50 || Money > 50000)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can pay from 50 to 50000 money at a time"));
		return;
	}
	if (pTo->GetAccID() < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("That player is not logged in"));
		return;
	}
	if (pSelf->m_Accounts.Get(pPlayer->GetAccID()).m_Money < Money)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You don't have enough money"));
		return;
	}

	pPlayer->m_LastMoneyPay = pSelf->Server()->Tick();

	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "paid to '%s'", pSelf->Server()->ClientName(pTo->GetCID()));
	pPlayer->BankTransaction(-Money, aBuf);

	str_format(aBuf, sizeof(aBuf), "received from '%s'", pSelf->Server()->ClientName(pResult->m_ClientID));
	pTo->BankTransaction(Money, aBuf);

	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("You paid %lld money to '%s'"), Money, pSelf->Server()->ClientName(pTo->GetCID()));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);

	str_format(aBuf, sizeof(aBuf), pTo->Localize("You got %lld money from '%s'"), Money, pSelf->Server()->ClientName(pResult->m_ClientID));
	pSelf->SendChatTarget(pTo->GetCID(), aBuf);
}

static void FormatMoneyTransaction(const char *pStored, char *pOut, int OutSize)
{
	bool IsBank = str_startswith(pStored, "[BANK] ");
	const char *pBody = pStored;
	if (IsBank)
		pBody += 7;
	else if (str_startswith(pStored, "[WALLET] "))
		pBody += 9;
	else
	{
		str_copy(pOut, pStored, OutSize);
		return;
	}

	const char *pFromMoneyTile = str_find(pBody, "from moneytile");
	if (!pFromMoneyTile)
	{
		if (IsBank)
			str_format(pOut, OutSize, "[WALLET] %s", pBody);
		else
			str_copy(pOut, pStored, OutSize);
		return;
	}

	const char *pAmountEnd = pFromMoneyTile;
	while (pAmountEnd > pBody && pAmountEnd[-1] == ' ')
		pAmountEnd--;

	char aAmount[96];
	int AmountLength = minimum((int)(pAmountEnd - pBody), (int)sizeof(aAmount) - 1);
	mem_copy(aAmount, pBody, AmountLength);
	aAmount[AmountLength] = '\0';

	int Minutes = 1;
	const char *pDuration = str_find(pFromMoneyTile, "(");
	if (pDuration)
	{
		Minutes = str_toint(pDuration + 1) / 60;
		if (Minutes < 1)
			Minutes = 1;
	}

	str_format(pOut, OutSize, "[WALLET] %s farming (%d min)", aAmount, Minutes);
}

void CGameContext::ConMoney(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pPlayer->GetAccID() < ACC_START)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You must be logged in to use money."));
		return;
	}

	if (pResult->NumArguments() > 0)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Invalid argument"));
		return;
	}

	char aBuf[256];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("You have %lld money"), pPlayer->GetUsableMoney());
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("--- Recent transactions ---"));
	for (int i = 0; i < 5; i++)
	{
		const char *pTransaction = pSelf->m_Accounts.Get(pPlayer->GetAccID()).m_aLastMoneyTransaction[i];
		if (pTransaction[0] == '\0')
			continue;

		char aTransaction[128];
		FormatMoneyTransaction(pTransaction, aTransaction, sizeof(aTransaction));
		pSelf->SendChatTarget(pResult->m_ClientID, aTransaction);
	}
}

void CGameContext::ConAntiPing(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (pPlayer) pPlayer->SetAntiPing(pResult->NumArguments() ? pResult->GetInteger(0) : !pPlayer->AntiPing());
}

void CGameContext::ConResumeMoved(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	if (!CheckClientID(pResult->m_ClientID))
		return;

	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (pPlayer) pPlayer->SetResumeMoved(pResult->NumArguments() ? pResult->GetInteger(0) : !pPlayer->m_ResumeMoved);
}

void CGameContext::ConDesign(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pResult->NumArguments())
	{
		const char *pDesign = pResult->GetString(0);
		if (!pSelf->Server()->IsValidMapDesign(pDesign))
		{
			char aBuf[128];
			str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Design '%s' not found."), pDesign);
			pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
			return;
		}
		pSelf->Server()->ChangeMapDesign(pResult->m_ClientID, pDesign);
		return;
	}

	char aDesigns[256] = "default";
	static const char *s_apDesignOrder[] = { "winter", "dark", "black" };
	for (unsigned int Order = 0; Order < sizeof(s_apDesignOrder) / sizeof(s_apDesignOrder[0]); Order++)
	{
		for (int i = 0; i < CServer::NUM_MAP_DESIGNS; i++)
		{
			const char *pDesign = ((CServer *)pSelf->Server())->m_aMapDesign[i].m_aName;
			if (pDesign[0] == '\0' || str_comp_nocase(pDesign, s_apDesignOrder[Order]) != 0)
				continue;

			str_append(aDesigns, "/", sizeof(aDesigns));
			str_append(aDesigns, pDesign, sizeof(aDesigns));
			break;
		}
	}
	for (int i = 0; i < CServer::NUM_MAP_DESIGNS; i++)
	{
		const char *pDesign = ((CServer *)pSelf->Server())->m_aMapDesign[i].m_aName;
		if (pDesign[0] == '\0' || str_comp_nocase(pDesign, "default") == 0)
			continue;
		bool Known = false;
		for (unsigned int Order = 0; Order < sizeof(s_apDesignOrder) / sizeof(s_apDesignOrder[0]); Order++)
			if (str_comp_nocase(pDesign, s_apDesignOrder[Order]) == 0)
				Known = true;
		if (Known)
			continue;

		str_append(aDesigns, "/", sizeof(aDesigns));
		str_append(aDesigns, pDesign, sizeof(aDesigns));
	}

	char aBuf[320];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Change design: /design %s"), aDesigns);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConLanguage(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	int ClientID = pResult->m_ClientID;
	CPlayer *pPlayer = pSelf->m_apPlayers[ClientID];
	if (!pPlayer)
		return;

	if (pResult->NumArguments())
	{
		const char *pLanguage = pResult->GetString(0);
		int Language = g_Localization.GetLanguage(pLanguage);
		if (Language == -1 || !g_Localization.Languages()[Language].m_Available)
		{
			pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Invalid language"));
			return;
		}

		// Update language
		pPlayer->ChangeLanguage(Language);
		return;
	}

	char aBuf[256];
	str_format(aBuf, sizeof(aBuf), "~~~ %s ~~~", pPlayer->Localize("Server Language"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s: %s", pPlayer->Localize("Current language"), g_Localization.GetLanguageString(pPlayer->m_Language));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("English translation by the developers"));
	pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can set one of the following languages for server-side translation by using '/language <option>':"));
	pSelf->SendChatTarget(pResult->m_ClientID, g_Localization.ListAvailable());
}

void CGameContext::ConDiscord(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pSelf->Config()->m_SvDiscordURL[0])
	{
		char aBuf[128];
		str_format(aBuf, sizeof(aBuf), "%s: %s", pPlayer->Localize("Discord server"), pSelf->Config()->m_SvDiscordURL);
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}
	else
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("This server does not have a linked Discord server"));
}

void CGameContext::ConLeaveMinigame(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pSelf->Arenas()->GetClientFight(pResult->m_ClientID, false) >= 0)
		pSelf->Arenas()->OnPlayerLeave(pResult->m_ClientID);
	else
		pSelf->SetMinigame(pResult->m_ClientID, MINIGAME_NONE);
}

void CGameContext::Con1VS1(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pResult->NumArguments())
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Usage: /1vs1 <nickname> [arena_name] [scorelimit]"));
		return;
	}

	int OtherID;
	char aBuf[128] = "";
	str_copy(aBuf, pResult->GetFullString(), sizeof(aBuf));
	const char *pRest = pSelf->GetWhisper(aBuf, &OtherID);

	int64 Stake = 0;
	char aFirst[32] = "";
	if (pResult->NumArguments() > 1 && pRest && *pRest)
		sscanf(pRest, "%31s", aFirst);
	if (aFirst[0] >= '0' && aFirst[0] <= '9')
		Stake = str_toint(aFirst);

	if (pSelf->Arenas()->AcceptFight(OtherID, pResult->m_ClientID, Stake))
		return;

	char aArena[32] = "";
	int ScoreLimit = pSelf->Config()->m_SvDuelScorelimit;
	if (pResult->NumArguments() > 1 && pRest && *pRest)
		sscanf(pRest, "%31s %d", aArena, &ScoreLimit);

	int Arena = pSelf->Arenas()->PickDuelArena(aArena);
	if (Arena < 0)
	{
		char aMsg[160];
		str_format(aMsg, sizeof(aMsg), pPlayer->Localize("The specified arena was not found, use one of the available ones: %s"), pSelf->Arenas()->DuelArenaNames());
		pSelf->SendChatTarget(pResult->m_ClientID, aMsg);
		return;
	}

	pSelf->Arenas()->StartPresetFight(pResult->m_ClientID, OtherID, Arena, 0, ScoreLimit);
}

void CGameContext::Con1VS1Money(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (!pResult->NumArguments())
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Usage: /1vs1_money <nickname> <stake> [arena_name] [scorelimit]"));
		return;
	}

	int OtherID;
	char aBuf[128] = "";
	str_copy(aBuf, pResult->GetFullString(), sizeof(aBuf));
	const char *pRest = pSelf->GetWhisper(aBuf, &OtherID);

	int64 Stake = 0;
	char aArena[32] = "";
	int ScoreLimit = pSelf->Config()->m_SvDuelScorelimit;
	int Parsed = 0;
	if (pResult->NumArguments() > 1 && pRest && *pRest)
		Parsed = sscanf(pRest, "%lld %31s %d", &Stake, aArena, &ScoreLimit);

	if (Parsed < 1 || Stake <= 0)
	{
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Usage: /1vs1_money <nickname> <stake> [arena_name] [scorelimit]"));
		return;
	}

	if (pSelf->Arenas()->AcceptFight(OtherID, pResult->m_ClientID, Stake))
		return;

	int Arena = pSelf->Arenas()->PickDuelArena(aArena);
	if (Arena < 0)
	{
		char aMsg[160];
		str_format(aMsg, sizeof(aMsg), pPlayer->Localize("The specified arena was not found, use one of the available ones: %s"), pSelf->Arenas()->DuelArenaNames());
		pSelf->SendChatTarget(pResult->m_ClientID, aMsg);
		return;
	}

	pSelf->Arenas()->StartPresetFight(pResult->m_ClientID, OtherID, Arena, Stake, ScoreLimit);
}

void CGameContext::ConTaserInfo(IConsole::IResult* pResult, void* pUserData)
{
	CGameContext* pSelf = (CGameContext*)pUserData;
	CPlayer* pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	CAccounts::AccountInfo *pAccount = &pSelf->m_Accounts.Get(pPlayer->GetAccID());

	if (pResult->NumArguments() > 0)
	{
		const char *pArg = pResult->GetString(0);
		if (str_comp_nocase(pArg, "on") == 0)
		{
			if (pPlayer->GetAccID() < ACC_START)
			{
				pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You are not logged in"));
				return;
			}
			if (pAccount->m_TaserLevel <= 0)
			{
				pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You need to buy the taser in the shop first"));
				return;
			}
			if (pAccount->m_TaserBattery <= 0)
			{
				pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You don't have enough taser batteries"));
				return;
			}
			if (pPlayer->IsMinigame() || pSelf->Arenas()->GetClientFight(pResult->m_ClientID, false) >= 0)
			{
				pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("You can't use the taser in a minigame or duel"));
				return;
			}
			if (pPlayer->GetCharacter())
			{
				pPlayer->GetCharacter()->GiveWeapon(WEAPON_TASER, false, -1);
				pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Taser equipped"));
			}
			return;
		}
		if (str_comp_nocase(pArg, "off") == 0)
		{
			if (pPlayer->GetCharacter())
			{
				pPlayer->GetCharacter()->GiveWeapon(WEAPON_TASER, true);
				pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Taser unequipped"));
			}
			return;
		}
		pSelf->SendChatTarget(pResult->m_ClientID, pPlayer->Localize("Invalid argument"));
		return;
	}

	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "~~~ %s ~~~", pPlayer->Localize("Your taser stats"));
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s: %d/%d", pPlayer->Localize("Taser level"), pAccount->m_TaserLevel, NUM_TASER_LEVELS);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	if (pAccount->m_TaserLevel < NUM_TASER_LEVELS)
	{
		str_format(aBuf, sizeof(aBuf), "%s: %d", pPlayer->Localize("Price for the next level"), pSelf->m_Accounts.m_aTaserPrice[pAccount->m_TaserLevel]);
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Freeze time: %.2f seconds"), pAccount->m_TaserLevel * 0.1f);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	str_format(aBuf, sizeof(aBuf), "%s: %d/%d", pPlayer->Localize("Charges"), pAccount->m_TaserBattery, MAX_TASER_BATTERY);
	pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
}

void CGameContext::ConRainbowVIP(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CCharacter *pChr = pSelf->GetPlayerChar(pResult->m_ClientID);
	if (pChr) pChr->OnRainbowVIP();
}

void CGameContext::ConRainbowSpeedVIP(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if (!pPlayer)
		return;

	if (pResult->NumArguments())
	{
		pPlayer->SetRainbowSpeedVIP(pResult->GetInteger(0));
	}
	else
	{
		char aBuf[64];
		str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Current rainbow speed: %d"), pPlayer->m_RainbowSpeed);
		pSelf->SendChatTarget(pResult->m_ClientID, aBuf);
	}
}

void CGameContext::ConShrug(IConsole::IResult *pResult, void *pUserData)
{
	CGameContext *pSelf = (CGameContext *)pUserData;
	CPlayer *pPlayer = pSelf->m_apPlayers[pResult->m_ClientID];
	if(pPlayer) pSelf->SendChat(pResult->m_ClientID, pPlayer->m_LocalChat ? CHAT_LOCAL : CHAT_ALL, -1, "¯\\_(ツ)_/¯", pResult->m_ClientID);
}
