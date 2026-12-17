/* (c) Shereef Marzouk. See "licence DDRace.txt" and the readme.txt in the root of the distribution for more information. */
#include <generated/protocol.h>
#include <game/server/gamecontext.h>
#include <engine/shared/config.h>
#include <game/server/gamemodes/DDRace.h>
#include <game/server/entities/character.h>

#include "door.h"

// Same blocking rule as CCollision::IntersectNoLaser:
// TILE_SOLID / TILE_NOHOOK / TILE_NOLASER on the game or front layer.
// Reads through GetTile/GetFTile so it stays safe if collision data is unloaded.
static bool DoorPixelBlocked(CCollision *pCollision, vec2 Pos)
{
	if (pCollision->GetWidth() <= 0 || pCollision->GetHeight() <= 0)
		return false;

	int Nx = clamp(round_to_int(Pos.x) / 32, 0, pCollision->GetWidth() - 1);
	int Ny = clamp(round_to_int(Pos.y) / 32, 0, pCollision->GetHeight() - 1);
	vec2 Center(Nx * 32 + 16, Ny * 32 + 16);

	int Game = pCollision->GetTile(Center.x, Center.y);
	int Front = pCollision->GetFTile(Center.x, Center.y);
	return Game == TILE_SOLID || Game == TILE_NOHOOK || Game == TILE_NOLASER
		|| Front == TILE_SOLID || Front == TILE_NOHOOK || Front == TILE_NOLASER;
}

CDoor::CDoor(CGameWorld *pGameWorld, vec2 Pos, float Rotation, int Length,
		int Number, bool Collision, int Thickness, int Color) :
		CEntity(pGameWorld, CGameWorld::ENTTYPE_DOOR, Pos, 0, Collision)
{
	m_Number = Number;
	m_Pos = Pos;
	m_PrevPos = m_Pos;
	m_Thickness = Thickness;
	m_Length = Length;
	m_Color = Color;

	SetDirection(Rotation);
	ResetCollision();
	GameWorld()->InsertEntity(this);
}

CDoor::~CDoor()
{
	ResetCollision(true);
}

bool CDoor::GetIntersectPos(vec2 Pos0, vec2 Pos1, float Radius, vec2 *pOutPosIntersected)
{
	float d = distance(Pos0, Pos1);
	vec2 Last = Pos0;

	for (float f = 0; f < d; f++)
	{
		float a = f / d;
		vec2 Pos = mix(Pos0, Pos1, a);

		float Dist = distance(Pos, m_Pos);
		if (Dist < m_Length)
		{
			vec2 ClosestPoint;
			if (closest_point_on_line(m_Pos, m_To, Pos, ClosestPoint))
			{
				Dist = distance(Pos, ClosestPoint);
				if (Dist < Radius)
				{
					if (pOutPosIntersected)
						*pOutPosIntersected = Pos;
					return true;
				}
			}
		}
		Last = Pos;
	}
	if (pOutPosIntersected)
		*pOutPosIntersected = Pos1;
	return false;
}

void CDoor::SetDirection(float Rotation)
{
	m_Rotation = Rotation;
	m_Direction = vec2(sin(Rotation), cos(Rotation));
	Update();
}

void CDoor::SetLength(int Length)
{
	m_Length = Length;
	Update();
}

void CDoor::Update()
{
	CCollision *pCollision = GameServer()->Collision();
	vec2 Dir = normalize(m_Direction);
	vec2 To = m_Pos + Dir * m_Length;

	// A blocking tile in the door's own anchor cell must not destroy the door.
	// Skip that cell and compute the end from the first free pixel.
	vec2 Start = m_Pos;
	if (DoorPixelBlocked(pCollision, m_Pos))
	{
		const int OriginIndex = pCollision->GetPureMapIndex(m_Pos);
		bool Found = false;
		for (float f = 1.f; f < m_Length; f += 1.f)
		{
			vec2 Pos = m_Pos + Dir * f;
			if (pCollision->GetPureMapIndex(Pos) != OriginIndex)
			{
				Start = Pos;
				Found = true;
				break;
			}
		}

		if (!Found)
		{
			// The whole door fits into the anchor cell
			m_To = To;
			return;
		}
	}

	pCollision->IntersectNoLaser(Start, To, &this->m_To, 0, m_Number);
}

void CDoor::Open(int Tick, bool ActivatedTeam[])
{
	m_EvalTick = Server()->Tick();
}

