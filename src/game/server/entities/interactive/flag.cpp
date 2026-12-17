/* (c) Magnus Auvinen. See licence.txt in the root of the distribution for more information. */
/* If you are missing that file, acquire a complete release at teeworlds.com.                */

#include "flag.h"
#include <game/server/gamecontext.h>
#include <engine/shared/config.h>
#include <game/server/teams.h>
#include <game/server/gamemodes/DDRace.h>
#include <game/server/entities/character.h>

CFlag::CFlag(CGameWorld *pGameWorld, int Team, vec2 Pos)
: CAdvancedEntity(pGameWorld, CGameWorld::ENTTYPE_FLAG, Pos, vec2(ms_PhysSize, ms_PhysSize))
{
	m_Pos = m_PrevPos = Pos;
	m_StandPos = Pos;
	m_Team = Team;
	Reset(true);
	SetFlags(EFlags::ALLOW_VIP_PLUS, false);

	GameWorld()->InsertEntity(this);
}

void CFlag::Reset(bool Init)
{
	ReleaseHooked();

	if (!Init)
	{
		if (Config()->m_SvFlagSounds)
			GameServer()->CreateSoundGlobal(SOUND_CTF_RETURN);
		GameServer()->Console()->Print(IConsole::OUTPUT_LEVEL_DEBUG, "game", "flag_return");
		GameServer()->CreateDeath(m_Pos, GetCarrier() ? m_Carrier : GetLastCarrier() ? m_LastCarrier : -1);
	}
	m_Carrier = -1;
	m_LastCarrier = -1;
	m_AtStand = true;
	m_Pos = m_PrevPos = m_StandPos;
	m_Vel = vec2(0,0);
	m_DropTick = 0;
	m_GrabTick = 0;
	m_TeleCheckpoint = 0;
	m_SoundTick = 0;
	m_CanPlaySound = true;
	m_TeamMask = Mask128();
}

void CFlag::SetAtStand(bool AtStand)
{
	if (m_AtStand && !AtStand)
		m_DropTick = Server()->Tick();
	m_AtStand = AtStand;
}

CCharacter *CFlag::GetCarrier()
{
	return GameServer()->GetPlayerChar(m_Carrier);
}

CCharacter *CFlag::GetLastCarrier()
{
	return GameServer()->GetPlayerChar(m_LastCarrier);
}

void CFlag::PlaySound(int Sound)
{
	if (!Config()->m_SvFlagSounds)
		return;

	if (!m_SoundTick)
		m_CanPlaySound = true;

	if (m_SoundTick < 10 && m_CanPlaySound)
	{
		m_SoundTick++;

		if (Config()->m_SvFlagSounds == 1)
		{
			GameServer()->CreateSoundGlobal(Sound);
		}
		else if (Config()->m_SvFlagSounds == 2)
		{
			Mask128 TeamMask = Mask128();
			CCharacter *pChr = GetCarrier() ? GetCarrier() : GetLastCarrier() ? GetLastCarrier() : 0;
			if (pChr)
				TeamMask = pChr->TeamMask();
			GameServer()->CreateSound(m_Pos, Sound, TeamMask);
		}
	}
	else
		m_CanPlaySound = false;
}

void CFlag::UpdateSpectators(int SpectatorID)
{
	for (int i = 0; i < MAX_CLIENTS; i++)
	{
		CPlayer *pPlayer = GameServer()->m_apPlayers[i];
		if (pPlayer && ((m_Team == TEAM_RED && pPlayer->GetSpecMode() == SPEC_FLAGRED) || (m_Team == TEAM_BLUE && pPlayer->GetSpecMode() == SPEC_FLAGBLUE)))
			pPlayer->ForceSetSpectatorID(SpectatorID);
	}
}

void CFlag::ReleaseHooked()
{
	int Flag = m_Team == TEAM_RED ? HOOK_FLAG_RED : HOOK_FLAG_BLUE;
	GameWorld()->ReleaseHooked(Flag);
}

void CFlag::TickPaused()
{
	if(m_DropTick)
		m_DropTick++;
	if(m_GrabTick)
		m_GrabTick++;
}

void CFlag::TickDeferred()
{
	if (!GetCarrier())
		return;

	vec2 CarrierPos = GetCarrier()->GetPos();

	// never let the flag be dragged through the wall, this catches teleports
	if (PassiveWallCrossed(m_Pos, CarrierPos))
		Drop(0);
	else
		m_Pos = CarrierPos;
}

void CFlag::Drop(int Dir)
{
	if (m_Carrier == -1)
		return;

	PlaySound(SOUND_CTF_DROP);
	m_DropTick = Server()->Tick();
	GameServer()->SendBroadcast("", m_Carrier, false);
	m_LastCarrier = m_Carrier;
	m_Carrier = -1;
	m_Vel = vec2(5 * Dir, Dir == 0 ? 0 : -5);
	UpdateSpectators(-1);
}

void CFlag::Grab(int NewCarrier, bool PreventTeleport)
{
	// Set here already for processing immunity flag
	m_Carrier = NewCarrier;

	if (m_Team == TEAM_BLUE && Config()->m_SvImmunityFlag)
	{
		if (m_AtStand || !GetCarrier()->GetPlayer()->m_GotImmunityFlagMessage)
		{
			GameServer()->SendChatTarget(NewCarrier, GetCarrier()->GetPlayer()->Localize("Congratulations, you got the immunity flag."));
			GameServer()->SendChatTarget(NewCarrier, GetCarrier()->GetPlayer()->Localize("The blue flag defends against infection."));
			GameServer()->SendChatTarget(NewCarrier, GetCarrier()->GetPlayer()->Localize("You can drop it by pressing F3."));
			GetCarrier()->GetPlayer()->m_GotImmunityFlagMessage = true;
		}

		const int z = Config()->m_SvImmunityFlagTele;
		CGameControllerDDRace *pController = (CGameControllerDDRace*)GameServer()->m_pController;
		if (m_AtStand && z != 0 && pController->m_TeleOuts[z - 1].size() && !GetCarrier()->m_Super && !PreventTeleport)
		{
			int Num = pController->m_TeleOuts[z - 1].size();
			vec2 NewPos = pController->m_TeleOuts[z - 1][(!Num) ? Num : rand() % Num];
			GetCarrier()->ForceSetPos(NewPos);
			GetCarrier()->Core()->m_Vel = vec2(0, 0);

			if (!Config()->m_SvTeleportHoldHook)
			{
				GetCarrier()->Core()->SetHookedPlayer(-1);
				GetCarrier()->Core()->m_HookState = HOOK_RETRACTED;
				GetCarrier()->Core()->m_HookPos = GetCarrier()->GetPos();
			}
			if (Config()->m_SvTeleportLoseWeapons)
			{
				for (int i = WEAPON_SHOTGUN; i < NUM_WEAPONS; i++)
					if (i != WEAPON_NINJA)
						GetCarrier()->SetWeaponGot(i, false);
			}
		}

		if (GetCarrier()->m_IsZombie)
		{
			GetCarrier()->SetZombieHuman(false);
			GameServer()->CreateDeath(m_Pos, NewCarrier);
		}
	}

	PlaySound(m_Team == TEAM_RED ? SOUND_CTF_GRAB_EN : SOUND_CTF_GRAB_PL);
	if (m_AtStand)
		m_GrabTick = Server()->Tick();
	m_AtStand = false;
	GetCarrier()->m_FirstFreezeTick = 0;
	GameWorld()->UnsetTelekinesis(this);
	UpdateSpectators(m_Carrier);
}

void CFlag::TeleToPlot(int PlotID)
{
	GameServer()->CreateDeath(m_Pos, GetCarrier() ? m_Carrier : GetLastCarrier() ? m_LastCarrier : -1);
	Drop();
	m_Vel = vec2(0, 0);
	m_Pos = m_PrevPos = GameServer()->m_Plots.GetToTele(PlotID);
}