void CDoor::ResetCollision(bool Remove)
{
	if (!m_Collision)
		return;

	CCollision *pCollision = GameServer()->Collision();
	const int OriginIndex = pCollision->GetPureMapIndex(m_Pos);
	bool AnyTile = false;

	int Length = maximum(m_Length - 1, 1); // make sure to always set at least the one tile
	for (int i = 0; i < Length; i++)
	{
		vec2 CurrentPos(m_Pos.x + (m_Direction.x * i),
				m_Pos.y + (m_Direction.y * i));

		bool PlotDoor = pCollision->CheckPointDoor(CurrentPos, 0, true, false) != -1 && !pCollision->IsPlotDoor(m_Number); // extra check so plot doors dont invalidate theirselves

		bool Blocked = DoorPixelBlocked(pCollision, CurrentPos);
		if (Blocked || PlotDoor)
		{
			// A map block in the door's own anchor cell must not destroy the whole door:
			// skip that cell, walls beyond it still truncate the door.
			// Other plot doors keep the old behavior and still cut the door here.
			if (Blocked && pCollision->GetPureMapIndex(CurrentPos) == OriginIndex)
				continue;
			break;
		}

		int Index = pCollision->GetPureMapIndex(CurrentPos);
		if (Remove)
		{
			pCollision->RemoveDoorTile(Index, TILE_STOPA, m_Number);
			m_Collision = false;
		}
		else
		{
			pCollision->AddDoorTile(Index, TILE_STOPA, m_Number);
			AnyTile = true;
		}
	}

	// The door has no room at all - don't advertise it as a collidable door.
	// Plot doors may already own a tile at the anchor cell (registered in CCollision::Init),
	// so only clear the flag when this door owns no tile anywhere.
	if (!Remove && !AnyTile
			&& pCollision->GetDoorIndex(pCollision->GetPureMapIndex(m_Pos), TILE_STOPA, m_Number) == -1)
		m_Collision = false;
}

void CDoor::Open(int Team)
{

}

void CDoor::Close(int Team)
{

}

void CDoor::Reset()
{

}

void CDoor::Tick()
{
	if (m_PrevPos != m_Pos)
		Update();
	m_PrevPos = m_Pos;
}

void CDoor::Snap(int SnappingClient)
{
	if (NetworkClipped(SnappingClient, m_Pos) && NetworkClipped(SnappingClient, m_To))
		return;

	CCharacter *pChr = GameServer()->GetPlayerChar(SnappingClient);
	if (pChr && pChr->m_DrawEditor.OnSnapPreview(this))
		return;

	// plot id 0 = free draw, dont hide objects on normal plots. Always show objects when editing currently
	if (SnappingClient >= 0 && GameServer()->m_apPlayers[SnappingClient]->m_HideDrawings && m_PlotID == 0 && !m_Collision
		&& (!GameServer()->GetPlayerChar(SnappingClient) || GameServer()->GetPlayerChar(SnappingClient)->GetActiveWeapon() != WEAPON_DRAW_EDITOR))
		return;

	bool ForceOn = pChr && pChr->GetActiveWeapon() == WEAPON_DRAW_EDITOR && GameServer()->Collision()->IsPlotDrawDoor(m_Number);

	CNetObj_EntityEx *pEntData = 0;
	if (m_Collision && !ForceOn)
	{
		if (pChr && pChr->SendExtendedEntity(this) && m_Color == LASERTYPE_DOOR) // REMOVE THIS COLOR CHECK ONCE https://github.com/ddnet/ddnet/pull/5886 got merged
		{
			pEntData = static_cast<CNetObj_EntityEx *>(Server()->SnapNewItem(NETOBJTYPE_ENTITYEX, GetID(), sizeof(CNetObj_EntityEx)));
			if (pEntData)
			{
				pEntData->m_SwitchNumber = m_Number;
				pEntData->m_Layer = m_Layer;
				pEntData->m_EntityClass = ENTITYCLASS_DOOR;
			}
		}
	}

	// Build the object
	vec2 From = m_To;
	int StartTick = 0;

	if (!pEntData)
	{
		if (SnappingClient > -1 && (GameServer()->m_apPlayers[SnappingClient]->GetTeam() == -1 || GameServer()->m_apPlayers[SnappingClient]->IsPaused()) && GameServer()->m_apPlayers[SnappingClient]->GetSpectatorID() != -1)
			pChr = GameServer()->GetPlayerChar(GameServer()->m_apPlayers[SnappingClient]->GetSpectatorID());

		if (!m_Collision || (pChr && pChr->Team() != TEAM_SUPER && pChr->IsAlive() && (ForceOn || (GameServer()->Collision()->GetNumAllSwitchers() > 0 && GameServer()->Collision()->m_pSwitchers[m_Number].m_Status[pChr->Team()]))))
			From = m_To;
		else
			From = m_Pos;
		StartTick = Server()->Tick() - 4 + m_Thickness;
	}

	int LaserFlags = 0;
	if (!m_Collision)
		LaserFlags = LASERFLAG_NO_PREDICT;

	int SnappingClientVersion = GameServer()->GetClientDDNetVersion(SnappingClient);
	GameServer()->SnapLaserObject(CSnapContext(SnappingClientVersion, Server()->IsSevendown(SnappingClient), SnappingClient), GetID(),
		m_Pos, From, StartTick, -1, m_Color, 0, m_Number, LaserFlags);
}