void CFlag::ResetPrevPos()
{
	GameServer()->CreateDeath(m_Pos, GetCarrier() ? m_Carrier : GetLastCarrier() ? m_LastCarrier : -1);
	Drop();
	m_Vel = vec2(0, 0);
	m_Pos = m_PrevPos;
}

bool CFlag::IsPassiveTile(vec2 Pos)
{
	int MapIndex = GameServer()->Collision()->GetMapIndex(Pos);
	return GameServer()->Collision()->GetTileIndex(MapIndex) == TILE_PASSIVE ||
		GameServer()->Collision()->GetFTileIndex(MapIndex) == TILE_PASSIVE;
}

bool CFlag::PassiveTileOverlap(vec2 Pos)
{
	// the flag box is 16x16, checking the corners is enough since a tile is 32x32
	const float Half = ms_PhysSize * 0.5f - 0.5f;
	return IsPassiveTile(vec2(Pos.x - Half, Pos.y - Half))
		|| IsPassiveTile(vec2(Pos.x + Half, Pos.y - Half))
		|| IsPassiveTile(vec2(Pos.x - Half, Pos.y + Half))
		|| IsPassiveTile(vec2(Pos.x + Half, Pos.y + Half));
}

bool CFlag::PassiveWallCrossed(vec2 From, vec2 To)
{
	const int End = distance(From, To) + 1;
	const float InverseEnd = 1.0f / End;
	for (int i = 0; i <= End; i++)
	{
		if (IsPassiveTile(mix(From, To, i * InverseEnd)))
			return true;
	}
	return false;
}

void CFlag::ResolvePassiveWall(vec2 From, vec2 *pPos, vec2 *pVel)
{
	// the flag is stuck inside the wall (spawn, admin teleport), push it out sideways
	if (PassiveTileOverlap(From))
	{
		for (int d = 1; d <= 128; d++)
		{
			if (!PassiveTileOverlap(From + vec2(-d, 0))) { From.x -= d; break; }
			if (!PassiveTileOverlap(From + vec2(d, 0))) { From.x += d; break; }
			if (!PassiveTileOverlap(From + vec2(0, d))) { From.y += d; break; }
			if (!PassiveTileOverlap(From + vec2(0, -d))) { From.y -= d; break; }
		}
		*pVel = vec2(0, 0);
	}

	// sub stepping so the flag can not pass the wall, not even at hook speed
	vec2 Pos = From;
	vec2 Vel = *pVel;
	const int Steps = maximum(1, (int)ceil(distance(From, *pPos) / (ms_PhysSize * 0.5f)));
	vec2 Step = (*pPos - From) / (float)Steps;
	for (int i = 0; i < Steps; i++)
	{
		vec2 Next = Pos + Step;

		// check both axes before applying the step, otherwise the flag slides along the wall
		bool Blocked = (Step.x != 0.0f && PassiveTileOverlap(vec2(Next.x, Pos.y)))
			|| (Step.y != 0.0f && PassiveTileOverlap(vec2(Pos.x, Next.y)));

		if (Blocked)
		{
			// dig into the wall instead of sliding along it
			Vel = vec2(0, 0);
			break;
		}

		Pos = Next;
	}

	*pPos = Pos;
	*pVel = Vel;
}

void CFlag::Tick()
{
	// for the CAdvancedEntity part
	m_Owner = GetCarrier() ? m_Carrier : GetLastCarrier() ? m_LastCarrier : -1;
	CAdvancedEntity::Tick();

	if (GetCarrier())
	{
		if (GetCarrier()->m_IsFrozen && GetCarrier()->m_FirstFreezeTick != 0)
			if (Server()->Tick() > GetCarrier()->m_FirstFreezeTick + Server()->TickSpeed() * 8)
				Drop(GetCarrier()->GetAimDir());
	}
	else
	{
		CCharacter *apCloseCCharacters[MAX_CLIENTS];
		int Num = GameWorld()->FindEntities(m_Pos, GetProximityRadius(), (CEntity**)apCloseCCharacters, MAX_CLIENTS, CGameWorld::ENTTYPE_CHARACTER);
		for (int i = 0; i < Num; i++)
		{
			CCharacter *pChr = apCloseCCharacters[i];
			if (!pChr || pChr->GetPlayer()->GetTeam() == TEAM_SPECTATORS || GameServer()->Collision()->IntersectLineFlagPickup(m_Pos, pChr->GetPos(), NULL, NULL) || PassiveWallCrossed(m_Pos, pChr->GetPos()))
				continue;

			if (GetLastCarrier() == pChr && (m_DropTick + Server()->TickSpeed() * 2) > Server()->Tick())
				continue;

			if (pChr->HasFlag() != -1 || GameServer()->Arenas()->FightStarted(pChr->GetPlayer()->GetCID()))
				continue;

			// Disallow taking flag with passive or solo, also drop it when one of this gets activated while holding a flag
			if (pChr->m_Passive || pChr->IsSolo() || pChr->IsInSafeArea())
				continue;

			// Disallow flag pickup from other than team 0. should stay fun probably
			if (pChr->Team() != TEAM_FLOCK)
				continue;

			// take the flag
			Grab(pChr->GetPlayer()->GetCID());
			break;
		}
	}

	if (!GetCarrier() && !m_AtStand)
	{
		if (m_DropTick && Config()->m_SvFlagRespawnDropped && Server()->Tick() > m_DropTick + Server()->TickSpeed() * Config()->m_SvFlagRespawnDropped)
		{
			Reset();
			return;
		}
		else
			HandleDropped();
	}

	// TILE_PASSIVE acts as a solid wall for the flag
	if (!GetCarrier() && !m_AtStand)
		ResolvePassiveWall(m_PrevPos, &m_Pos, &m_Vel);

	// check tiles inbetween pos and prevpos in case a flag is being carried and the guy has vip+ or a plot door is opened and he tries to skip it with ninja or speed.
	// in such a case the tee wouldnt be stopped by MoveBox() means he would simply skip the tile without the flag noticing
	const int End = distance(m_Pos, m_PrevPos)+1;
	const float InverseEnd = 1.0f/End;
	for (int i = 0; i <= End; i++)
	{
		vec2 Pos = mix(m_Pos, m_PrevPos, i*InverseEnd);

		// plots
		int PlotID = GameServer()->m_Plots.GetTilePlotID(Pos, true);
		if (PlotID >= PLOT_START)
			TeleToPlot(PlotID);

		// vip plus
		int MapIndex = GameServer()->Collision()->GetMapIndex(Pos);
		int TileIndex = GameServer()->Collision()->GetTileIndex(MapIndex);
		int TileFIndex = GameServer()->Collision()->GetFTileIndex(MapIndex);
		if (TileIndex == TILE_VIP_PLUS_ONLY || TileFIndex == TILE_VIP_PLUS_ONLY || TileIndex == TILE_FLAG_STOP || TileFIndex == TILE_FLAG_STOP)
		{
			ResetPrevPos();
		}
	}

	m_TeamMask = GetCarrier() ? GetCarrier()->TeamMask() : Mask128();
	m_PrevPos = m_Pos;

	if (m_SoundTick && Server()->Tick() % Server()->TickSpeed() == 0)
		m_SoundTick--;
}

void CFlag::Snap(int SnappingClient)
{
	if (NetworkClipped(SnappingClient))
		return;

	CPlayer* pPlayer = SnappingClient >= 0 ? GameServer()->m_apPlayers[SnappingClient] : 0;
	if (pPlayer && pPlayer->GetTeam() != TEAM_SPECTATORS && !pPlayer->IsPaused() && GameServer()->Arenas()->FightStarted(SnappingClient))
		return;

	if (!CmaskIsSet(m_TeamMask, SnappingClient) || (GetCarrier() && GetCarrier()->IsPaused()))
		return;

	CNetObj_Flag *pFlag = (CNetObj_Flag *)Server()->SnapNewItem(NETOBJTYPE_FLAG, m_Team, sizeof(CNetObj_Flag));
	if (!pFlag)
		return;

	pFlag->m_X = round_to_int(m_Pos.x);
	pFlag->m_Y = round_to_int(m_Pos.y);
	pFlag->m_Team = m_Team;
}